#!/bin/sh
# Builds Mesa's Venus Vulkan driver (virtio) for Android on arm64 or x86_64, against
# Mesa's stubs of the Android libraries (android-stub), so that no Android
# tree is needed: the driver of bacon's Android images, which runs Vulkan
# on the host's GPU through bacon's render node (virglrenderer).
#
# Needs: Linux on x86-64 (the NDK's toolchain), Python 3, curl, unzip.
#
#   mesa-android/build.sh [PACKAGE_VERSION [ARCH]]
#
# ARCH is arm64 (the default) or x86_64. Writes
# dist/mesa-android-<package version>-<arch>/ and a tar.gz of it,
# with hw/vulkan.virtio.so, the name by which Android loads it
# (ro.hardware.vulkan=virtio).
set -eu
version=${1:-dev}
arch=${2:-arm64}
case $arch in
arm64) triple=aarch64-linux-android cpu_family=aarch64 cpu=armv8 ;;
x86_64) triple=x86_64-linux-android cpu_family=x86_64 cpu=x86_64 ;;
*) echo "ARCH is arm64 or x86_64, not $arch" >&2; exit 2 ;;
esac
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
work=$root/build/mesa-android-$arch
src=$work/src
[ "$(uname -s)/$(uname -m)" = Linux/x86_64 ] || { echo "this builds on Linux on x86-64" >&2; exit 1; }

# json PATH prints a value of source.json: json ndk.url
json() { python3 -c 'import json,sys
v = json.load(open(sys.argv[1]))
for k in sys.argv[2].split("."): v = v[k]
print(v)' "$here/source.json" "$1"; }

rm -rf "$work"
mkdir -p "$work"

echo "::group::Toolchain"
python3 -m venv "$work/venv"
"$work/venv/bin/python" -m pip install --quiet --disable-pip-version-check --require-hashes --only-binary :all: \
	-r "$here/requirements.txt"
PATH=$work/venv/bin:$PATH
curl -fsSL --retry 3 -o "$work/ndk.zip" "$(json ndk.url)"
echo "$(json ndk.sha1)  $work/ndk.zip" | sha1sum -c -
unzip -q "$work/ndk.zip" -d "$work"
ndk=$work/$(json ndk.directory)
bin=$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin
sdk=$(json sdk)
"$bin/clang" --version | head -1
echo "::endgroup::"

echo "::group::Source"
git init -q "$src"
git -C "$src" fetch -q --depth 1 "$(json repository)" "$(json commit)"
git -C "$src" -c advice.detachedHead=false checkout -q FETCH_HEAD
echo "  $(json repository) $(json commit)"
# Applied in order of name; one that does not apply stops the build.
for p in "$here"/patches/*.patch; do
	[ -e "$p" ] || continue
	echo "  $(basename "$p")"
	git -C "$src" apply "$p"
done
echo "::endgroup::"

cat > "$work/cross.ini" <<INI
[binaries]
ar = '$bin/llvm-ar'
c = '$bin/$triple$sdk-clang'
cpp = ['$bin/$triple$sdk-clang++', '-fno-exceptions', '-fno-unwind-tables', '-fno-asynchronous-unwind-tables', '--start-no-unused-arguments', '-static-libstdc++', '--end-no-unused-arguments']
c_ld = 'lld'
cpp_ld = 'lld'
strip = '$bin/llvm-strip'
pkg-config = ['false']

[host_machine]
system = 'android'
cpu_family = '$cpu_family'
cpu = '$cpu'
endian = 'little'
INI

echo "::group::Build"
# libdrm comes from Mesa's wrap, which pins its hash, and is linked in:
# the vendor's own libdrm.so stays the vendor's.
meson setup "$work/out" "$src" --cross-file "$work/cross.ini" --buildtype release --strip \
	--prefix /vendor --libdir lib64 --force-fallback-for=libdrm -Dallow-fallback-for=libdrm \
	-Dplatforms=android -Dplatform-sdk-version="$sdk" -Dandroid-stub=true \
	-Dandroid-libbacktrace=disabled -Dandroid-libperfetto=disabled \
	-Dvulkan-drivers=virtio -Dgallium-drivers= -Degl=disabled -Dgles1=disabled -Dgles2=disabled \
	-Dopengl=false -Dglx=disabled -Dgbm=disabled -Dllvm=disabled -Dxmlconfig=disabled -Dzstd=disabled \
	-Dlibdrm:default_library=static
meson compile -C "$work/out"
echo "::endgroup::"

name=mesa-android-$version-$arch
out=$root/dist/$name
rm -rf "$out" "$out.tar.gz"
mkdir -p "$out/hw"
cp "$work/out/src/virtio/vulkan/libvulkan_virtio.so" "$out/hw/vulkan.virtio.so"
# vkprobe, which tells what a Vulkan program on Android sees of the driver.
mkdir -p "$out/bin"
"$bin/$triple$sdk-clang" -O1 -Wall -o "$out/bin/vkprobe" "$here/vkprobe.c" -lvulkan
# mdprobe, which decodes a video with the decoder Android picks.
"$bin/$triple$sdk-clang" -O1 -Wall -o "$out/bin/mdprobe" "$here/mdprobe.c" -lmediandk -landroid
cp "$src/docs/license.rst" "$out/LICENSE-mesa.rst"
cp "$here/source.json" "$out/"
"$bin/llvm-readelf" -d "$out/hw/vulkan.virtio.so" | grep -E 'NEEDED|SONAME'
tar -C "$root/dist" -czf "$out.tar.gz" "$name"
(cd "$root/dist" && sha256sum "$name.tar.gz")

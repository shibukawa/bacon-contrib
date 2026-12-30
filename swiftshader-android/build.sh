#!/bin/sh
# Builds SwiftShader's Vulkan driver for Android on arm64 or x86_64, as the
# HAL of a vendor partition (hw/vulkan.pastel.so, ro.hardware.vulkan=pastel):
# Vulkan on the CPU, for bacon's Android images on a host without a GPU.
# ANGLE draws OpenGL ES with it. Reactor's JIT is LLVM 16 (third_party),
# which has both arches; Subzero has no arm64.
#
# No Android tree is needed: SwiftShader's CMake build, with the patches of
# patches/, and the NDK. The AOSP headers it takes are in aosp/ (see
# aosp/README.md). It links against stubs of libnativewindow and libsync,
# which have the LL-NDK symbols that the NDK's stubs have not.
#
# Needs: Linux on x86-64 (the NDK's toolchain), Python 3, git, curl, unzip,
# CMake, Ninja; or NDK=DIR, an NDK of any host.
#
#   swiftshader-android/build.sh [PACKAGE_VERSION [ARCH]]
#
# ARCH is arm64 (the default) or x86_64. Writes
# dist/swiftshader-android-<package version>-<arch>/ and a tar.gz of it,
# laid out as the files go into the image's vendor partition.
set -eu
version=${1:-dev}
arch=${2:-arm64}
case $arch in
arm64) abi=arm64-v8a triple=aarch64-linux-android ;;
x86_64) abi=x86_64 triple=x86_64-linux-android ;;
*) echo "ARCH is arm64 or x86_64, not $arch" >&2; exit 2 ;;
esac
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
work=$root/build/swiftshader-android-$arch
src=$work/src

# json PATH prints a value of source.json: json ndk.url
json() { python3 -c 'import json,sys
v = json.load(open(sys.argv[1]))
for k in sys.argv[2].split("."): v = v[k]
print(v)' "$here/source.json" "$1"; }

rm -rf "$work"
mkdir -p "$work/stubs"

echo "::group::Toolchain"
if [ -z "${NDK:-}" ]; then
	[ "$(uname -s)/$(uname -m)" = Linux/x86_64 ] || { echo "this builds on Linux on x86-64, or with NDK=DIR" >&2; exit 1; }
	curl -fsSL --retry 3 -o "$work/ndk.zip" "$(json ndk.url)"
	echo "$(json ndk.sha1)  $work/ndk.zip" | sha1sum -c -
	unzip -q "$work/ndk.zip" -d "$work"
	NDK=$work/$(json ndk.directory)
fi
bin=$(echo "$NDK"/toolchains/llvm/prebuilt/*/bin)
sysroot=$(dirname "$bin")/sysroot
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
# What src/commit_id.py writes, which the Android build includes.
cat > "$src/src/Vulkan/commit.h" <<EOF
#define SWIFTSHADER_COMMIT_HASH "$(git -C "$src" rev-parse --short=12 HEAD)"
#define SWIFTSHADER_COMMIT_HASH_SIZE 12
#define SWIFTSHADER_COMMIT_DATE "$(git -C "$src" show -s --format=%ci HEAD)"
#define SWIFTSHADER_VERSION_STRING MACRO_STRINGIFY(MAJOR_VERSION) "." MACRO_STRINGIFY(MINOR_VERSION) "." MACRO_STRINGIFY(PATCH_VERSION) "." SWIFTSHADER_COMMIT_HASH
EOF
# Without .git, CMake does not fetch a Gerrit hook.
rm -rf "$src/.git"
# include/Android/android/ is older than the NDK's (api-level.h has no
# __ANDROID_API_V__), and the NDK has those headers.
rm -rf "$src/include/Android/android"
cp -R "$here/aosp/hardware" "$here/aosp/vulkan" "$here/aosp/vndk" "$src/include/Android/"
echo "::endgroup::"

echo "::group::Stubs"
# The NDK's stubs, with the LL-NDK functions that a vendor library may also
# take. Unversioned: the device's libraries resolve them.
for x in "libnativewindow.so AHardwareBuffer_createFromHandle" "libsync.so sync_wait"; do
	set -- $x
	lib=$1
	shift
	{
		"$bin/llvm-nm" -D --defined-only "$sysroot/usr/lib/$triple/$sdk/$lib" | awk '$2 == "T" { sub(/@.*/, "", $3); print $3 }'
		for f; do echo "$f"; done
	} | sort -u | awk '{ printf ".text\n.globl %s\n.type %s,%%function\n%s:\nret\n", $1, $1, $1 }' > "$work/stubs/$lib.S"
	"$bin/clang" --target=$triple$sdk -shared -nostdlib -Wl,-soname,"$lib" -o "$work/stubs/$lib" "$work/stubs/$lib.S"
done
ls "$work/stubs"/*.so
echo "::endgroup::"

echo "::group::Build"
cmake -S "$src" -B "$work/out" -G Ninja -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
	-DANDROID_ABI=$abi -DANDROID_PLATFORM=$sdk -DANDROID_STL=c++_static \
	-DCMAKE_SHARED_LINKER_FLAGS="-L$work/stubs" \
	-DREACTOR_BACKEND=LLVM -DSWIFTSHADER_LLVM_VERSION=16.0 \
	-DSWIFTSHADER_BUILD_TESTS=FALSE -DSWIFTSHADER_BUILD_BENCHMARKS=FALSE -DSWIFTSHADER_BUILD_PVR=FALSE \
	-DSWIFTSHADER_WARNINGS_AS_ERRORS=FALSE
ninja -C "$work/out" vk_swiftshader
echo "::endgroup::"

name=swiftshader-android-$version-$arch
pkg=$root/dist/$name
rm -rf "$pkg" "$pkg.tar.gz"
mkdir -p "$pkg/lib64/hw" "$pkg/licenses"
"$bin/llvm-strip" --strip-all -o "$pkg/lib64/hw/vulkan.pastel.so" "$work/out/vulkan.pastel.so"
cp "$src/LICENSE.txt" "$pkg/licenses/SwiftShader-LICENSE.txt"
cp "$src/third_party/llvm-16.0/LICENSE.TXT" "$pkg/licenses/LLVM-LICENSE.txt"
cp "$src/third_party/marl/LICENSE" "$pkg/licenses/marl-LICENSE.txt"
cp "$src/third_party/SPIRV-Tools/LICENSE" "$pkg/licenses/SPIRV-Tools-LICENSE.txt"
cp "$src/third_party/SPIRV-Headers/LICENSE" "$pkg/licenses/SPIRV-Headers-LICENSE.txt"
cp "$src/third_party/astc-encoder/LICENSE.txt" "$pkg/licenses/astc-encoder-LICENSE.txt"
cp "$root/LICENSE" "$pkg/licenses/bacon-contrib-LICENSE.txt"
cp "$here/source.json" "$pkg/licenses/"
"$bin/llvm-readelf" -d "$pkg/lib64/hw/vulkan.pastel.so" | grep -E 'NEEDED|SONAME'
"$bin/llvm-nm" -D --defined-only "$pkg/lib64/hw/vulkan.pastel.so"
(cd "$root/dist" && COPYFILE_DISABLE=1 tar -czf "$name.tar.gz" "$name" && sha256sum "$name.tar.gz")

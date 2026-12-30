#!/bin/sh
# Builds virglrenderer with only the Venus (Vulkan) renderer and its render
# server, for macOS on Apple silicon, and puts MoltenVK beside it, so that no
# Vulkan has to be installed on the Mac.
#
# Needs: the Xcode command line tools and Python 3.13.
#
#   virglrenderer/build-macos.sh [PACKAGE_VERSION]
#
# Writes dist/virglrenderer-<package version>-macos-arm64/ and a tar.gz of it.
set -eu
version=${1:-dev}
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
work=$root/build/virglrenderer-macos
src=$work/src
export MACOSX_DEPLOYMENT_TARGET=13.0
[ "$(uname -s)/$(uname -m)" = Darwin/arm64 ] || { echo "this builds on a Mac with Apple silicon" >&2; exit 1; }

# json PATH prints a value of source.json: json macos.commit
json() { python3 -c 'import json,sys
v = json.load(open(sys.argv[1]))
for k in sys.argv[2].split("."): v = v[k]
print(v)' "$here/source.json" "$1"; }

rm -rf "$work"
mkdir -p "$work"

echo "::group::Toolchain"
cc --version
python3 -m venv "$work/venv"
"$work/venv/bin/python" -m pip install --quiet --disable-pip-version-check --require-hashes --only-binary :all: \
	-r "$here/requirements-macos.txt"
PATH=$work/venv/bin:$PATH
echo "::endgroup::"

echo "::group::Source"
# Fetched by commit, so git checks what it gets.
fetch() {
	git init -q "$3"
	git -C "$3" fetch -q --depth 1 "$1" "$2"
	git -C "$3" -c advice.detachedHead=false checkout -q FETCH_HEAD
	echo "  $1 $2"
}
fetch "$(json repository)" "$(json macos.commit)" "$src"
# meson would fetch this one by tag.
fetch "$(json venus_protocol.repository)" "$(json venus_protocol.commit)" \
	"$src/subprojects/$(json venus_protocol.directory)"
# Applied in order of name; one that does not apply stops the build.
for p in "$here"/patches/macos/*.patch; do
	[ -e "$p" ] || continue
	echo "  $(basename "$p")"
	git -C "$src" apply "$p"
done
curl -fsSL --retry 3 -o "$work/MoltenVK.tar" "$(json macos.moltenvk.url)"
echo "$(json macos.moltenvk.sha256)  $work/MoltenVK.tar" | shasum -a 256 -c -
mkdir "$work/moltenvk"
tar -C "$work/moltenvk" -xf "$work/MoltenVK.tar"
echo "::endgroup::"

echo "::group::Build"
meson setup "$work/out" "$src" --wrap-mode nodownload --buildtype release --prefix "$work/prefix" --libdir lib \
	-Dvenus=true -Dvrend=false -Ddrm-renderers= -Dplatforms= -Dvulkan-dload=true -Ddefault_library=shared
meson compile -C "$work/out"
meson install -C "$work/out" --quiet
echo "::endgroup::"

name=virglrenderer-$version-macos-arm64
pkg=$root/dist/$name
rm -rf "$pkg"
mkdir -p "$pkg/lib" "$pkg/libexec" "$pkg/licenses"
cp -L "$work/prefix/lib/libvirglrenderer.1.dylib" "$pkg/lib/"
cp "$work/prefix/libexec/virgl_render_server" "$pkg/libexec/"
# The render server opens libvulkan.dylib by name. MoltenVK has the functions
# of the Vulkan loader that it needs, so it takes that name.
lipo -thin arm64 -output "$pkg/lib/libvulkan.dylib" \
	"$work/moltenvk/MoltenVK/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib"
strip -x "$pkg/lib/libvirglrenderer.1.dylib" "$pkg/libexec/virgl_render_server"
install_name_tool -id @rpath/libvirglrenderer.1.dylib "$pkg/lib/libvirglrenderer.1.dylib"
install_name_tool -id @rpath/libvulkan.dylib "$pkg/lib/libvulkan.dylib"
# Signed last: the tools above break the signature, and arm64 runs nothing
# without one.
codesign -f -s - "$pkg/lib/libvirglrenderer.1.dylib" "$pkg/lib/libvulkan.dylib" "$pkg/libexec/virgl_render_server"
cp "$src/COPYING" "$pkg/licenses/virglrenderer-COPYING.txt"
cp "$work/moltenvk/MoltenVK/LICENSE" "$pkg/licenses/MoltenVK-LICENSE.txt"
cp "$here/NOTICE-macos" "$pkg/licenses/NOTICE.txt"

echo "::group::Check"
for f in "$pkg"/lib/*.dylib "$pkg"/libexec/*; do
	codesign -v "$f"
	otool -L "$f"
	# Only what macOS has.
	if otool -L "$f" | sed 1d | grep -vE '^[[:space:]]+(/usr/lib/|/System/|@rpath/lib(virglrenderer\.1|vulkan)\.dylib)'; then
		echo "$f needs a library that macOS does not have" >&2
		exit 1
	fi
done
cc -o "$work/check" "$here/check-macos.c"
env -u VULKAN_SDK RENDER_SERVER_EXEC_PATH="$pkg/libexec/virgl_render_server" \
	DYLD_FALLBACK_LIBRARY_PATH="$pkg/lib:/usr/lib" "$work/check" "$pkg/lib"
echo "::endgroup::"

COPYFILE_DISABLE=1 tar -C "$pkg" -czf "$root/dist/$name.tar.gz" .
(cd "$root/dist" && shasum -a 256 "$name.tar.gz")

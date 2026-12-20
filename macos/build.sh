#!/bin/sh
# Builds bacon's own C and Objective-C for macOS on Apple silicon, so that
# bacon itself builds with Go alone:
#
# - bin/bacon-stub: the process that runs guest code where
#   Hypervisor.framework cannot create VMs. Linked for macOS 12 (see the
#   source) and signed with stub.entitlements.
# - lib/libbacon-audio.dylib: the parts of the Core Audio backend that run
#   on Core Audio's threads, which Go must not, for --device /dev/snd.
#
# Needs: the Xcode command line tools.
#
#   macos/build.sh [PACKAGE_VERSION]
#
# Writes dist/bacon-macos-<package version>-macos-arm64/ and a tar.gz of it.
set -eu
version=${1:-dev}
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
[ "$(uname -s)/$(uname -m)" = Darwin/arm64 ] || { echo "this builds on a Mac with Apple silicon" >&2; exit 1; }

name=bacon-macos-$version-macos-arm64
pkg=$root/dist/$name
rm -rf "$pkg"
mkdir -p "$pkg/bin" "$pkg/lib"
cc --version

# The old SDK version makes the kernel keep x18 for the stub's threads.
cc -O2 -arch arm64 -Wl,-platform_version,macos,11.0,12.0 -o "$pkg/bin/bacon-stub" "$here/bacon-stub.c"
codesign -f -s - --entitlements "$here/stub.entitlements" "$pkg/bin/bacon-stub"

cc -O2 -arch arm64 -mmacosx-version-min=13.0 -Wall -Werror -dynamiclib \
	-install_name @rpath/libbacon-audio.dylib -o "$pkg/lib/libbacon-audio.dylib" \
	"$here/audio/coreaudio.c" "$here/audio/mic.m" "$here/audio/tap.m" \
	-framework AudioToolbox -framework CoreAudio -framework CoreFoundation -framework AVFoundation -framework Foundation
strip -x "$pkg/lib/libbacon-audio.dylib"
codesign -f -s - "$pkg/lib/libbacon-audio.dylib"
cp "$root/LICENSE" "$pkg/LICENSE"

echo "::group::Check"
codesign -v "$pkg/bin/bacon-stub" "$pkg/lib/libbacon-audio.dylib"
codesign -d --entitlements - "$pkg/bin/bacon-stub" | grep -q allow-unsigned-executable-memory
# Linked for macOS 12, as the stub must be.
otool -l "$pkg/bin/bacon-stub" | grep -A4 LC_BUILD_VERSION | grep -q 'sdk 12.0'
for f in "$pkg/bin/bacon-stub" "$pkg/lib/libbacon-audio.dylib"; do
	otool -L "$f"
	if otool -L "$f" | sed 1d | grep -vE '^[[:space:]]+(/usr/lib/|/System/|@rpath/libbacon-audio\.dylib)'; then
		echo "$f needs a library that macOS does not have" >&2
		exit 1
	fi
done
# What bacon calls, all there.
for s in abi new free init default_device play_open record_open start stop close play_fill play_write \
	play_flush record_read record_flush calls; do
	nm -gU "$pkg/lib/libbacon-audio.dylib" | grep -q " _bacon_audio_$s\$" ||
		nm -gU "$pkg/lib/libbacon-audio.dylib" | grep -q " _bacon_${s}\$" ||
		{ echo "missing bacon_audio_$s" >&2; exit 1; }
done
for s in tap_open tap_close tap_access tap_request mic_access mic_request; do
	nm -gU "$pkg/lib/libbacon-audio.dylib" | grep -q " _bacon_$s\$" || { echo "missing bacon_$s" >&2; exit 1; }
done
echo "::endgroup::"

COPYFILE_DISABLE=1 tar -C "$pkg" -czf "$root/dist/$name.tar.gz" .
(cd "$root/dist" && shasum -a 256 "$name.tar.gz")

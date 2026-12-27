#!/bin/sh
# Writes <android>/aosp/gen/aidl: the C++ of the NDK backend of the frozen
# AIDL interfaces that the external camera provider is built with (the
# versions of its Android.bp: provider V1, device V1, metadata V1, ...),
# which AOSP's build generates. build.sh compiles the sources of the camera's
# into the binary: the device has newer libraries of those (14: V2; 17:
# provider and device V4, metadata V3), not the V1 ones.
#
#   AIDL=... tools/gen-aidl.sh ANDROID HARDWARE_INTERFACES
#
# HARDWARE_INTERFACES: a checkout of platform/hardware/interfaces (see
# <android>/aosp/README.md). AIDL: the aidl compiler of that Android (14:
# tools/build-aidl.sh builds it in a Debian container, the SDK's newer one
# writes code for newer libbinder_ndk headers; 17: build-tools 37.0.0's).
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
android=$1
hi=$2
aidl=${AIDL:-aidl}
out=$here/$android/aosp/gen/aidl
case $android in
14) graphics=4 sdk=34 ;;
17) graphics=7 sdk=37 ;;
*) echo "ANDROID is 14 or 17, not $android" >&2; exit 2 ;;
esac
rm -rf "$out"
mkdir -p "$out/include" "$out/src"
# package version directory
pkgs="android.hardware.common 2 common/aidl
android.hardware.common.fmq 1 common/fmq/aidl
android.hardware.graphics.common $graphics graphics/common/aidl
android.hardware.camera.metadata 1 camera/metadata/aidl
android.hardware.camera.common 1 camera/common/aidl
android.hardware.camera.device 1 camera/device/aidl
android.hardware.camera.provider 1 camera/provider/aidl"
dirs=$(echo "$pkgs" | while read -r p v d; do printf ' -I%s' "$hi/$d/aidl_api/$p/$v"; done)
echo "$pkgs" | while read -r p v d; do
	api=$hi/$d/aidl_api/$p/$v
	(cd "$api" && find android -name '*.aidl' | sort) | while read -r f; do
		# shellcheck disable=SC2086
		"$aidl" --lang=ndk --structured --stability=vintf --min_sdk_version=$sdk \
			--version="$v" --hash="$(cat "$api/.hash")" $dirs \
			-h "$out/include" -o "$out/src" "$api/$f"
	done
	echo "$p V$v"
done
# Those of the device's libraries (android.hardware.common-V2-ndk,
# android.hardware.common.fmq-V1-ndk, android.hardware.graphics.common-V<n>-ndk)
# need their headers only.
rm -rf "$out/src/android/hardware/common" "$out/src/android/hardware/graphics"
# The command line of each file, without the paths of this machine.
find "$out" -type f | while read -r f; do
	sed -i.orig -e "s|$aidl|aidl|g" -e "s|$hi/||g" -e "s|$out/|aosp/gen/aidl/|g" "$f" && rm "$f.orig"
done
find "$out/src" -name '*.cpp' | wc -l

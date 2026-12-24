#!/bin/sh
# Writes aosp/gen/aidl: the C++ of the NDK backend of the frozen AIDL
# interfaces that the external camera provider is built with (the versions
# of its Android.bp: provider V1, device V1, metadata V1, ...), which AOSP's
# build generates. build.sh compiles the sources of the camera's into the
# binary: the device has the V2 libraries of those, not the V1 ones.
#
#   AIDL=/aosp/out/aidl tools/gen-aidl.sh HARDWARE_INTERFACES
#
# HARDWARE_INTERFACES: a checkout of platform/hardware/interfaces (see
# aosp/README.md). AIDL: Android 14's aidl compiler (tools/build-aidl.sh;
# the SDK's newer one writes code for newer libbinder_ndk headers). It runs
# in the Debian container that built it.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
hi=$1
aidl=${AIDL:-aidl}
out=$here/aosp/gen/aidl
rm -rf "$out"
mkdir -p "$out/include" "$out/src"
# package version directory
pkgs="android.hardware.common 2 common/aidl
android.hardware.common.fmq 1 common/fmq/aidl
android.hardware.graphics.common 4 graphics/common/aidl
android.hardware.camera.metadata 1 camera/metadata/aidl
android.hardware.camera.common 1 camera/common/aidl
android.hardware.camera.device 1 camera/device/aidl
android.hardware.camera.provider 1 camera/provider/aidl"
dirs=$(echo "$pkgs" | while read -r p v d; do printf ' -I%s' "$hi/$d/aidl_api/$p/$v"; done)
echo "$pkgs" | while read -r p v d; do
	api=$hi/$d/aidl_api/$p/$v
	(cd "$api" && find android -name '*.aidl' | sort) | while read -r f; do
		# shellcheck disable=SC2086
		"$aidl" --lang=ndk --structured --stability=vintf --min_sdk_version=34 \
			--version="$v" --hash="$(cat "$api/.hash")" $dirs \
			-h "$out/include" -o "$out/src" "$api/$f"
	done
	echo "$p V$v"
done
# Those of the device's libraries (android.hardware.common-V2-ndk,
# android.hardware.common.fmq-V1-ndk, android.hardware.graphics.common-V4-ndk)
# need their headers only.
rm -rf "$out/src/android/hardware/common" "$out/src/android/hardware/graphics"
# The command line of each file, without the paths of this machine.
find "$out" -type f | while read -r f; do
	sed -i.orig -e "s|$aidl|aidl|g" -e "s|$hi/||g" -e "s|$out/|aosp/gen/aidl/|g" "$f" && rm "$f.orig"
done
find "$out/src" -name '*.cpp' | wc -l

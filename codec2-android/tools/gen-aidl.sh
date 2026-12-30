#!/bin/sh
# Writes the NDK backend headers of the AIDL interfaces that Android 17's
# Codec2 HAL includes (17/aosp/gen/aidl): the frozen versions that the
# device's libraries are of (android.hardware.media.c2 V2,
# android.hardware.media.bufferpool2 V2, android.hardware.common V2,
# android.hardware.common.fmq V1), as AOSP's build makes them for
# android.hardware.media.c2-V2-ndk. AIDL is the aidl of the SDK's
# build-tools (r37, built for SDK 37); the others are checkouts of
# platform/hardware/interfaces, platform/frameworks/base and
# platform/frameworks/native.
#
#   tools/gen-aidl.sh AIDL HARDWARE_INTERFACES FRAMEWORKS_BASE FRAMEWORKS_NATIVE OUT
#
# OUT gets all of the headers; build.sh needs only some (see 17/aosp/README.md).
set -eu
aidl=$1 hi=$2 base=$3 native=$4 out=$5
common=$hi/common/aidl/aidl_api/android.hardware.common/2
fmq=$hi/common/fmq/aidl/aidl_api/android.hardware.common.fmq/1
pool=$hi/media/bufferpool/aidl/aidl_api/android.hardware.media.bufferpool2/2
c2=$hi/media/c2/aidl/aidl_api/android.hardware.media.c2/2
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# A version's hash is the last line of its .hash.
gen() {
	dir=$1 version=$2
	shift 2
	"$aidl" --lang=ndk --structured --stability=vintf --min_sdk_version=30 --omit_invocation \
		-v "$version" --hash="$(tail -1 "$dir/.hash")" "$@" -I "$dir" -h "$out" -o "$tmp" \
		$(find "$dir" -name '*.aidl' | sort)
}
mkdir -p "$out"
gen "$common" 2
gen "$fmq" 1 -I "$common"
gen "$pool" 2 -I "$common" -I "$fmq" -I "$base/core/java"
gen "$c2" 2 -I "$common" -I "$fmq" -I "$pool" -I "$base/core/java" -I "$native/aidl/gui"

#!/bin/sh
# Builds AOSP's external camera provider (the AIDL one of Android 14:
# hardware/interfaces/camera/provider/default, device/default, common/default)
# for arm64 or x86_64 as android.hardware.camera.provider-V1-external-service-bacon,
# which takes the V4L2 cameras that bacon gives the guest (/dev/video0..7).
# No Android tree is needed: the AOSP sources and headers it takes, and the
# C++ of the AIDL and HIDL interfaces that AOSP's build generates, are in
# aosp/ (see aosp/README.md); it links against stubs of the device's
# libraries made from their symbols (stubs/).
#
# Needs: Linux on x86-64 (the NDK's toolchain), curl, unzip; or NDK=DIR, an
# NDK of any host.
#
#   camera-android/build.sh [PACKAGE_VERSION [ARCH]]
#
# ARCH is arm64 (the default) or x86_64. Writes
# dist/camera-android-<package version>-<arch>/ and a tar.gz of it,
# laid out as the files go into the image's vendor partition.
set -eu
version=${1:-dev}
arch=${2:-arm64}
case $arch in
arm64) triple=aarch64-linux-android ;;
x86_64) triple=x86_64-linux-android ;;
*) echo "ARCH is arm64 or x86_64, not $arch" >&2; exit 2 ;;
esac
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
work=$root/build/camera-android-$arch
A=$here/aosp

json() { python3 -c 'import json,sys
v = json.load(open(sys.argv[1]))
for k in sys.argv[2].split("."): v = v[k]
print(v)' "$here/source.json" "$1"; }

rm -rf "$work"
mkdir -p "$work/obj" "$work/stubs"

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
target=$triple$(json sdk)
cc="$bin/clang --target=$target --sysroot=$sysroot"
"$bin/clang" --version | head -1
echo "::endgroup::"

echo "::group::Stubs"
# A stub has the soname and the symbols of the device's library: functions
# that return, data of their sizes. The device's own libraries are used at
# run time.
for lib in $(cat "$here/stubs/libs.txt"); do
	awk '
		function hex(s,   i, n) { n = 0; s = tolower(s); for (i = 1; i <= length(s); i++) n = n * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1; return n }
		$1 == "F" { printf ".text\n.globl \"%s\"\n.type \"%s\",%%function\n\"%s\":\nret\n", $2, $2, $2 }
		$1 == "O" { n = hex($2); if (n == 0) n = 1
		            printf ".data\n.globl \"%s\"\n.type \"%s\",%%object\n.size \"%s\",%d\n\"%s\":\n.zero %d\n", $3, $3, $3, n, $3, n }
	' "$here/stubs/$lib.syms" > "$work/stubs/$lib.S"
	$cc -shared -nostdlib -Wl,-soname,"$lib" -o "$work/stubs/$lib" "$work/stubs/$lib.S"
done
ls "$work/stubs"/*.so | wc -l
echo "::endgroup::"

echo "::group::Build"
# The platform's libc++ (std::__1, as the device's libraries), not the
# NDK's; the NDK's bionic headers have the *_l functions that libc++'s
# fallback would define again. NDK r30 has no PAGE_SIZE (16 KiB pages):
# Android 14's libraries, which FMQ's inline code goes with, have 4 KiB.
# The AIDL interfaces are those of the VINTF (BINDER_STABILITY_SUPPORT).
flags="-std=gnu++17 -O2 -fPIC -fno-exceptions -fno-rtti -Wall -Wno-unused-parameter
	-Wno-deprecated-declarations -Wno-reorder-init-list -nostdinc++ -D__ANDROID_VNDK__ -D__ANDROID_VENDOR__
	-D_LIBCPP_SUPPORT_XLOCALE_POSIX_L_FALLBACK_H -DPAGE_SIZE=4096 -DBINDER_STABILITY_SUPPORT"
cam=$A/hardware/interfaces/camera
fn=$A/frameworks/native
inc="-isystem $A/external/libcxx/include
	-I$cam/provider/default -I$cam/device/default -I$cam/common/default/include
	-I$A/hardware/interfaces/common/support/include -I$A/gen/aidl/include -I$A/gen/hidl
	-I$A/system/media/camera/include -I$A/system/media/private/camera/include
	-I$fn/libs/binder/ndk/include_ndk -I$fn/libs/binder/ndk/include_cpp -I$fn/libs/binder/ndk/include_platform
	-I$fn/libs/gralloc/types/include -I$fn/libs/nativewindow/include -I$fn/libs/nativebase/include
	-I$fn/libs/arect/include -I$fn/libs/ui/include -I$fn/headers/media_plugin
	-I$A/system/libhidl/base/include -I$A/system/libhidl/transport/include
	-I$A/system/libfmq/include -I$A/system/libfmq/base
	-I$A/system/core/libutils/include -I$A/system/core/libcutils/include -I$A/system/core/libsystem/include
	-I$A/system/core/libsync/include -I$A/system/libbase/include -I$A/system/logging/liblog/include
	-I$A/hardware/libhardware/include
	-I$A/external/libexif -I$A/external/libjpeg-turbo -I$A/external/libyuv/files/include -I$A/external/tinyxml2"
srcs="$here/src/external-service.cpp $here/src/ExternalCameraProvider.cpp
	$(ls "$cam"/device/default/*.cpp "$cam"/common/default/*.cpp | grep -vE '/ExternalCameraDevice(Session)?\.cpp$')
	$here/src/ExternalCameraDevice.cpp $here/src/ExternalCameraDeviceSession.cpp
	$A/hardware/interfaces/common/support/NativeHandle.cpp
	$(find "$A/gen/aidl/src" -name '*.cpp' | sort)"
n=0
for f in $srcs; do
	n=$((n + 1))
	case $f in "$A"/gen/*) ;; *) echo "  $(basename "$f")" ;; esac
	$cc $flags $inc -c "$f" -o "$work/obj/$n-$(basename "$f" .cpp).o"
done
echo "  $(find "$A/gen/aidl/src" -name '*.cpp' | wc -l | tr -d ' ') files of the AIDL interfaces"
svc=android.hardware.camera.provider-V1-external-service-bacon
libs=$(sed 's/^/-l:/' "$here/stubs/libs.txt")
# shellcheck disable=SC2086
$cc -fuse-ld=lld -nostdlib++ -pie -o "$work/$svc" "$work"/obj/*.o -L"$work/stubs" \
	$libs -llog -lm -Wl,--no-undefined
"$bin/llvm-strip" "$work/$svc"
"$bin/llvm-readelf" -d "$work/$svc" | grep NEEDED
echo "::endgroup::"

name=camera-android-$version-$arch
pkg=$root/dist/$name
rm -rf "$pkg"
mkdir -p "$pkg/bin/hw" "$pkg/etc/init" "$pkg/etc/vintf/manifest" "$pkg/licenses"
cp "$work/$svc" "$pkg/bin/hw/"
cp "$here/etc/$svc.rc" "$pkg/etc/init/"
cp "$here/etc/$svc.xml" "$pkg/etc/vintf/manifest/"
cp "$here/etc/external_camera_config.xml" "$pkg/etc/"
cp "$root/LICENSE" "$pkg/licenses/bacon-contrib-LICENSE.txt"
cp "$A/README.md" "$pkg/licenses/AOSP.md"
cp "$A/hardware/interfaces/NOTICE" "$pkg/licenses/AOSP-NOTICE.txt"
cp "$A/external/libcxx/LICENSE.TXT" "$pkg/licenses/libcxx-LICENSE.txt"
cp "$A/external/libexif/COPYING" "$pkg/licenses/libexif-COPYING.txt"
cp "$A/external/libjpeg-turbo/LICENSE.md" "$pkg/licenses/libjpeg-turbo-LICENSE.md"
cp "$A/external/libyuv/files/LICENSE" "$pkg/licenses/libyuv-LICENSE.txt"
cp "$A/external/tinyxml2/LICENSE.TXT" "$pkg/licenses/tinyxml2-LICENSE.txt"
(cd "$root/dist" && COPYFILE_DISABLE=1 tar -czf "$name.tar.gz" "$name" && shasum -a 256 "$name.tar.gz")

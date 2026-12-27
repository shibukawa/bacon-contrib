#!/bin/sh
# Builds AOSP's external camera provider (the AIDL one:
# hardware/interfaces/camera/provider/default, device/default, common/default)
# of Android 14 or 17 for arm64 or x86_64 as
# android.hardware.camera.provider-V1-external-service-bacon, which takes the
# V4L2 cameras that bacon gives the guest (/dev/video0..7). No Android tree
# is needed: the AOSP sources and headers it takes, and the C++ of the AIDL
# and HIDL interfaces that AOSP's build generates, are in <android>/aosp/
# (see its README.md); it links against stubs of the device's libraries made
# from their symbols (<android>/stubs/).
#
# Needs: Linux on x86-64 (the NDK's toolchain), curl, unzip, python3; or
# NDK=DIR, an NDK of any host.
#
#   camera-android/build.sh ANDROID [PACKAGE_VERSION [ARCH]]
#
# ANDROID is 14 or 17; PACKAGE_VERSION is <android>-dev by default; ARCH is
# arm64 (the default) or x86_64. Writes
# dist/camera-android-<package version>-<arch>/ and a tar.gz of it, laid out
# as the files go into the image's vendor partition. AOSP=DIR builds with
# AOSP's projects in DIR/<project path> instead of <android>/aosp/ (its gen/
# is <android>/aosp/gen/ still); obj/*.d in the build directory list what
# each file includes.
set -eu
android=${1:?usage: build.sh ANDROID [PACKAGE_VERSION [ARCH]]}
version=${2:-$android-dev}
arch=${3:-arm64}
case $arch in
arm64) triple=aarch64-linux-android ;;
x86_64) triple=x86_64-linux-android ;;
*) echo "ARCH is arm64 or x86_64, not $arch" >&2; exit 2 ;;
esac
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
V=$here/$android
[ -f "$V/stubs/libs.txt" ] || { echo "ANDROID is 14 or 17, not $android" >&2; exit 2; }
work=$root/build/camera-android-$android-$arch
A=${AOSP:-$V/aosp}
gen=$V/aosp/gen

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
target=$triple$(json "android.$android.sdk")
cc="$bin/clang --target=$target --sysroot=$sysroot"
"$bin/clang" --version | head -1
echo "::endgroup::"

echo "::group::Stubs"
# A stub has the soname and the symbols of the device's library: functions
# that return, data of their sizes. The device's own libraries are used at
# run time.
for lib in $(cat "$V/stubs/libs.txt"); do
	awk '
		function hex(s,   i, n) { n = 0; s = tolower(s); for (i = 1; i <= length(s); i++) n = n * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1; return n }
		$1 == "F" { printf ".text\n.globl \"%s\"\n.type \"%s\",%%function\n\"%s\":\nret\n", $2, $2, $2 }
		$1 == "O" { n = hex($2); if (n == 0) n = 1
		            printf ".data\n.globl \"%s\"\n.type \"%s\",%%object\n.size \"%s\",%d\n\"%s\":\n.zero %d\n", $3, $3, $3, n, $3, n }
	' "$V/stubs/$lib.syms" > "$work/stubs/$lib.S"
	$cc -shared -nostdlib -Wl,-soname,"$lib" -o "$work/stubs/$lib" "$work/stubs/$lib.S"
done
ls "$work/stubs"/*.so | wc -l
echo "::endgroup::"

echo "::group::Build"
# The platform's libc++ (std::__1, as the device's libraries), not the
# NDK's. The AIDL interfaces are those of the VINTF
# (BINDER_STABILITY_SUPPORT). The paths of the sources are those under
# <android>/ (__FILE__), whichever the checkout.
cam=$A/hardware/interfaces/camera
fn=$A/frameworks/native
flags="-O2 -fPIC -fno-exceptions -fno-rtti -Wall -Wno-unused-parameter
	-Wno-deprecated-declarations -Wno-reorder-init-list -nostdinc++ -D__ANDROID_VNDK__ -D__ANDROID_VENDOR__
	-DBINDER_STABILITY_SUPPORT -ffile-prefix-map=$V/= -ffile-prefix-map=$A/=aosp/ -MD"
inc="-I$cam/provider/default -I$cam/device/default -I$cam/common/default/include
	-I$A/hardware/interfaces/common/support/include -I$gen/aidl/include -I$gen/hidl
	-I$A/system/media/camera/include -I$A/system/media/private/camera/include
	-I$fn/libs/binder/ndk/include_ndk -I$fn/libs/binder/ndk/include_cpp -I$fn/libs/binder/ndk/include_platform
	-I$fn/libs/gralloc/types/include -I$fn/libs/nativewindow/include -I$fn/libs/nativebase/include
	-I$fn/libs/arect/include -I$fn/libs/ui/include -I$fn/headers/media_plugin
	-I$A/system/libhidl/base/include -I$A/system/libhidl/transport/include
	-I$A/system/libfmq/include -I$A/system/libfmq/base
	-I$A/system/core/libutils/include -I$A/system/core/libcutils/include -I$A/system/core/libsystem/include
	-I$A/system/core/libsync/include -I$A/system/libbase/include -I$A/system/logging/liblog/include
	-I$A/hardware/libhardware/include
	-I$A/external/libexif -I$A/external/libjpeg-turbo -I$A/external/tinyxml2"
case $android in
14)
	# Android 14's libc++ (external/libcxx); the NDK's bionic headers have
	# the *_l functions that its fallback would define again. NDK r30 has no
	# PAGE_SIZE (16 KiB pages): Android 14's libraries, which FMQ's inline
	# code goes with, have 4 KiB.
	flags="-std=gnu++17 $flags -D_LIBCPP_SUPPORT_XLOCALE_POSIX_L_FALLBACK_H -DPAGE_SIZE=4096"
	inc="-isystem $A/external/libcxx/include $inc -I$A/external/libyuv/files/include" ;;
17)
	# The device's libc++ is the toolchain's (LLVM's), as the NDK's: its
	# headers, with the platform's configuration (17/include/__config_site:
	# std::__1). libui's GraphicBufferMapper takes the place of the HIDL
	# mappers in HandleImporter.
	flags="-std=gnu++20 $flags"
	inc="-isystem $V/include -isystem $sysroot/usr/include/c++/v1 $inc
		-I$fn/libs/ui/include_types -I$fn/libs/math/include -I$A/system/core/libutils/binder/include
		-I$A/hardware/libhardware/include_all -I$A/hardware/libhardware/include_vendor
		-I$A/external/libyuv/include" ;;
esac
# AOSP's files, but those of the same name in <android>/src/ (bacon's
# changes), in the order of the provider, the device and the common helpers.
srcs=
for f in external-service ExternalCameraProvider; do
	srcs="$srcs $V/src/$f.cpp"
done
for f in $(ls "$cam"/device/default/*.cpp "$cam"/common/default/*.cpp); do
	[ -f "$V/src/$(basename "$f")" ] || srcs="$srcs $f"
done
for f in $(ls "$V"/src/*.cpp); do
	case $(basename "$f") in external-service.cpp|ExternalCameraProvider.cpp) ;; *) srcs="$srcs $f" ;; esac
done
srcs="$srcs $A/hardware/interfaces/common/support/NativeHandle.cpp $(find "$gen/aidl/src" -name '*.cpp' | sort)"
n=0
for f in $srcs; do
	n=$((n + 1))
	case $f in "$gen"/*) ;; *) echo "  $(basename "$f")" ;; esac
	# shellcheck disable=SC2086
	$cc $flags $inc -c "$f" -o "$work/obj/$n-$(basename "$f" .cpp).o"
done
echo "  $(find "$gen/aidl/src" -name '*.cpp' | wc -l | tr -d ' ') files of the AIDL interfaces"
svc=android.hardware.camera.provider-V1-external-service-bacon
libs=$(sed 's/^/-l:/' "$V/stubs/libs.txt")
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
cp "$V/aosp/README.md" "$pkg/licenses/AOSP.md"
cp "$V/aosp/hardware/interfaces/NOTICE" "$pkg/licenses/AOSP-NOTICE.txt"
case $android in
14)
	cp "$V/aosp/external/libcxx/LICENSE.TXT" "$pkg/licenses/libcxx-LICENSE.txt"
	cp "$V/aosp/external/libyuv/files/LICENSE" "$pkg/licenses/libyuv-LICENSE.txt"
	cp "$V/aosp/external/tinyxml2/LICENSE.TXT" "$pkg/licenses/tinyxml2-LICENSE.txt" ;;
17)
	cp "$V/include/LICENSE.TXT" "$pkg/licenses/libcxx-LICENSE.txt"
	cp "$V/aosp/external/libyuv/LICENSE" "$pkg/licenses/libyuv-LICENSE.txt"
	cp "$V/aosp/external/tinyxml2/LICENSE.txt" "$pkg/licenses/tinyxml2-LICENSE.txt" ;;
esac
cp "$V/aosp/external/libexif/COPYING" "$pkg/licenses/libexif-COPYING.txt"
cp "$V/aosp/external/libjpeg-turbo/LICENSE.md" "$pkg/licenses/libjpeg-turbo-LICENSE.md"
(cd "$root/dist" && COPYFILE_DISABLE=1 tar -czf "$name.tar.gz" "$name" && shasum -a 256 "$name.tar.gz")

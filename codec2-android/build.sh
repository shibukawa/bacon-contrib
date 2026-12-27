#!/bin/sh
# Builds bacon's Codec2 HAL for Android 14 or 17 on arm64 or x86_64: the
# service (HIDL android.hardware.media.c2@1.2-service-bacon on 14, AIDL
# android.hardware.media.c2-service-bacon on 17; IComponentStore/default1)
# with its components (c2.bacon.*), whose pictures bacon decodes and encodes
# on the host's hardware. No Android tree is needed: the AOSP headers it
# takes are in aosp/ (see aosp/README.md), and it links against stubs of the
# device's libraries made from their symbols (stubs/). Android 17's are in
# 17/ (its source.json, aosp/, stubs/ and etc/).
#
# Needs: Linux on x86-64 (the NDK's toolchain), curl, unzip; or NDK=DIR, an
# NDK of any host.
#
#   codec2-android/build.sh [PACKAGE_VERSION [ARCH [ANDROID]]]
#
# ARCH is arm64 (the default) or x86_64, ANDROID 14 (the default) or 17.
# Writes dist/codec2-android-<package version>-<arch>/ and a tar.gz of it,
# laid out as the files go into the image's vendor partition.
set -eu
version=${1:-dev}
arch=${2:-arm64}
android=${3:-14}
case $arch in
arm64) triple=aarch64-linux-android ;;
x86_64) triple=x86_64-linux-android ;;
*) echo "ARCH is arm64 or x86_64, not $arch" >&2; exit 2 ;;
esac
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
case $android in
14) cfg=$here hal=hidl svc=android.hardware.media.c2@1.2-service-bacon work=$root/build/codec2-android-$arch
	xflags= xldflags= ;;
# Android 17's SimpleC2Component.cpp has conversions of libyuv, which the
# components do not use (and the vendor's libyuv.so has not all of them):
# they go with the unused sections.
17) cfg=$here/17 hal=aidl svc=android.hardware.media.c2-service-bacon work=$root/build/codec2-android-17-$arch
	xflags="-ffunction-sections -fdata-sections" xldflags=-Wl,--gc-sections ;;
*) echo "ANDROID is 14 or 17, not $android" >&2; exit 2 ;;
esac
A=$cfg/aosp

json() { python3 -c 'import json,sys
v = json.load(open(sys.argv[1]))
for k in sys.argv[2].split("."): v = v[k]
print(v)' "$cfg/source.json" "$1"; }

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
# run time. A symbol of a version (name@@VERSION, libbinder_ndk's) goes
# into a version script, which gives the stub the device's versions.
for lib in $(cat "$cfg/stubs/libs.txt"); do
	awk '
		function hex(s,   i, n) { n = 0; s = tolower(s); for (i = 1; i <= length(s); i++) n = n * 16 + index("0123456789abcdef", substr(s, i, 1)) - 1; return n }
		$1 == "F" { printf ".text\n.globl \"%s\"\n.type \"%s\",%%function\n\"%s\":\nret\n", $2, $2, $2 }
		$1 == "O" { n = hex($2); if (n == 0) n = 1
		            printf ".data\n.globl \"%s\"\n.type \"%s\",%%object\n.size \"%s\",%d\n\"%s\":\n.zero %d\n", $3, $3, $3, n, $3, n }
	' "$cfg/stubs/$lib.syms" | sed 's/@@[A-Za-z0-9_.]*"/"/g' > "$work/stubs/$lib.S"
	vs=
	if grep -q '@@' "$cfg/stubs/$lib.syms"; then
		awk '{ n = split($NF, p, "@@"); if (n == 2) v[p[2]] = v[p[2]] "\t" p[1] ";\n" }
			END { for (k in v) printf "%s {\n  global:\n%s};\n", k, v[k] }' "$cfg/stubs/$lib.syms" > "$work/stubs/$lib.map"
		vs=-Wl,--version-script,$work/stubs/$lib.map
	fi
	$cc -shared -nostdlib -Wl,-soname,"$lib" $vs -o "$work/stubs/$lib" "$work/stubs/$lib.S"
done
ls "$work/stubs"/*.so | wc -l
echo "::endgroup::"

echo "::group::Build"
# The platform's libc++ (std::__1, as the device's libraries), not the
# NDK's; the NDK's bionic headers have the *_l functions that libc++'s
# fallback would define again. NDK r30 has no PAGE_SIZE (16 KiB pages):
# Android 14's libraries, which FMQ's inline code goes with, have 4 KiB
# (Android 17's HAL has no FMQ in what it includes).
flags="-std=gnu++17 -O2 -fPIC -fno-exceptions -fno-rtti -Wall -Wno-unused-parameter
	-Wno-deprecated-declarations -nostdinc++ -D__ANDROID_VNDK__ -D__ANDROID_VENDOR__
	-D_LIBCPP_SUPPORT_XLOCALE_POSIX_L_FALLBACK_H -DPAGE_SIZE=4096"
av=$A/frameworks/av/media
inc="-isystem $A/external/libcxx/include
	-I$here/src
	-I$av/codec2/core/include -I$av/codec2/vndk/include -I$av/codec2/components/base/include
	-I$av/codec2/sfplugin/utils"
case $hal in
hidl) inc="$inc -I$av/codec2/hal/hidl/1.0/utils/include -I$av/codec2/hal/hidl/1.1/utils/include
	-I$av/codec2/hal/hidl/1.2/utils/include -I$av/module/bufferpool/2.0/include
	-I$av/libstagefright/foundation/include -I$av/module/foundation/include
	-I$A/gen/hidl -I$A/system/libhidl/base/include -I$A/system/libhidl/transport/include
	-I$A/system/libfmq/include -I$A/system/libfmq/base" ;;
aidl) inc="$inc -I$av/codec2/hal/aidl/include -I$av/codec2/hal/common/include
	-I$av/module/foundation/include -I$A/gen/aidl
	-I$A/frameworks/native/libs/binder/ndk/include_ndk -I$A/frameworks/native/libs/binder/ndk/include_platform
	-I$A/frameworks/native/libs/binder/ndk/include_cpp -I$A/system/libhidl/base/include
	-I$A/external/libyuv/include" ;;
esac
inc="$inc
	-I$A/system/core/libutils/include -I$A/system/core/libcutils/include -I$A/system/core/libsystem/include
	-I$A/system/libbase/include -I$A/system/logging/liblog/include -I$A/system/libhwbinder/include
	-I$A/frameworks/native/libs/nativewindow/include -I$A/frameworks/native/libs/nativebase/include
	-I$A/frameworks/native/libs/arect/include -I$A/hardware/libhardware/include
	-I$A/frameworks/native/headers/media_plugin -I$A/frameworks/native/headers/media_plugin/media/openmax"
for f in "$here"/src/*.cpp "$here"/src/$hal/*.cpp "$av"/codec2/components/base/SimpleC2Component.cpp "$av"/codec2/components/base/SimpleC2Interface.cpp; do
	echo "  $(basename "$f")"
	$cc $flags $xflags $inc -c "$f" -o "$work/obj/$(basename "$f" .cpp).o"
done
# The libraries in the order of stubs/libs.txt: the service's NEEDED.
libs=$(for lib in $(cat "$cfg/stubs/libs.txt"); do printf ' -l:%s' "$lib"; done)
$cc -fuse-ld=lld -nostdlib++ -pie -o "$work/$svc" "$work"/obj/*.o -L"$work/stubs" \
	$libs -llog -lm $xldflags -Wl,--no-undefined
"$bin/llvm-strip" "$work/$svc"
echo "::endgroup::"

name=codec2-android-$version-$arch
pkg=$root/dist/$name
rm -rf "$pkg"
mkdir -p "$pkg/bin/hw" "$pkg/etc/init" "$pkg/etc/vintf/manifest" "$pkg/licenses"
cp "$work/$svc" "$pkg/bin/hw/"
cp "$cfg/etc/$svc.rc" "$pkg/etc/init/"
cp "$cfg/etc/$svc.xml" "$pkg/etc/vintf/manifest/"
cp "$here/etc/media_codecs_bacon.xml" "$pkg/etc/"
cp "$root/LICENSE" "$pkg/licenses/bacon-contrib-LICENSE.txt"
cp "$A/README.md" "$pkg/licenses/AOSP.md"
cp "$A/frameworks/av/NOTICE" "$pkg/licenses/AOSP-NOTICE.txt"
cp "$A/external/libcxx/LICENSE.TXT" "$pkg/licenses/libcxx-LICENSE.txt"
if [ -f "$A/external/libyuv/LICENSE" ]; then cp "$A/external/libyuv/LICENSE" "$pkg/licenses/libyuv-LICENSE.txt"; fi
(cd "$root/dist" && COPYFILE_DISABLE=1 tar -czf "$name.tar.gz" "$name" && shasum -a 256 "$name.tar.gz")

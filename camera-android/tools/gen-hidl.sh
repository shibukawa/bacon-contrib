#!/bin/sh
# Writes the C++ headers of the HIDL interfaces that the camera HAL includes,
# with hidl-gen (tools/build-hidl-gen.sh builds it, as codec2-android's), in a
# Debian container with the AOSP projects in /aosp/<project with _ for />.
set -e
O=/aosp/out/hidl-headers-camera; rm -rf $O; mkdir -p $O
R="-r android.hardware:/aosp/hardware_interfaces -r android.hidl:/aosp/system_libhidl/transport"
for p in android.hidl.base@1.0 android.hidl.safe_union@1.0 android.hidl.manager@1.0 \
  android.hardware.graphics.common@1.0 android.hardware.graphics.common@1.1 android.hardware.graphics.common@1.2 \
  android.hardware.graphics.mapper@2.0 android.hardware.graphics.mapper@2.1 android.hardware.graphics.mapper@3.0 \
  android.hardware.graphics.mapper@4.0; do
  /aosp/out/hidl-gen -o $O -L c++-headers $R $p
  echo "$p"
done
find $O -name '*.h' | wc -l

#!/bin/sh
set -e
O=/aosp/out/hidl-headers; rm -rf $O; mkdir -p $O
R="-r android.hardware:/aosp/hardware_interfaces -r android.hidl:/aosp/system_libhidl/transport"
for p in android.hidl.base@1.0 android.hidl.safe_union@1.0 android.hidl.manager@1.0 android.hidl.manager@1.1 android.hidl.manager@1.2 \
  android.hardware.graphics.common@1.0 android.hardware.graphics.common@1.1 android.hardware.graphics.common@1.2 \
  android.hardware.graphics.bufferqueue@1.0 android.hardware.graphics.bufferqueue@2.0 \
  android.hardware.media@1.0 android.hardware.media.omx@1.0 android.hardware.media.bufferpool@2.0 \
  android.hardware.media.c2@1.0 android.hardware.media.c2@1.1 android.hardware.media.c2@1.2; do
  /aosp/out/hidl-gen -o $O -L c++-headers $R $p
  echo "$p"
done
find $O -name '*.h' | wc -l

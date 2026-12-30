#!/bin/sh
# Builds hidl-gen for Linux from AOSP's sources: hidl-gen, libbase, liblog (host parts).
set -e
A=/aosp
O=/aosp/out/hidl-gen-build
rm -rf $O; mkdir -p $O; cd $O
CXX="clang++ -std=gnu++20 -O1 -w -D_GNU_SOURCE -DHOST -include stdint.h -include string.h -include cstring -include algorithm -include memory -include functional"
INC="-I$A/system_libhwbinder/include -I$A/system_core/libutils/include -I$A/system_core/libsystem/include -I$A/system_libbase/include -I$A/system_logging/liblog/include -I$A/system_core/libcutils/include -I$A/system_tools_hidl -I$A/system_tools_hidl/utils/include -I$A/system_tools_hidl/utils/include/hidl-util -I$A/system_tools_hidl/host_utils/include/hidl-util -I$A/system_tools_hidl/host_utils/include -I$A/system_tools_hidl/hashing/include -I$O -I/usr/include/jsoncpp"
# libbase (the parts that a host tool needs)
for f in chrono_utils errors_unix file hex logging mapped_file parsebool parsenetaddress posix_strerror_r process properties stringprintf strings threads; do
  if [ $f = posix_strerror_r ]; then
    clang++ -std=gnu++20 -O1 -w $INC -c $A/system_libbase/$f.cpp -o base_$f.o
  else
    $CXX $INC -c $A/system_libbase/$f.cpp -o base_$f.o
  fi
done
# liblog for the host
for f in log_event_list log_event_write logger_name logger_read logger_write logprint properties; do
  [ -f $A/system_logging/liblog/$f.cpp ] && $CXX $INC -I$A/system_logging/liblog -c $A/system_logging/liblog/$f.cpp -o log_$f.o
done
# the grammar
bison -Wno-other --defines=hidl-gen_y.h -o hidl-gen_y.cpp $A/system_tools_hidl/hidl-gen_y.yy
flex -o hidl-gen_l.cpp $A/system_tools_hidl/hidl-gen_l.ll
for f in $A/system_tools_hidl/*.cpp $A/system_tools_hidl/utils/*.cpp $A/system_tools_hidl/host_utils/*.cpp $A/system_tools_hidl/hashing/*.cpp hidl-gen_y.cpp hidl-gen_l.cpp; do
  b=$(basename $f .cpp)
  $CXX $INC -c $f -o hg_$b.o
done
clang++ -o /aosp/out/hidl-gen *.o -ljsoncpp -lcrypto -lpthread
/aosp/out/hidl-gen -h 2>&1 | head -3 || true

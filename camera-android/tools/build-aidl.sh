#!/bin/sh
# Builds Android 14's aidl compiler for Linux from AOSP's sources:
# system/tools/aidl, libbase, liblog (host parts). Run in a Debian container
# (clang bison flex libfmt-dev libgtest-dev) with the projects in
# /aosp/<project with _ for />; writes /aosp/out/aidl.
set -e
A=/aosp
O=/aosp/out/aidl-build
rm -rf $O; mkdir -p $O; cd $O
CXX="clang++ -std=gnu++17 -O1 -w -D_GNU_SOURCE -DHOST -include stdint.h -include string.h -include cstring -include algorithm -include memory -include functional"
INC="-I$A/system_libbase/include -I$A/system_logging/liblog/include -I$A/system_core/libcutils/include -I$A/system_tools_aidl -I$O"
for f in chrono_utils errors_unix file hex logging mapped_file parsebool posix_strerror_r process properties stringprintf strings threads; do
	if [ $f = posix_strerror_r ]; then # the POSIX strerror_r, not GNU's
		clang++ -std=gnu++17 -O1 -w $INC -c $A/system_libbase/$f.cpp -o base_$f.o
	else
		$CXX $INC -c $A/system_libbase/$f.cpp -o base_$f.o
	fi
done
for f in log_event_list log_event_write logger_name logger_read logger_write logprint properties; do
	[ -f $A/system_logging/liblog/$f.cpp ] && $CXX $INC -I$A/system_logging/liblog -c $A/system_logging/liblog/$f.cpp -o log_$f.o
done
bison -Wno-other --defines=aidl_language_y.h -o aidl_language_y.cpp $A/system_tools_aidl/aidl_language_y.yy
flex -o aidl_language_l.cpp $A/system_tools_aidl/aidl_language_l.ll
for f in aidl_checkapi aidl_const_expressions aidl_dumpapi aidl_language aidl_to_cpp_common aidl_to_cpp \
	aidl_to_java aidl_to_ndk aidl_to_rust aidl_typenames aidl ast_java check_valid code_writer comments \
	diagnostics generate_aidl_mappings generate_cpp generate_cpp_analyzer generate_java_binder generate_java \
	generate_ndk generate_rust import_resolver io_delegate location logging options parser permission \
	preprocess main; do
	$CXX $INC -c $A/system_tools_aidl/$f.cpp -o aidl_$f.o
done
$CXX $INC -c aidl_language_y.cpp -o aidl_y.o
$CXX $INC -c aidl_language_l.cpp -o aidl_l.o
clang++ -o /aosp/out/aidl *.o -lfmt -lgtest -lpthread
/aosp/out/aidl --help 2>&1 | head -1 || true

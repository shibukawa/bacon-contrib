#!/bin/sh
# Writes the symbol lists of the device's libraries that the camera HAL
# links with (LIBDIR: copies of them, as a vendor process finds them in
# /vendor/lib64, /apex/com.android.vndk.v34/lib64 and /system/lib64), from
# which build.sh makes stub libraries to link against:
#
#   stubs/update.sh LIBDIR
#
# A line is "F name" (a function) or "O size name" (data). Without the
# symbols' versions (libbinder_ndk's LIBBINDER_NDK*): the dynamic linker
# binds a reference without one to the default version.
set -eu
here=$(cd "$(dirname "$0")" && pwd)
nm=${NM:-llvm-nm}
for lib in $(cat "$here/libs.txt"); do
	"$nm" -D --defined-only -S --format=posix "$1/$lib" | awk '
		{ sub(/@.*/, "", $1) }
		$2 ~ /^[TtWwi]$/ { print "F " $1; next }
		$2 ~ /^[DdBbVvRru]$/ { print "O " (NF >= 4 ? $4 : "0") " " $1 }' | sort -u > "$here/$lib.syms"
	echo "$lib: $(wc -l < "$here/$lib.syms") symbols"
done

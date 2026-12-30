#!/bin/sh
# Writes the symbol lists of the device's libraries that bacon's Codec2 HAL
# links with, from which build.sh makes stub libraries to link against:
#
#   stubs/update.sh LIBDIR...                         # Android 14
#   STUBS=17/stubs stubs/update.sh LIBDIR...          # Android 17
#
# LIBDIRs hold copies of the libraries as a vendor process finds them, in
# that order: /vendor/lib64, /apex/com.android.vndk.v34/lib64 and
# /system/lib64 on Android 14; /vendor/lib64 and /system/lib64 (libbinder_ndk)
# on 17. STUBS (this directory by default) has libs.txt, the libraries.
#
# A line is "F name" (a function) or "O size name" (data).
set -eu
here=${STUBS:-$(cd "$(dirname "$0")" && pwd)}
nm=${NM:-llvm-nm}
for lib in $(cat "$here/libs.txt"); do
	file=
	for dir in "$@"; do
		if [ -f "$dir/$lib" ]; then file=$dir/$lib; break; fi
	done
	[ -n "$file" ] || { echo "$lib is in none of $*" >&2; exit 1; }
	"$nm" -D --defined-only -S --format=posix "$file" | awk '
		$2 ~ /^[TtWwi]$/ { print "F " $1; next }
		$2 ~ /^[DdBbVvRru]$/ { print "O " (NF >= 4 ? $4 : "0") " " $1 }' | sort -u > "$here/$lib.syms"
	echo "$lib: $(wc -l < "$here/$lib.syms") symbols ($file)"
done

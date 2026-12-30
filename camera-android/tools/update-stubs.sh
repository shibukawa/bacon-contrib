#!/bin/sh
# Writes the symbol lists of the device's libraries that the camera HAL of an
# Android version links with (<android>/stubs/libs.txt), from which build.sh
# makes stub libraries to link against. LIBDIR: copies of the directories in
# which a vendor process finds them, in its order (14: /vendor/lib64,
# /apex/com.android.vndk.v34/lib64, /system/lib64; 17: /vendor/lib64,
# /system/lib64); a library is taken from the first that has it.
#
#   tools/update-stubs.sh ANDROID LIBDIR...
#
# A library that the copies lack is taken from <android>/stubs/<lib>.map.txt,
# its symbol map in AOSP (17's libsync: the image has it in /system/lib64,
# the copies do not), as functions.
#
# A line is "F name" (a function) or "O size name" (data). Without the
# symbols' versions (libbinder_ndk's LIBBINDER_NDK*): the dynamic linker
# binds a reference without one to the default version. NM: llvm-nm (the
# NDK's).
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)/$1
shift
nm=${NM:-llvm-nm}
for lib in $(cat "$here/stubs/libs.txt"); do
	file=
	for dir in "$@"; do
		[ -f "$dir/$lib" ] && { file=$dir/$lib; break; }
	done
	if [ -z "$file" ]; then
		[ -f "$here/stubs/$lib.map.txt" ] || { echo "$lib: not in $*" >&2; exit 1; }
		awk '/^ *global:/ { g = 1; next } /^ *local:/ { g = 0 } g && /;/ { sub(/;.*/, ""); gsub(/[ \t]/, ""); print "F " $0 }' \
			"$here/stubs/$lib.map.txt" | sort -u > "$here/stubs/$lib.syms"
		echo "$lib: $(wc -l < "$here/stubs/$lib.syms") symbols ($lib.map.txt)"
		continue
	fi
	"$nm" -D --defined-only -S --format=posix "$file" | awk '
		{ sub(/@.*/, "", $1) }
		$2 ~ /^[TtWwi]$/ { print "F " $1; next }
		$2 ~ /^[DdBbVvRru]$/ { print "O " (NF >= 4 ? $4 : "0") " " $1 }' | sort -u > "$here/stubs/$lib.syms"
	echo "$lib: $(wc -l < "$here/stubs/$lib.syms") symbols ($file)"
done

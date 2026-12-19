#!/bin/sh
# Runs in Alpine, started by build.sh: builds the programs with musl into
# /out, static and not PIE (ET_EXEC at a low address, what bacon translates
# ahead of time on macOS without Hypervisor.framework), and some of them as
# static PIE too, to compare.
#
# /testbin is this directory, /w has the unpacked sources of source.json.
set -eu
apk add -q --no-progress build-base linux-headers perl
echo "musl $(apk list -I musl 2>/dev/null | sed -n 's/^musl-\([^ ]*\) .*/\1/p'), $(gcc --version | head -1)" >>/out/buildinfo.txt

S=/testbin/src
EXEC="-O2 -static -no-pie -fno-pie"
PIE="-O2 -static-pie -fPIE"

gcc $EXEC -o /out/hello-musl $S/hello.c
gcc $EXEC -pthread -o /out/bench-musl $S/bench.c
gcc $PIE -pthread -o /out/bench-musl-pie $S/bench.c
g++ $EXEC -o /out/exc-musl $S/exc.cc
gcc $EXEC -o /out/alt-musl $S/alt.c
gcc $EXEC -o /out/micro-musl $S/micro.c
gcc $PIE -o /out/micro-musl-pie $S/micro.c

# Lua: the interpreter loop is one large switch.
for v in exec pie; do
	rm -rf /w/lua && cp -r /w/lua-src /w/lua
	if [ $v = exec ]; then
		make -C /w/lua -s -j"$(nproc)" posix MYCFLAGS=-fno-pie MYLDFLAGS="-static -no-pie" >/dev/null
		cp /w/lua/src/lua /out/lua-musl
	else
		make -C /w/lua -s -j"$(nproc)" posix MYCFLAGS=-fPIE MYLDFLAGS=-static-pie >/dev/null
		cp /w/lua/src/lua /out/lua-musl-pie
	fi
done

# SQLite: the amalgamation and its shell.
Q="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
gcc $EXEC $Q -o /out/sqlite3-musl /w/sqlite/shell.c /w/sqlite/sqlite3.c
gcc $PIE $Q -o /out/sqlite3-musl-pie /w/sqlite/shell.c /w/sqlite/sqlite3.c

# BusyBox: the default configuration, static and not PIE. tc does not build
# with the headers of current kernels.
rm -rf /w/busybox && cp -r /w/busybox-src /w/busybox
cd /w/busybox
make -s defconfig >/dev/null
sed -i -e 's/^# CONFIG_STATIC is not set/CONFIG_STATIC=y/' -e 's/^CONFIG_PIE=y/# CONFIG_PIE is not set/' \
	-e 's/^CONFIG_TC=y/# CONFIG_TC is not set/' .config
if ! make -j"$(nproc)" EXTRA_CFLAGS=-fno-pie EXTRA_LDFLAGS=-no-pie >/w/busybox.log 2>&1; then
	tail -40 /w/busybox.log
	exit 1
fi
cp busybox /out/busybox-musl
cp .config /out/busybox.config

#!/bin/sh
# Runs in Debian, started by build.sh: builds the programs with glibc into
# /out, static and not PIE. It also collects the copyright files of the
# libraries that are linked into the programs (of musl too, which Alpine
# does not ship), and fetches the source of glibc, which goes with the
# release (LGPL).
#
# /testbin is this directory.
set -eu
export DEBIAN_FRONTEND=noninteractive
sed -i 's/^Types: deb$/Types: deb deb-src/' /etc/apt/sources.list.d/debian.sources
apt-get update -qq >/dev/null
apt-get install -y -qq --no-install-recommends gcc g++ libc6-dev musl >/dev/null
glibc=$(dpkg-query -W -f '${source:Version}' libc6)
echo "glibc $glibc, $(gcc --version | head -1)" >>/out/buildinfo.txt

S=/testbin/src
EXEC="-O2 -static -no-pie -fno-pie"
gcc $EXEC -o /out/hello-glibc $S/hello.c
gcc $EXEC -pthread -o /out/bench-glibc $S/bench.c
g++ $EXEC -o /out/exc-glibc $S/exc.cc

mkdir -p /out/licenses
cp /usr/share/doc/libc6/copyright /out/licenses/glibc-copyright.txt
cp /usr/share/doc/libstdc++6/copyright /out/licenses/gcc-runtime-copyright.txt
cp /usr/share/doc/musl/copyright /out/licenses/musl-copyright.txt

mkdir -p /out/sources/glibc
cd /out/sources/glibc
apt-get source -qq --download-only "glibc=$glibc" >/dev/null

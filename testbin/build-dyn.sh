#!/bin/sh
# Runs in Go's image for Alpine or for Debian, started by build.sh: builds the
# programs that are linked dynamically and not PIE (ET_EXEC with an
# interpreter) into /out/NAME-SUFFIX: C, C++, and Go with cgo. Puts the
# loader and the libraries that they need, copied (no links) at their paths
# in this image, into /out/rootfs/SUFFIX (C and Go) and
# /out/rootfs/SUFFIX-cxx (C++). Fetches the sources of the libraries under
# the GPL and the LGPL that go into those trees.
#
#   build-dyn.sh alpine|debian
#
# /testbin is this directory, /w is for the build.
set -eu
sfx=$1
S=/testbin/src/dyn
if [ "$sfx" = alpine ]; then
	apk add -q --no-progress gcc g++ musl-dev binutils abuild git
else
	export DEBIAN_FRONTEND=noninteractive
	sed -i 's/^Types: deb$/Types: deb deb-src/' /etc/apt/sources.list.d/debian.sources
	apt-get update -qq >/dev/null
fi
echo "$sfx: $(go version), $(gcc --version | head -1)" >>/out/buildinfo.txt

gcc -O2 -no-pie -o "/out/dyn-$sfx" $S/dyn.c -lpthread
g++ -O2 -no-pie -o "/out/dyncpp-$sfx" $S/dyncpp.cpp

# Go: modules as go.sum has them, only the Go of the image.
export CGO_ENABLED=1 GOTOOLCHAIN=local GOFLAGS="-buildvcs=false -trimpath -mod=readonly" GOPATH=/w/go-$sfx
for p in cgo cgosqlite; do
	rm -rf "/w/$p" && cp -r "$S/$p" "/w/$p"
	tags=
	[ $p = cgo ] && tags=netcgo
	(cd "/w/$p" && go build -tags "$tags" -o "/out/$p-$sfx" .)
done

# put FILE ROOT: copies FILE (what a link points to) into ROOT, at its path.
put() {
	mkdir -p "$2$(dirname "$1")"
	cp -L "$1" "$2$1"
}
# need ELF ROOT: puts the interpreter of ELF and the libraries it needs, and
# those that they need, into ROOT, from where the loader of this image
# looks for them.
need() {
	local interp n d found
	interp=$(readelf -lW "$1" | sed -n 's/.*Requesting program interpreter: \(.*\)]$/\1/p')
	[ -z "$interp" ] || [ -f "$2$interp" ] || put "$interp" "$2"
	for n in $(readelf -dW "$1" | sed -n 's/.*(NEEDED).*\[\(.*\)\]$/\1/p'); do
		found=
		for d in /lib /usr/lib /lib/aarch64-linux-gnu /usr/lib/aarch64-linux-gnu; do
			if [ -e "$d/$n" ]; then
				found=$d/$n
				break
			fi
		done
		[ -n "$found" ] || { echo "$1 needs $n, which is not here" >&2; exit 1; }
		if [ ! -f "$2$found" ]; then
			put "$found" "$2"
			need "$found" "$2"
		fi
	done
}
root=/out/rootfs/$sfx
need "/out/dyn-$sfx" "$root"
need "/out/cgo-$sfx" "$root"
need "/out/cgosqlite-$sfx" "$root"
need "/out/dyncpp-$sfx" "$root-cxx"
for r in "$root" "$root-cxx"; do
	mkdir -p "$r/etc"
	cp /testbin/rootfs-etc/passwd /testbin/rootfs-etc/hosts "$r/etc/"
	[ "$sfx" = alpine ] || cp /testbin/rootfs-etc/nsswitch.conf "$r/etc/"
	find "$r" -type f | sed "s|^/out/|  |"
done

# Licenses of what goes into the programs beside the C library: Go and
# go-sqlite3 (which has SQLite in it).
mkdir -p /out/licenses/go /out/licenses/go-sqlite3
cp "$(go env GOROOT)/LICENSE" /out/licenses/go/LICENSE
cp /w/go-$sfx/pkg/mod/github.com/mattn/go-sqlite3@*/LICENSE /out/licenses/go-sqlite3/LICENSE

# Sources of the libraries in the trees under the GPL and the LGPL (musl is
# under the MIT license): libstdc++ and libgcc_s of GCC, and glibc.
if [ "$sfx" = alpine ]; then
	v=$(apk list -I libstdc++ 2>/dev/null | sed -n 's/^libstdc++-\([^ ]*\) .*/\1/p')
	branch=$(sed -n 's/^VERSION_ID=\([0-9]*\.[0-9]*\).*/\1/p' /etc/os-release)-stable
	# From the mirror on GitHub: Alpine's GitLab turns away downloads by
	# programs.
	git clone -q --depth 1 --filter=blob:none --sparse -b "$branch" https://github.com/alpinelinux/aports /w/aports
	git -C /w/aports sparse-checkout set main/gcc
	echo "  aports $branch $(git -C /w/aports rev-parse HEAD)" >>/out/buildinfo.txt
	cd /w/aports/main/gcc
	have=$(set +u; . ./APKBUILD; echo "$pkgver-r$pkgrel")
	[ "$have" = "$v" ] || { echo "aports $branch has gcc $have, the image has libstdc++ $v" >&2; exit 1; }
	mkdir -p /out/sources/alpine-gcc
	mkdir -p /out/sources/alpine-gcc/aports-main-gcc
	cp -r ./* /out/sources/alpine-gcc/aports-main-gcc/
	SRCDEST=/out/sources/alpine-gcc abuild -F fetch
	(SRCDEST=/out/sources/alpine-gcc abuild -F verify)
else
	for pkg in libc6 libstdc++6; do
		src=$(dpkg-query -W -f '${source:Package}' $pkg)
		ver=$(dpkg-query -W -f '${source:Version}' $pkg)
		mkdir -p "/out/sources/$src" && cd "/out/sources/$src"
		apt-get source -qq --download-only "$src=$ver" >/dev/null
	done
fi

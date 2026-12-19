#!/bin/bash
# Builds the test programs of bacon for Linux arm64 in containers of pinned
# images, checks that each is the kind of ELF file it is meant to be, runs
# each of them here, on Linux, and packages them with what they printed, for
# bacon's tests to compare with.
#
# Needs: Linux on arm64 with Docker, curl, python3, readelf and file (GitHub's
# ubuntu-24.04-arm runner has them).
#
#   testbin/build.sh [PACKAGE_VERSION]
#
# Writes dist/testbin-<package version>-linux-arm64/ and a tar.gz of it, and
# dist/testbin-<package version>-sources.tar.gz: the sources of the programs
# under the GPL and the LGPL in the package, and these scripts.
set -euo pipefail
version=${1:-dev}
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
work=$root/build/testbin
[ "$(uname -s)/$(uname -m)" = Linux/aarch64 ] || { echo "this builds on Linux arm64" >&2; exit 1; }
# The time of the last commit, for the files in the archives.
export SOURCE_DATE_EPOCH=$(git -C "$root" log -1 --format=%ct 2>/dev/null || date +%s)

# json PATH prints a value of source.json: json lua.url
json() { python3 -c 'import json,sys
v = json.load(open(sys.argv[1]))
for k in sys.argv[2].split("."): v = v[k]
print(v)' "$here/source.json" "$1"; }

rm -rf "$work"
mkdir -p "$work/dl" "$work/w" "$work/out"

echo "::group::Toolchain"
docker version --format 'docker {{.Server.Version}}'
for i in alpine debian rust go-alpine go-debian; do docker pull -q "$(json images.$i)"; done
echo "::endgroup::"

echo "::group::Source"
for s in lua sqlite busybox; do
	f=$work/dl/$(basename "$(json $s.url)")
	curl -fsSL --retry 3 -o "$f" "$(json $s.url)"
	echo "$(json $s.sha256)  $f" | sha256sum -c -
done
mkdir "$work/w/lua-src" "$work/w/sqlite" "$work/w/busybox-src"
tar -C "$work/w/lua-src" --strip-components 1 -xzf "$work/dl/lua-$(json lua.version).tar.gz"
python3 -c 'import sys, zipfile; zipfile.ZipFile(sys.argv[1]).extractall(sys.argv[2])' "$work/dl/$(basename "$(json sqlite.url)")" "$work/w"
mv "$work"/w/sqlite-amalgamation-*/* "$work/w/sqlite/"
tar -C "$work/w/busybox-src" --strip-components 1 -xjf "$work/dl/busybox-$(json busybox.version).tar.bz2"
echo "::endgroup::"

# incontainer IMAGE SCRIPT ARGS...: runs a script of this directory in a
# container, with the sources at /w and the results going to /out.
incontainer() {
	local im=$1 script=$2
	shift 2
	echo "::group::Build ($script)"
	docker run --rm --network "${NET:-bridge}" -v "$here:/testbin:ro" -v "$work/w:/w" -v "$work/out:/out" \
		-e SOURCE_DATE_EPOCH "$(json images.$im)" \
		sh -c 'sh "/testbin/$0" "$@"; s=$?; chown -R '"$(id -u):$(id -g)"' /w /out; exit $s' "$script" "$@"
	echo "::endgroup::"
}
incontainer alpine build-musl.sh
incontainer debian build-glibc.sh
NET=none incontainer rust build-rust.sh "$(json rust.version)"
incontainer go-alpine build-dyn.sh alpine
incontainer go-debian build-dyn.sh debian

name=testbin-$version-linux-arm64
pkg=$root/dist/$name
rm -rf "$pkg"
mkdir -p "$pkg/bin" "$pkg/data" "$pkg/licenses"
for f in "$work"/out/*; do
	case $f in *.txt | *.config | */licenses | */sources | */rootfs) continue ;; esac
	install -m 755 "$f" "$pkg/bin/"
done
install -m 644 "$here"/data/* "$pkg/data/"
# The loaders and libraries of the programs linked dynamically, and the
# files of /etc they read.
cp -r "$work/out/rootfs" "$pkg/"
chmod -R u=rwX,go=rX "$pkg/rootfs"

echo "::group::Check"
# Static and not PIE: ET_EXEC without an interpreter; -pie: ET_DYN without;
# -alpine and -debian: ET_EXEC with an interpreter, in its rootfs.
for f in "$pkg"/bin/*; do
	file -b "$f" | sed "s|^|  $(basename "$f"): |"
	type=$(readelf -h "$f" | sed -n 's/^ *Type: *\([A-Z]*\) .*/\1/p')
	machine=$(readelf -h "$f" | sed -n 's/^ *Machine: *//p')
	interp=$(readelf -lW "$f" | grep -c 'INTERP' || true)
	case $f in *-pie) want=DYN wantinterp=0 ;; *-alpine | *-debian) want=EXEC wantinterp=1 ;; *) want=EXEC wantinterp=0 ;; esac
	if [ "$type" != $want ] || [ "$interp" != $wantinterp ] || [ "$machine" != AArch64 ]; then
		echo "$f: $type, $interp interpreter, $machine; it has to be $want with $wantinterp interpreter, AArch64" >&2
		exit 1
	fi
done
# Nothing in the package is a link: bacon's tests do not unpack them.
if [ -n "$(find "$pkg" -type l)" ]; then
	find "$pkg" -type l >&2
	exit 1
fi
echo "::endgroup::"

echo "::group::Run"
python3 "$here/expect.py" "$pkg"
echo "::endgroup::"

cp "$work/out/buildinfo.txt" "$pkg/"
cp "$here/../LICENSE" "$pkg/licenses/LICENSE.txt"
cp "$here/NOTICE" "$pkg/licenses/NOTICE.txt"
cp -r "$work"/out/licenses/* "$pkg/licenses/"
sed -n '/^\* Copyright/,/^\*\*\*\*/p' "$work/w/lua-src/src/lua.h" | sed 's/^\* \{0,1\}//; /^\*\*\*/d' >"$pkg/licenses/lua-COPYRIGHT.txt"
cp "$work/w/busybox-src/LICENSE" "$pkg/licenses/busybox-LICENSE.txt"
grep -q 'Permission is hereby granted' "$pkg/licenses/lua-COPYRIGHT.txt"

# reproducible ARCHIVE DIR: a tar.gz of the files below DIR, the same for the
# same files.
reproducible() {
	tar -C "$2" --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$SOURCE_DATE_EPOCH" -cf - . | gzip -9n >"$1"
}
reproducible "$root/dist/$name.tar.gz" "$pkg"

src=$work/sources
mkdir -p "$src/testbin"
cp -r "$work"/out/sources/* "$src/"
cp "$work/dl/busybox-$(json busybox.version).tar.bz2" "$work/out/busybox.config" "$src/"
cp -r "$here"/* "$src/testbin/"
reproducible "$root/dist/testbin-$version-sources.tar.gz" "$src"
(cd "$root/dist" && sha256sum -- "$name.tar.gz" "testbin-$version-sources.tar.gz" && du -h -- *.tar.gz)

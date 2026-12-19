#!/bin/sh
# Runs in the Rust image for Alpine, started by build.sh: builds the Rust
# program with musl into /out, static and not PIE. (Rust links musl targets
# with its own crt1.o, so -C relocation-model=pie still gives ET_EXEC.)
#
# /testbin is this directory, /w is for the build.
set -eu
want=$1
have=$(rustc --version | cut -d' ' -f2)
[ "$have" = "$want" ] || { echo "rustc is $have, source.json says $want" >&2; exit 1; }
echo "$(rustc --version)" >>/out/buildinfo.txt

target=aarch64-unknown-linux-musl
rm -rf /w/rust && cp -r /testbin/src/rust /w/rust
cd /w/rust
RUSTFLAGS="-C target-feature=+crt-static -C relocation-model=static --remap-path-prefix=/w/rust=." \
	cargo build -q --release --locked --offline --target $target --target-dir /w/rust-target
cp /w/rust-target/$target/release/testbin-rust /out/rust-musl

mkdir -p /out/licenses
sysroot=$(rustc --print sysroot)
for f in COPYRIGHT LICENSE-APACHE LICENSE-MIT; do
	p=$(find "$sysroot/share/doc" -name "$f*" | head -1)
	[ -n "$p" ] || { echo "no $f in $sysroot/share/doc" >&2; exit 1; }
	cp "$p" "/out/licenses/rust-$f.txt"
done

#!/bin/sh
# Fetches the parts of AOSP's projects that the camera HAL of an Android
# version is built from (tools/aosp-<android>.txt: a project and its paths
# on each line, a directory ending in /), at a tag, from
# android.googlesource.com (gitiles), into DIR/<project path>, and prints the
# commit of each project as aosp/README.md's table has it:
#
#   tools/fetch-aosp.sh ANDROID TAG DIR [PROJECT...]
set -eu
here=$(cd "$(dirname "$0")" && pwd)
android=$1 tag=$2 out=$3
shift 3
G=https://android.googlesource.com
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
get() { # URL FILE: retried, gitiles answers 503 at times
	for i in 1 2 3 4 5; do
		curl -fsSL -o "$2" "$1" && return
		sleep $((i * 5))
	done
	echo "cannot fetch $1" >&2
	exit 1
}
grep -v '^#' "$here/aosp-$android.txt" > "$tmp/list"
while read -r project paths; do
	[ -n "$project" ] || continue
	if [ $# -gt 0 ]; then case " $* " in *" $project "*) ;; *) continue ;; esac; fi
	get "$G/platform/$project/+refs/tags/$tag?format=TEXT" "$tmp/refs"
	commit=$(awk -v t="refs/tags/$tag" '$2 == t "^{}" { c = $1 } $2 == t && c == "" { d = $1 } END { print c != "" ? c : d }' "$tmp/refs")
	[ -n "$commit" ] || { echo "no $tag in $project" >&2; exit 1; }
	for p in $paths; do
		case $p in
		*/) mkdir -p "$out/$project/$p"
		    get "$G/platform/$project/+archive/$commit/${p%/}.tar.gz" "$tmp/a.tar.gz"
		    tar -xzf "$tmp/a.tar.gz" -C "$out/$project/$p" ;;
		*) mkdir -p "$out/$project/$(dirname "$p")"
		   get "$G/platform/$project/+/$commit/$p?format=TEXT" "$tmp/f"
		   base64 -d < "$tmp/f" > "$out/$project/$p" ;;
		esac
	done
	echo "| platform/$project | $tag | $commit |"
done < "$tmp/list"

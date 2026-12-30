#!/bin/sh
# Builds bacon's input method for Android 14 (BaconIme.apk): the text of the
# input methods of the computer that shows the device, and its clipboard,
# through the socket that bacon's kernel serves (/dev/bacon_ime). Java, for
# any processor. No Gradle: javac against the SDK's android.jar, d8, aapt2,
# zipalign and apksigner of the SDK's build-tools, all pinned by SHA-1 in
# source.json.
#
# Needs: a JDK (17 or later), curl, unzip, Linux or macOS.
#
#   ime-android/build.sh [PACKAGE_VERSION]
#
# Writes dist/ime-android-<package version>/ and a tar.gz of it, laid out as
# the files go into the image's vendor partition (app/BaconIme/BaconIme.apk).
# The APK is signed with a key made for the build: it is installed with the
# image, never updated from elsewhere.
set -eu
version=${1:-dev}
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
work=$root/build/ime-android

json() { python3 -c 'import json,sys
v = json.load(open(sys.argv[1]))
for k in sys.argv[2].split("."): v = v[k]
print(v)' "$here/source.json" "$1"; }

case $(uname -s) in
Linux) host=linux ;;
Darwin) host=macosx ;;
*) echo "this builds on Linux or macOS" >&2; exit 1 ;;
esac
sha1() { if command -v sha1sum >/dev/null; then sha1sum "$1"; else shasum -a 1 "$1"; fi | cut -d' ' -f1; }
fetch() { # url sha1 file
	if [ ! -f "$3" ] || [ "$(sha1 "$3")" != "$2" ]; then
		curl -fsSL --retry 3 -o "$3.part" "$1"
		[ "$(sha1 "$3.part")" = "$2" ] || { echo "$1: wrong SHA-1" >&2; exit 1; }
		mv "$3.part" "$3"
	fi
}

mkdir -p "$root/build/downloads"
rm -rf "$work"
mkdir -p "$work/res" "$work/gen" "$work/classes" "$work/dex"

echo "::group::SDK"
dl=$root/build/downloads
fetch "$(json platform.url)" "$(json platform.sha1)" "$dl/platform-34.zip"
fetch "$(json build-tools.$host.url)" "$(json build-tools.$host.sha1)" "$dl/build-tools-34-$host.zip"
unzip -q -o "$dl/platform-34.zip" -d "$work/sdk"
unzip -q -o "$dl/build-tools-34-$host.zip" -d "$work/sdk"
jar=$work/sdk/$(json platform.directory)/android.jar
bt=$work/sdk/$(json build-tools.directory)
javac -version
echo "::endgroup::"

echo "::group::Build"
"$bt/aapt2" compile --dir "$here/res" -o "$work/res.zip"
"$bt/aapt2" link -I "$jar" --manifest "$here/AndroidManifest.xml" --min-sdk-version "$(json sdk)" \
	--target-sdk-version "$(json sdk)" --version-code 1 --version-name "$version" \
	--java "$work/gen" -o "$work/unsigned.apk" "$work/res.zip"
find "$here/src" "$work/gen" -name '*.java' > "$work/sources"
javac -source 8 -target 8 -parameters -Xlint:-options -encoding UTF-8 -bootclasspath "$jar" -d "$work/classes" @"$work/sources"
find "$work/classes" -name '*.class' > "$work/classlist"
"$bt/d8" --release --min-api "$(json sdk)" --lib "$jar" --output "$work/dex" @"$work/classlist"
(cd "$work/dex" && zip -q -X "$work/unsigned.apk" classes.dex)
"$bt/zipalign" -f -p 4 "$work/unsigned.apk" "$work/aligned.apk"
keytool -genkeypair -keystore "$work/key.jks" -storepass bacon-ime -keypass bacon-ime -alias ime \
	-keyalg RSA -keysize 2048 -validity 36500 -dname "CN=bacon input method" >/dev/null 2>&1
"$bt/apksigner" sign --ks "$work/key.jks" --ks-pass pass:bacon-ime --key-pass pass:bacon-ime \
	--out "$work/BaconIme.apk" "$work/aligned.apk"
"$bt/apksigner" verify "$work/BaconIme.apk"
echo "::endgroup::"

name=ime-android-$version
pkg=$root/dist/$name
rm -rf "$pkg"
mkdir -p "$pkg/app/BaconIme" "$pkg/licenses"
cp "$work/BaconIme.apk" "$pkg/app/BaconIme/"
cp "$root/LICENSE" "$pkg/licenses/bacon-contrib-LICENSE.txt"
(cd "$root/dist" && COPYFILE_DISABLE=1 tar -czf "$name.tar.gz" "$name" && shasum -a 256 "$name.tar.gz")

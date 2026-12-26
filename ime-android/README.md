# ime-android

bacon's input method for Android 14: `BaconIme.apk`, which the image's pull puts into the vendor
partition (`app/BaconIme/`) and makes the default input method.

- Text from the input methods of the computer that shows the device (Japanese and other languages
  as they are composed, emoji, dictation), which bacon's viewer takes from them: composed text
  shows in the app as it is composed (`setComposingText`), then is committed.
- The computer's clipboard and the device's, both ways. Android lets the default input method read
  the clipboard in the background, so it is here.
- No keyboard on the screen: the computer's keys reach apps as a hardware keyboard's.

It talks to bacon's kernel over the Unix socket `/dev/bacon_ime`: messages of a u32 length
(little-endian), a type byte and a payload (UTF-8 text, or little-endian numbers). See
`BaconIme.java` for the types.

Build (a JDK 17 or later, curl, unzip; Linux or macOS):

    ime-android/build.sh [VERSION]

No Gradle: javac against the SDK's `android.jar`, then d8, aapt2, zipalign and apksigner of the
SDK's build-tools, pinned by SHA-1 in `source.json`. The APK is signed with a key made for each
build: it is installed with the image and never updated from elsewhere.

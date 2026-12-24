# codec2-android

bacon's Codec2 HAL for Android 14 (arm64): `android.hardware.media.c2@1.2-service-bacon`,
registered as `IComponentStore/default1` (the framework takes `default[0-9]*`),
with decoders whose pictures bacon decodes on the host's hardware
(VideoToolbox on macOS, through hwmediacodec):

| Component | Type |
|---|---|
| `c2.bacon.av1.decoder` | `video/av01` (AV1 Main) |

It is bacon's own HAL, not a change of the emulator's or Cuttlefish's: the
emulator has no AV1 decoder, and the host has none for VP9.

    codec2-android/build.sh [VERSION]    # dist/codec2-android-VERSION-arm64.tar.gz

The package is laid out as the files go into the vendor partition:
`bin/hw/` (the service, label `mediacodec_exec`), `etc/init/` (its rc),
`etc/vintf/manifest/` (its HAL), and `etc/media_codecs_bacon.xml`, which
`etc/media_codecs.xml` includes (the framework lists only the components of
those files). `bacon android pull` puts it into the image.

No Android tree is needed:

- `aosp/` holds the AOSP files it compiles with, and the generated HIDL
  headers (see `aosp/README.md`).
- It is built with the NDK's clang against the platform's libc++ headers
  (`std::__1`, as the device's libraries), not the NDK's.
- It links against stubs of the device's libraries: `stubs/*.syms` list
  their symbols (`stubs/update.sh`, from copies of the libraries), and
  `build.sh` makes libraries of them with the same sonames. The device's own
  libraries are used at run time; `--no-undefined` checks that each symbol is
  one of theirs.

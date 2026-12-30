# codec2-android

bacon's Codec2 HAL for Android 14 and 17 (arm64 and x86_64), registered as
`IComponentStore/default1` beside the emulator's `default`, with codecs that
bacon runs on the host's hardware (VideoToolbox on macOS,
through hwmediacodec), reached through `/dev/goldfish_address_space`:

| Component | Type |
|---|---|
| `c2.bacon.av1.decoder` | `video/av01` (AV1 Main) |
| `c2.bacon.avc.decoder` | `video/avc` |
| `c2.bacon.hevc.decoder` | `video/hevc` (Main) |
| `c2.bacon.avc.encoder` | `video/avc` (Baseline, Main, High) |
| `c2.bacon.hevc.encoder` | `video/hevc` (Main) |

| Android | HAL | Service |
|---|---|---|
| 14 | HIDL `android.hardware.media.c2@1.2` | `android.hardware.media.c2@1.2-service-bacon` |
| 17 | AIDL `android.hardware.media.c2` V2 | `android.hardware.media.c2-service-bacon` |

Android 14's framework takes the HIDL instances that the manifests declare,
Android 17's the AIDL ones (`AServiceManager_forEachDeclaredInstance`; the
framework's compatibility matrix allows `default[0-9]*` for both), `default`
first. The components (`src/C2Bacon*`, `src/Host*`) and the store
(`src/Store.h`) are the same for both; `src/hidl/service.cpp` and
`src/aidl/service.cpp` serve it through AOSP's wrappers (libcodec2_hidl@1.2,
libcodec2_aidl_V2).

The service registers only the codecs that the host has: bacon probes
its hardware and names them in `ro.boot.bacon.codecs` (`avcdec`,
`hevcdec`, `av1dec`, `avcenc`, `hevcenc`; `none`), and the framework lists
the components of the store alone. A Mac without an AV1 decoder has no
`c2.bacon.av1.decoder`, and apps take Android's own. All five are
registered when the property is not set.

It is bacon's own HAL, not a change of the emulator's or Cuttlefish's: the
emulator has no AV1 decoder and no hardware encoders, and the host has no
VP9 decoder nor AV1 encoder.

The encoders take frames from a Surface (RGBA, as screenrecord and the
camera's apps send them) or from byte buffers (YUV 4:2:0). A frame's input
buffer goes back to the client once the host has it; VideoToolbox holds
several frames before their packets come out, so the encoders declare a
pipeline delay of 16: the framework keeps no more works whose inputs are
back than the pipeline and output delays (and 4) say. `tools/encprobe.c` encodes a moving picture from byte buffers
in the guest, to check them:

    $NDK/toolchains/llvm/prebuilt/*/bin/aarch64-linux-android29-clang -O2 -o encprobe tools/encprobe.c -lmediandk
    encprobe c2.bacon.hevc.encoder video/hevc 1280 720 120 /data/local/tmp/out.h265 i420

    codec2-android/build.sh [VERSION [ARCH [ANDROID]]]    # dist/codec2-android-VERSION-ARCH.tar.gz (arm64, x86_64; 14, 17)

VERSION is `<android>-<hash>` in the releases (`codec2-android-<android>-<hash>`).

The package is laid out as the files go into the vendor partition:
`bin/hw/` (the service, label `mediacodec_exec`), `etc/init/` (its rc),
`etc/vintf/manifest/` (its HAL), and `etc/media_codecs_bacon.xml`, which
`etc/media_codecs.xml` includes (the framework lists only the components of
those files). `bacon android pull` puts it into the image.

No Android tree is needed:

- `aosp/` holds the AOSP files it compiles with, and the generated HIDL
  headers (see `aosp/README.md`); `17/aosp/` those of Android 17, and the
  generated AIDL headers (`tools/gen-aidl.sh`). `17/` has Android 17's
  `source.json`, `stubs/` and `etc/` too.
- It is built with the NDK's clang against the platform's libc++ headers
  (`std::__1`, as the device's libraries), not the NDK's.
- It links against stubs of the device's libraries: `stubs/*.syms` list
  their symbols (`stubs/update.sh`, from copies of the libraries;
  `STUBS=17/stubs stubs/update.sh vendor/lib64 system/lib64` for 17), and
  `build.sh` makes libraries of them with the same sonames. The device's own
  libraries are used at run time; `--no-undefined` checks that each symbol is
  one of theirs.

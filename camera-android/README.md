# camera-android

AOSP's external camera provider for Android 14 and 17 (arm64 and x86_64),
the AIDL one (`hardware/interfaces/camera/provider/default`, `device/default`,
`common/default`), built without an Android tree as
`android.hardware.camera.provider-V1-external-service-bacon`. It takes the
V4L2 cameras that bacon gives the guest (`/dev/video0..7`, Motion JPEG) and
registers as `ICameraProvider/internal/0`, version 1: the image's policy
labels that instance (`hal_camera_service`), not AOSP's `external/0`.
bacon's changes to AOSP's code are in `<android>/src/` (see
`<android>/aosp/README.md`): the instance and the devices' names
(`device@1.1/internal/<id>`), and the lens facing and sensor orientation of
bacon's cameras; 14's also stops the buffer request thread when a session
closes, which AOSP's 17 does.

Version 1 is the one that AOSP's provider is written for, in 17 too; the
framework's compatibility matrices take it (`1-2` at the images' target
level, 8; `1-4` at 202604, Android 17's). The emulator's providers, which
bacon's image removes, are versions 4 (`internal/0`) and 3 (`internal/1`).

`etc/external_camera_config.xml` leaves out bacon's codecs (`/dev/video10`,
`/dev/video11`, memory to memory) and offers the sizes up to 1920x1080 at
30 frames a second at most; the camera ids are 100 and on, as AOSP's
(`/dev/video0` is camera 100).

    camera-android/build.sh ANDROID [VERSION [ARCH]]    # dist/camera-android-VERSION-ARCH.tar.gz

ANDROID is 14 or 17 (`source.json` has the SDK of each); VERSION is
`<android>-dev` by default, `<android>-<hash>` in the workflow, whose
releases are `camera-android-<android>-<hash>`; ARCH is arm64 (the default)
or x86_64.

The package is laid out as the files go into the vendor partition:
`bin/hw/` (the service, label `hal_camera_default_exec`), `etc/init/` (its
rc), `etc/vintf/manifest/` (its HAL) and `etc/external_camera_config.xml`.

No Android tree is needed:

- `<android>/aosp/` holds the AOSP files it compiles with, and the C++ of
  the AIDL and HIDL interfaces that AOSP's build generates (see its
  README.md). The device has newer libraries of the camera's AIDL
  interfaces (14: V2; 17: provider and device V4, metadata V3) than the V1
  ones that the provider is written for, so their code (`aosp/gen/aidl/src`)
  is compiled into the binary; libbinder_ndk is the device's.
- It is built with the NDK's clang against the platform's libc++ (`std::__1`,
  as the device's libraries), not the NDK's: 14 with Android 14's headers
  (external/libcxx); 17 with the NDK's, of the toolchain that the device's
  libc++ is built with, configured as the platform's
  (`17/include/__config_site`).
- It links against stubs of the device's libraries: `<android>/stubs/*.syms`
  list their symbols (`tools/update-stubs.sh`, from copies of the libraries;
  17's libsync from its symbol map), and `build.sh` makes libraries of them
  with the same sonames. The device's own libraries are used at run time;
  `--no-undefined` checks that each symbol is one of theirs. 17 takes no
  symbol of graphics.common's and the mappers' libraries (AOSP 17's
  HandleImporter goes through libui), so they are not among its libraries.
- The paths of the sources in the binary are those under `<android>/`,
  whichever the checkout.

# camera-android

AOSP's external camera provider for Android 14 (arm64 and x86_64), the AIDL one
(`hardware/interfaces/camera/provider/default`, `device/default`,
`common/default`), built without an Android tree as
`android.hardware.camera.provider-V1-external-service-bacon`. It takes the
V4L2 cameras that bacon gives the guest (`/dev/video0..7`, Motion JPEG) and
registers as `ICameraProvider/internal/0`, version 1: the image's policy
labels that instance (`hal_camera_service`), not AOSP's `external/0`. That is
the one change to AOSP's code (`src/external-service.cpp`).

`etc/external_camera_config.xml` leaves out bacon's codecs (`/dev/video10`,
`/dev/video11`, memory to memory) and offers the sizes up to 1920x1080 at
30 frames a second at most; the camera ids are 100 and on, as AOSP's
(`/dev/video0` is camera 100).

    camera-android/build.sh [VERSION [ARCH]]    # dist/camera-android-VERSION-ARCH.tar.gz (arm64, x86_64)

The package is laid out as the files go into the vendor partition:
`bin/hw/` (the service, label `hal_camera_default_exec`), `etc/init/` (its
rc), `etc/vintf/manifest/` (its HAL) and `etc/external_camera_config.xml`.

No Android tree is needed:

- `aosp/` holds the AOSP files it compiles with, and the C++ of the AIDL and
  HIDL interfaces that AOSP's build generates (see `aosp/README.md`). The
  device has the V2 libraries of the camera's AIDL interfaces, not the V1
  ones that the provider is written for, so their code (`aosp/gen/aidl/src`)
  is compiled into the binary; libbinder_ndk is the device's.
- It is built with the NDK's clang against the platform's libc++ headers
  (`std::__1`, as the device's libraries), not the NDK's.
- It links against stubs of the device's libraries: `stubs/*.syms` list
  their symbols (`stubs/update.sh`, from copies of the libraries), and
  `build.sh` makes libraries of them with the same sonames. The device's own
  libraries are used at run time; `--no-undefined` checks that each symbol is
  one of theirs.

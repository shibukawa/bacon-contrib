# AOSP sources of camera-android for Android 17

Only the files that the camera HAL compiles with: AOSP's external camera
provider (`hardware/interfaces/camera/provider/default`, `device/default`,
`common/default`, and libaidlcommonsupport's `common/support/NativeHandle.cpp`)
and the headers they include (found by the compiler, `-MD`). Each directory
is the path of its project in AOSP. They are Apache-2.0 (each file says so;
the NOTICE files are those of their projects), but for the headers of
libexif (LGPL-2.1), libjpeg-turbo (IJG, BSD), libyuv (BSD) and tinyxml2
(zlib), whose libraries are the device's own; their license files are
beside them. libc++'s headers are the NDK's (`../include/__config_site`).

`../../tools/fetch-aosp.sh 17 android-17.0.0_r2 DIR` fetches the parts of the
projects that `../../tools/aosp-17.txt` lists, from android.googlesource.com:

| Project | Ref | Commit |
|---|---|---|
| platform/hardware/interfaces | android-17.0.0_r2 | ad6c3f901a7d9bcd7129c59c6b2bd59348c8e356 |
| platform/external/libexif | android-17.0.0_r2 | d2e45a3cf351986bf2ee964192764c51df2660cc |
| platform/external/libjpeg-turbo | android-17.0.0_r2 | bf355cb973e4f178385b8fca31356ac313dde4f8 |
| platform/external/libyuv | android-17.0.0_r2 | bfa87b7dff1ca5b74d5b627eab4609e9bc90855d |
| platform/external/tinyxml2 | android-17.0.0_r2 | b36bcc562b3388f9df6aa70a85f9ef8b183f90ab |
| platform/frameworks/native | android-17.0.0_r2 | 593e3052380a5890d9c5fcefcda1e7275f6a2c01 |
| platform/hardware/libhardware | android-17.0.0_r2 | 702e817de0374fffa5ba6d5edf4a6389cbe54d59 |
| platform/system/core | android-17.0.0_r2 | f27a8b52f9bf2b6c185c244ea0d7373df6ecfd8a |
| platform/system/libbase | android-17.0.0_r2 | fb6ac5c11eca32643491c8132575f33418d7f545 |
| platform/system/libfmq | android-17.0.0_r2 | 1df8055c25292d0826b822e2e8863bc376c4e807 |
| platform/system/libhidl | android-17.0.0_r2 | afeedd81b419943e757c968c15bc59fecff1a194 |
| platform/system/logging | android-17.0.0_r2 | c9c510f8657ae7a57295409d3c24301122c4105b |
| platform/system/media | android-17.0.0_r2 | db3f396719824a3a68b3722767f1d6682b5355d5 |

`../src/` has AOSP's files with bacon's changes, as Android 14's:
`external-service.cpp` registers `internal/0` (the image's policy labels that
one, `hal_camera_service`; AOSP's is `external/0`),
`ExternalCameraProvider.cpp` names the devices `device@<version>/internal/<id>`,
and `ExternalCameraDevice.cpp` takes the lens facing and sensor orientation of
bacon's cameras. Android 14's change to `ExternalCameraDeviceSession.cpp` is
AOSP's in 17 (`closeBufferRequestThread`).

`gen/` is what AOSP's build generates:

- `gen/aidl`: the NDK backend of the frozen AIDL interfaces that the
  provider's Android.bp names (camera.provider V1, camera.device V1,
  camera.metadata V1, camera.common V1; android.hardware.common V2,
  common.fmq V1, graphics.common V7, headers only: the device has their
  libraries), by `tools/gen-aidl.sh 17` with the aidl of SDK build-tools
  37.0.0 (`build-tools_r37_linux.zip`, SHA-1
  70954e99f4c3d9d46ee70fa32624672fe7cd6ebe; "built for platform SDK
  version 37") on hardware/interfaces' `aidl_api/<package>/<version>`.
- `gen/hidl`: the headers of graphics.mapper 2.0, 3.0 and 4.0 that
  `ExternalCameraUtils.h` includes, as Android 14's (`../../14/aosp/gen/hidl`,
  by hidl-gen; the interfaces are frozen).

To take more of AOSP: fetch the projects, build with `AOSP=DIR` (`build.sh`
writes `-MD` dependency files in `build/camera-android-17-<arch>/obj`), and
copy what they list.

# AOSP sources of camera-android for Android 14

Only the files that the camera HAL compiles with: AOSP's external camera
provider (`hardware/interfaces/camera/provider/default`, `device/default`,
`common/default`, and libaidlcommonsupport's `common/support/NativeHandle.cpp`)
and the headers they include (found by the compiler, `-MD`). Each directory
is the path of its project in AOSP. They are Apache-2.0 (each file says so;
the NOTICE files are those of their projects), but for the headers of
libc++ (Apache-2.0 with LLVM exceptions), libexif (LGPL-2.1), libjpeg-turbo
(IJG, BSD), libyuv (BSD) and tinyxml2 (zlib), whose libraries are the
device's own; their license files are beside them.

| Project | Ref | Commit |
|---|---|---|
| platform/hardware/interfaces | android-14.0.0_r1 | 40e9f1537e308ed49e3b561ce333e3f2bb64f31e |
| platform/external/libcxx | android-14.0.0_r1 | c8a228094ab9f5e1ebe1dea9cbfc3d88e0cd90c6 |
| platform/external/libexif | android-14.0.0_r1 | c6eff752051d8b32c0c68e6107452949caa9d744 |
| platform/external/libjpeg-turbo | android-14.0.0_r1 | 534cdf8a569733b8de6306a58da35506221511c4 |
| platform/external/libyuv | android-14.0.0_r1 | 50a7185cc2e66322bfedfa0ecfcc42a3f5e4c063 |
| platform/external/tinyxml2 | android-14.0.0_r1 | ee96a3b2668fedaec341a91c75b41c441af6443c |
| platform/frameworks/native | android-14.0.0_r1 | bfcf75076e562945bae131a4929f29a90d0d2481 |
| platform/hardware/libhardware | android-14.0.0_r1 | 32748ddb39cf99296ff35d374b15f04b4522e85c |
| platform/system/core | android-14.0.0_r1 | b8e07c25c4190f4338a6ce0394497925128d2609 |
| platform/system/libbase | android-14.0.0_r1 | b082e1445ae49943bdff3f0799ed00f7bee61325 |
| platform/system/libfmq | android-14.0.0_r1 | d7798a6f5e6ab6ea0ae1a33b7fa2370107617926 |
| platform/system/libhidl | android-14.0.0_r1 | 69123db938e2d4b7d129e8d7bedbfdb98ec6e5b8 |
| platform/system/logging | android-14.0.0_r1 | 0d18f57987b1dbf3494ca7d2b13645eac002d3cd |
| platform/system/media | android-14.0.0_r1 | d4e04cf1c330e4fd0bb4279782b5c44bfab6cc5a |

`../src/external-service.cpp` is AOSP's `external-service.cpp` with the
service's instance in one constant, `internal/0` (the image's policy labels
that one, `hal_camera_service`; AOSP's is `external/0`).

`gen/` is what AOSP's build generates, made by tools in a Debian container
with the projects above checked out side by side (`/aosp/<project with _
for />`):

- `gen/aidl`: the NDK backend of the frozen AIDL interfaces that the
  provider's Android.bp names (camera.provider V1, camera.device V1,
  camera.metadata V1, camera.common V1; android.hardware.common V2,
  common.fmq V1, graphics.common V4, headers only: the device has their
  libraries). `../../tools/build-aidl.sh` builds Android 14's aidl
  (system/tools/aidl, 23976e002584bf67d90cd1298c6cde31d7e76068) and
  `../../tools/gen-aidl.sh 14` runs it on hardware/interfaces' `aidl_api/<package>/<version>`.
  The SDK's newer aidl writes code for newer libbinder_ndk headers.
- `gen/hidl`: the C++ headers of the HIDL interfaces of graphics.mapper 2.0,
  3.0 and 4.0, from hidl-gen (system/tools/hidl,
  aed54501bd16136bc4f20e727ba76d95080102f1, which `../../tools/build-hidl-gen.sh`
  builds) by `../../tools/gen-hidl.sh`.

To take more of AOSP: check the projects out, build against them with
`-MD`, and copy what the dependency files list.

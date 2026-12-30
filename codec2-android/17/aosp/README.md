# AOSP sources of codec2-android for Android 17

Only the files that bacon's Codec2 HAL for Android 17 compiles with: the
headers it includes (found by the compiler, `-MD`) and AOSP's
`SimpleC2Component.cpp` and `SimpleC2Interface.cpp`
(`frameworks/av/media/codec2/components/base`), which vendor code cannot
link from the software codecs' APEX. Each directory is the path of its
project in AOSP. They are Apache-2.0 (each file says so; the NOTICE files
are those of their projects), libc++ Apache-2.0 with LLVM exceptions
(`external/libcxx/LICENSE.TXT`), libyuv BSD-3-Clause
(`external/libyuv/LICENSE`).

| Project | Ref | Commit |
|---|---|---|
| platform/frameworks/av | android-17.0.0_r2 | 358ba8a2ab5cfa9316d24bce62fe5f3fd42dc50e |
| platform/external/libcxx | android-17.0.0_r2 | 88894a62bb97313ed9bf79a546f1486de4b2e723 |
| platform/external/libyuv | android-17.0.0_r2 | bfa87b7dff1ca5b74d5b627eab4609e9bc90855d |
| platform/frameworks/native | android-17.0.0_r2 | 593e3052380a5890d9c5fcefcda1e7275f6a2c01 |
| platform/hardware/libhardware | android-17.0.0_r2 | 702e817de0374fffa5ba6d5edf4a6389cbe54d59 |
| platform/system/core | android-17.0.0_r2 | f27a8b52f9bf2b6c185c244ea0d7373df6ecfd8a |
| platform/system/libbase | android-17.0.0_r2 | fb6ac5c11eca32643491c8132575f33418d7f545 |
| platform/system/libhidl | android-17.0.0_r2 | afeedd81b419943e757c968c15bc59fecff1a194 |
| platform/system/libhwbinder | android-17.0.0_r2 | efe7821c363fe05c2e0861c21978bd540434e7a0 |
| platform/system/logging | android-17.0.0_r2 | c9c510f8657ae7a57295409d3c24301122c4105b |

They were taken from gitiles' archives
(`https://android.googlesource.com/<project>/+archive/<commit>/<dir>.tar.gz`).
`hardware/libhardware/include/hardware/*.h` are links to `include_all/`
there; the files are copied. The class that the service allocates,
`aidl::android::hardware::media::c2::utils::ComponentStore`, has the size
(0x160 on x86_64) that the image's `android.hardware.media.c2-service-goldfish`
allocates for it.

`gen/aidl` are the NDK backend's headers of the AIDL interfaces, which
AOSP's build generates: `tools/gen-aidl.sh` runs the aidl of the SDK's
build-tools r37 (`build-tools_r37_linux.zip`, SHA-1
70954e99f4c3d9d46ee70fa32624672fe7cd6ebe) on the frozen versions in
platform/hardware/interfaces (android-17.0.0_r2,
ad6c3f901a7d9bcd7129c59c6b2bd59348c8e356): android.hardware.media.c2 V2
(hash 2f7448ba8211c5cd1de7bd6c17fe7c5fd034ebbe, as the image's
`android.hardware.media.c2-V2-ndk.so` has it), media.bufferpool2 V2,
common V2 and common.fmq V1, with `android.hardware.HardwareBuffer` of
platform/frameworks/base (android-17.0.0_r2,
008444ab4b0b846a884dcbe6de97d8d5cd4e7451) and `android.view.Surface` of
frameworks/native.

To take more of AOSP: check the projects out, build against them with
`-MD`, and copy what the dependency files list.

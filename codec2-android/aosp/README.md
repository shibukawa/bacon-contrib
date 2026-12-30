# AOSP sources of codec2-android

Only the files that bacon's Codec2 HAL compiles with: the headers it
includes (found by the compiler, `-MD`) and AOSP's `SimpleC2Component.cpp`
and `SimpleC2Interface.cpp` (`frameworks/av/media/codec2/components/base`),
which vendor code cannot link from the software codecs' APEX. Each directory
is the path of its project in AOSP. They are Apache-2.0 (each file says so;
the NOTICE files are those of their projects), libc++ Apache-2.0 with LLVM
exceptions (`external/libcxx/LICENSE.TXT`).

| Project | Ref | Commit |
|---|---|---|
| platform/frameworks/av | android14-gsi | e76bf3e40599286ba23069ae852389af520662e8 |
| platform/external/libcxx | android-14.0.0_r1 | c8a228094ab9f5e1ebe1dea9cbfc3d88e0cd90c6 |
| platform/frameworks/native | android-14.0.0_r1 | bfcf75076e562945bae131a4929f29a90d0d2481 |
| platform/hardware/libhardware | android-14.0.0_r1 | 32748ddb39cf99296ff35d374b15f04b4522e85c |
| platform/system/core | android-14.0.0_r1 | b8e07c25c4190f4338a6ce0394497925128d2609 |
| platform/system/libbase | android-14.0.0_r1 | b082e1445ae49943bdff3f0799ed00f7bee61325 |
| platform/system/libfmq | android-14.0.0_r1 | d7798a6f5e6ab6ea0ae1a33b7fa2370107617926 |
| platform/system/libhidl | android-14.0.0_r1 | 69123db938e2d4b7d129e8d7bedbfdb98ec6e5b8 |
| platform/system/libhwbinder | android-14.0.0_r1 | 45db897b21385e9db4f6d1a0af6573ca649bc88b |
| platform/system/logging | android-14.0.0_r1 | 0d18f57987b1dbf3494ca7d2b13645eac002d3cd |

frameworks/av is that of the GSI branch, which Cuttlefish's Android 14 build
(the vendor of bacon's image) is made of: its `libcodec2_vndk.so` and
`libcodec2_hidl@1.x.so` in /vendor/lib64 have that branch's classes
(`Component` of 1.2 has a member more than in android-14.0.0_r1).

`gen/hidl` are the C++ headers of the HIDL interfaces, which AOSP's build
generates: `tools/build-hidl-gen.sh` builds hidl-gen (system/tools/hidl,
aed54501bd16136bc4f20e727ba76d95080102f1) and `tools/gen-hidl.sh` runs it on
hardware/interfaces (40e9f1537e308ed49e3b561ce333e3f2bb64f31e) and
system/libhidl's transport. Both run in a Debian container with the
projects above checked out side by side (`/aosp/<project with _ for />`).

To take more of AOSP: check the projects out, build against them with
`-MD`, and copy what the dependency files list.

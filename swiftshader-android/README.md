# SwiftShader for Android

`lib64/hw/vulkan.pastel.so`: SwiftShader's Vulkan driver for Android on
arm64 and x86_64 (a tar.gz for each), for the Android images of bacon on a
host without a GPU (`ro.hardware.vulkan=pastel`, the name Cuttlefish
gives it). It runs Vulkan on the CPU; ANGLE draws OpenGL ES with it. With a
GPU, the images take Mesa's Venus driver (`mesa-android/`) instead.

It is the HAL that Android.bp builds as `vulkan.pastel`: the hwvulkan module
(`HMI`), `VK_ANDROID_native_buffer` for the loader's swapchain, and
`VK_ANDROID_external_memory_android_hardware_buffer`. Reactor's JIT is
LLVM 16 (`third_party/llvm-16.0`), which has both arches; Subzero has no
arm64. Its code is mapped anonymous and private, named with
`PR_SET_VMA_ANON_NAME`, as the platform's sepolicy wants it.

    swiftshader-android/build.sh [VERSION [ARCH]]    # dist/swiftshader-android-VERSION-ARCH.tar.gz (arm64, x86_64)

The package is laid out as the files go into the vendor partition:
`lib64/hw/vulkan.pastel.so`, and `licenses/` (SwiftShader, LLVM, marl,
SPIRV-Tools, SPIRV-Headers, astc-encoder; all Apache 2.0 or MIT), which is
not for the image. The driver is one file: libc++ is linked in, and it
takes only LL-NDK libraries (libc, libm, libdl, liblog, libnativewindow,
libsync).

No Android tree is needed:

- It is SwiftShader's CMake build at the commit of `source.json`, with the
  NDK of `source.json`. `patches/` makes the CMake build make the HAL for
  Android, as Android.bp does: the version script of `HMI`, the
  AHardwareBuffer sources, no swapchain of its own, static libc++.
- `aosp/` holds the AOSP headers of the HAL that SwiftShader's
  `include/Android` has not (see `aosp/README.md`).
- It links against stubs of libnativewindow and libsync: the NDK's, with
  `AHardwareBuffer_createFromHandle` and `sync_wait`, which are LL-NDK but
  not NDK. The device's own libraries are used at run time.

The workflow builds once for each content of this directory: the release is
`swiftshader-android-<version>-<hash>`, after a hash of the files here, and
a push of a content that has a release builds nothing.

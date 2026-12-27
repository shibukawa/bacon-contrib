# AOSP headers

The headers of the Vulkan HAL that SwiftShader's `include/Android` has not,
or has only in part, copied as they are (Apache License 2.0, in each file):

| File | From |
|---|---|
| `hardware/hardware.h` | `platform/hardware/libhardware` `include_all/hardware/hardware.h` at `7e08958a6cbe2b02c9d80a66fba68fd8a864d73d` |
| `hardware/hwvulkan.h` | `platform/frameworks/native` `vulkan/include/hardware/hwvulkan.h` at `4f463a6b1de9198963dc6aff74154a504ba3f8f6` |
| `vulkan/vk_android_native_buffer.h` | `platform/frameworks/native` `vulkan/include/vulkan/vk_android_native_buffer.h` at `4f463a6b1de9198963dc6aff74154a504ba3f8f6` |
| `vndk/hardware_buffer.h` | `platform/frameworks/native` `libs/nativewindow/include/vndk/hardware_buffer.h` at `4f463a6b1de9198963dc6aff74154a504ba3f8f6` |

All from https://android.googlesource.com, branch `main`. `build.sh` puts
them over SwiftShader's `include/Android`.

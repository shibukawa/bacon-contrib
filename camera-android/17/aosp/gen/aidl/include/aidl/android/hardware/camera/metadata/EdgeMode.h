/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: aidl --lang=ndk --structured --stability=vintf --min_sdk_version=37 --version=1 --hash=070719d32c4dd88360ee5ccc25f70280374a0a89 -Icommon/aidl/aidl_api/android.hardware.common/2 -Icommon/fmq/aidl/aidl_api/android.hardware.common.fmq/1 -Igraphics/common/aidl/aidl_api/android.hardware.graphics.common/7 -Icamera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1 -Icamera/common/aidl/aidl_api/android.hardware.camera.common/1 -Icamera/device/aidl/aidl_api/android.hardware.camera.device/1 -Icamera/provider/aidl/aidl_api/android.hardware.camera.provider/1 -h aosp/gen/aidl/include -o aosp/gen/aidl/src camera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1/android/hardware/camera/metadata/EdgeMode.aidl
 *
 * DO NOT CHECK THIS FILE INTO A CODE TREE (e.g. git, etc..).
 * ALWAYS GENERATE THIS FILE FROM UPDATED AIDL COMPILER
 * AS A BUILD INTERMEDIATE ONLY. THIS IS NOT SOURCE CODE.
 */
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <android/binder_enums.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl {
namespace android {
namespace hardware {
namespace camera {
namespace metadata {
enum class EdgeMode : int32_t {
  ANDROID_EDGE_MODE_OFF = 0,
  ANDROID_EDGE_MODE_FAST = 1,
  ANDROID_EDGE_MODE_HIGH_QUALITY = 2,
  ANDROID_EDGE_MODE_ZERO_SHUTTER_LAG = 3,
};

}  // namespace metadata
}  // namespace camera
}  // namespace hardware
}  // namespace android
}  // namespace aidl
namespace aidl {
namespace android {
namespace hardware {
namespace camera {
namespace metadata {
[[nodiscard]] static inline std::string toString(EdgeMode val) {
  switch(val) {
  case EdgeMode::ANDROID_EDGE_MODE_OFF:
    return "ANDROID_EDGE_MODE_OFF";
  case EdgeMode::ANDROID_EDGE_MODE_FAST:
    return "ANDROID_EDGE_MODE_FAST";
  case EdgeMode::ANDROID_EDGE_MODE_HIGH_QUALITY:
    return "ANDROID_EDGE_MODE_HIGH_QUALITY";
  case EdgeMode::ANDROID_EDGE_MODE_ZERO_SHUTTER_LAG:
    return "ANDROID_EDGE_MODE_ZERO_SHUTTER_LAG";
  default:
    return std::to_string(static_cast<int32_t>(val));
  }
}
}  // namespace metadata
}  // namespace camera
}  // namespace hardware
}  // namespace android
}  // namespace aidl
namespace ndk {
namespace internal {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc++17-extensions"
template <>
constexpr inline std::array<aidl::android::hardware::camera::metadata::EdgeMode, 4> enum_values<aidl::android::hardware::camera::metadata::EdgeMode> = {
  aidl::android::hardware::camera::metadata::EdgeMode::ANDROID_EDGE_MODE_OFF,
  aidl::android::hardware::camera::metadata::EdgeMode::ANDROID_EDGE_MODE_FAST,
  aidl::android::hardware::camera::metadata::EdgeMode::ANDROID_EDGE_MODE_HIGH_QUALITY,
  aidl::android::hardware::camera::metadata::EdgeMode::ANDROID_EDGE_MODE_ZERO_SHUTTER_LAG,
};
#pragma clang diagnostic pop
}  // namespace internal
}  // namespace ndk

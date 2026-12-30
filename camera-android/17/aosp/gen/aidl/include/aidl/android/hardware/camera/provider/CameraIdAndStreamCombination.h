/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: aidl --lang=ndk --structured --stability=vintf --min_sdk_version=37 --version=1 --hash=5904a53ea55472ca9b45b731cb148c65d1090ba5 -Icommon/aidl/aidl_api/android.hardware.common/2 -Icommon/fmq/aidl/aidl_api/android.hardware.common.fmq/1 -Igraphics/common/aidl/aidl_api/android.hardware.graphics.common/7 -Icamera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1 -Icamera/common/aidl/aidl_api/android.hardware.camera.common/1 -Icamera/device/aidl/aidl_api/android.hardware.camera.device/1 -Icamera/provider/aidl/aidl_api/android.hardware.camera.provider/1 -h aosp/gen/aidl/include -o aosp/gen/aidl/src camera/provider/aidl/aidl_api/android.hardware.camera.provider/1/android/hardware/camera/provider/CameraIdAndStreamCombination.aidl
 *
 * DO NOT CHECK THIS FILE INTO A CODE TREE (e.g. git, etc..).
 * ALWAYS GENERATE THIS FILE FROM UPDATED AIDL COMPILER
 * AS A BUILD INTERMEDIATE ONLY. THIS IS NOT SOURCE CODE.
 */
#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <android/binder_interface_utils.h>
#include <android/binder_parcelable_utils.h>
#include <android/binder_to_string.h>
#include <aidl/android/hardware/camera/device/StreamConfiguration.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::camera::device {
class StreamConfiguration;
}  // namespace aidl::android::hardware::camera::device
namespace aidl {
namespace android {
namespace hardware {
namespace camera {
namespace provider {
class CameraIdAndStreamCombination {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  std::string cameraId;
  ::aidl::android::hardware::camera::device::StreamConfiguration streamConfiguration;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const CameraIdAndStreamCombination& _rhs) const {
    return std::tie(cameraId, streamConfiguration) == std::tie(_rhs.cameraId, _rhs.streamConfiguration);
  }
  inline bool operator<(const CameraIdAndStreamCombination& _rhs) const {
    return std::tie(cameraId, streamConfiguration) < std::tie(_rhs.cameraId, _rhs.streamConfiguration);
  }
  inline bool operator!=(const CameraIdAndStreamCombination& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const CameraIdAndStreamCombination& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const CameraIdAndStreamCombination& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const CameraIdAndStreamCombination& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "CameraIdAndStreamCombination{";
    _aidl_os << "cameraId: " << ::android::internal::ToString(cameraId);
    _aidl_os << ", streamConfiguration: " << ::android::internal::ToString(streamConfiguration);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace provider
}  // namespace camera
}  // namespace hardware
}  // namespace android
}  // namespace aidl

/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: aidl --lang=ndk --structured --stability=vintf --min_sdk_version=37 --version=1 --hash=ef5889d8da1473ff5dfc481b9ce32a3f173ea048 -Icommon/aidl/aidl_api/android.hardware.common/2 -Icommon/fmq/aidl/aidl_api/android.hardware.common.fmq/1 -Igraphics/common/aidl/aidl_api/android.hardware.graphics.common/7 -Icamera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1 -Icamera/common/aidl/aidl_api/android.hardware.camera.common/1 -Icamera/device/aidl/aidl_api/android.hardware.camera.device/1 -Icamera/provider/aidl/aidl_api/android.hardware.camera.provider/1 -h aosp/gen/aidl/include -o aosp/gen/aidl/src camera/device/aidl/aidl_api/android.hardware.camera.device/1/android/hardware/camera/device/ErrorMsg.aidl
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
#include <aidl/android/hardware/camera/device/ErrorCode.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl {
namespace android {
namespace hardware {
namespace camera {
namespace device {
class ErrorMsg {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t frameNumber = 0;
  int32_t errorStreamId = 0;
  ::aidl::android::hardware::camera::device::ErrorCode errorCode = ::aidl::android::hardware::camera::device::ErrorCode(0);

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const ErrorMsg& _rhs) const {
    return std::tie(frameNumber, errorStreamId, errorCode) == std::tie(_rhs.frameNumber, _rhs.errorStreamId, _rhs.errorCode);
  }
  inline bool operator<(const ErrorMsg& _rhs) const {
    return std::tie(frameNumber, errorStreamId, errorCode) < std::tie(_rhs.frameNumber, _rhs.errorStreamId, _rhs.errorCode);
  }
  inline bool operator!=(const ErrorMsg& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const ErrorMsg& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const ErrorMsg& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const ErrorMsg& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "ErrorMsg{";
    _aidl_os << "frameNumber: " << ::android::internal::ToString(frameNumber);
    _aidl_os << ", errorStreamId: " << ::android::internal::ToString(errorStreamId);
    _aidl_os << ", errorCode: " << ::android::internal::ToString(errorCode);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace device
}  // namespace camera
}  // namespace hardware
}  // namespace android
}  // namespace aidl

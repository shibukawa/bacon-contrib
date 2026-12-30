/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: aidl --lang=ndk --structured --stability=vintf --min_sdk_version=37 --version=1 --hash=d1a423213d80e15de2b10e54d908ac5c29644fef -Icommon/aidl/aidl_api/android.hardware.common/2 -Icommon/fmq/aidl/aidl_api/android.hardware.common.fmq/1 -Igraphics/common/aidl/aidl_api/android.hardware.graphics.common/7 -Icamera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1 -Icamera/common/aidl/aidl_api/android.hardware.camera.common/1 -Icamera/device/aidl/aidl_api/android.hardware.camera.device/1 -Icamera/provider/aidl/aidl_api/android.hardware.camera.provider/1 -h aosp/gen/aidl/include -o aosp/gen/aidl/src camera/common/aidl/aidl_api/android.hardware.camera.common/1/android/hardware/camera/common/VendorTag.aidl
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
#include <aidl/android/hardware/camera/common/CameraMetadataType.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl {
namespace android {
namespace hardware {
namespace camera {
namespace common {
class VendorTag {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t tagId = 0;
  std::string tagName;
  ::aidl::android::hardware::camera::common::CameraMetadataType tagType = ::aidl::android::hardware::camera::common::CameraMetadataType(0);

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const VendorTag& _rhs) const {
    return std::tie(tagId, tagName, tagType) == std::tie(_rhs.tagId, _rhs.tagName, _rhs.tagType);
  }
  inline bool operator<(const VendorTag& _rhs) const {
    return std::tie(tagId, tagName, tagType) < std::tie(_rhs.tagId, _rhs.tagName, _rhs.tagType);
  }
  inline bool operator!=(const VendorTag& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const VendorTag& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const VendorTag& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const VendorTag& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "VendorTag{";
    _aidl_os << "tagId: " << ::android::internal::ToString(tagId);
    _aidl_os << ", tagName: " << ::android::internal::ToString(tagName);
    _aidl_os << ", tagType: " << ::android::internal::ToString(tagType);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace common
}  // namespace camera
}  // namespace hardware
}  // namespace android
}  // namespace aidl

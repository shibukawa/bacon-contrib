/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: aidl --lang=ndk --structured --stability=vintf --min_sdk_version=37 --version=7 --hash=83e58c8276ecf8c32a567b3830cd4d1c0b43bfdb -Icommon/aidl/aidl_api/android.hardware.common/2 -Icommon/fmq/aidl/aidl_api/android.hardware.common.fmq/1 -Igraphics/common/aidl/aidl_api/android.hardware.graphics.common/7 -Icamera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1 -Icamera/common/aidl/aidl_api/android.hardware.camera.common/1 -Icamera/device/aidl/aidl_api/android.hardware.camera.device/1 -Icamera/provider/aidl/aidl_api/android.hardware.camera.provider/1 -h aosp/gen/aidl/include -o aosp/gen/aidl/src graphics/common/aidl/aidl_api/android.hardware.graphics.common/7/android/hardware/graphics/common/ExtendableType.aidl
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
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl {
namespace android {
namespace hardware {
namespace graphics {
namespace common {
class ExtendableType {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  std::string name;
  int64_t value = 0L;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const ExtendableType& _rhs) const {
    return std::tie(name, value) == std::tie(_rhs.name, _rhs.value);
  }
  inline bool operator<(const ExtendableType& _rhs) const {
    return std::tie(name, value) < std::tie(_rhs.name, _rhs.value);
  }
  inline bool operator!=(const ExtendableType& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const ExtendableType& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const ExtendableType& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const ExtendableType& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "ExtendableType{";
    _aidl_os << "name: " << ::android::internal::ToString(name);
    _aidl_os << ", value: " << ::android::internal::ToString(value);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace common
}  // namespace graphics
}  // namespace hardware
}  // namespace android
}  // namespace aidl

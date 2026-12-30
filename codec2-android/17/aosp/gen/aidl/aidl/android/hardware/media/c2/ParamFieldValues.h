/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: cmd not shown due to `--omit_invocation`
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
#include <aidl/android/hardware/media/c2/FieldSupportedValues.h>
#include <aidl/android/hardware/media/c2/ParamField.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::media::c2 {
class ParamField;
}  // namespace aidl::android::hardware::media::c2
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class ParamFieldValues {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  ::aidl::android::hardware::media::c2::ParamField paramOrField;
  std::vector<::aidl::android::hardware::media::c2::FieldSupportedValues> values;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const ParamFieldValues& _rhs) const {
    return std::tie(paramOrField, values) == std::tie(_rhs.paramOrField, _rhs.values);
  }
  inline bool operator<(const ParamFieldValues& _rhs) const {
    return std::tie(paramOrField, values) < std::tie(_rhs.paramOrField, _rhs.values);
  }
  inline bool operator!=(const ParamFieldValues& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const ParamFieldValues& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const ParamFieldValues& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const ParamFieldValues& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "ParamFieldValues{";
    _aidl_os << "paramOrField: " << ::android::internal::ToString(paramOrField);
    _aidl_os << ", values: " << ::android::internal::ToString(values);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl

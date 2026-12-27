/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: cmd not shown due to `--omit_invocation`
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
#include <android/binder_interface_utils.h>
#include <android/binder_parcelable_utils.h>
#include <android/binder_to_string.h>
#include <aidl/android/hardware/media/c2/FieldSupportedValuesQuery.h>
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
class FieldSupportedValuesQuery {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  enum class Type : int32_t {
    POSSIBLE = 0,
    CURRENT = 1,
  };

  ::aidl::android::hardware::media::c2::ParamField field;
  ::aidl::android::hardware::media::c2::FieldSupportedValuesQuery::Type type = ::aidl::android::hardware::media::c2::FieldSupportedValuesQuery::Type(0);

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const FieldSupportedValuesQuery& _rhs) const {
    return std::tie(field, type) == std::tie(_rhs.field, _rhs.type);
  }
  inline bool operator<(const FieldSupportedValuesQuery& _rhs) const {
    return std::tie(field, type) < std::tie(_rhs.field, _rhs.type);
  }
  inline bool operator!=(const FieldSupportedValuesQuery& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const FieldSupportedValuesQuery& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const FieldSupportedValuesQuery& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const FieldSupportedValuesQuery& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "FieldSupportedValuesQuery{";
    _aidl_os << "field: " << ::android::internal::ToString(field);
    _aidl_os << ", type: " << ::android::internal::ToString(type);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
[[nodiscard]] static inline std::string toString(FieldSupportedValuesQuery::Type val) {
  switch(val) {
  case FieldSupportedValuesQuery::Type::POSSIBLE:
    return "POSSIBLE";
  case FieldSupportedValuesQuery::Type::CURRENT:
    return "CURRENT";
  default:
    return std::to_string(static_cast<int32_t>(val));
  }
}
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl
namespace ndk {
namespace internal {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc++17-extensions"
template <>
constexpr inline std::array<aidl::android::hardware::media::c2::FieldSupportedValuesQuery::Type, 2> enum_values<aidl::android::hardware::media::c2::FieldSupportedValuesQuery::Type> = {
  aidl::android::hardware::media::c2::FieldSupportedValuesQuery::Type::POSSIBLE,
  aidl::android::hardware::media::c2::FieldSupportedValuesQuery::Type::CURRENT,
};
#pragma clang diagnostic pop
}  // namespace internal
}  // namespace ndk

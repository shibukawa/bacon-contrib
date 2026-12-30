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
#include <aidl/android/hardware/media/c2/ParamFieldValues.h>
#include <aidl/android/hardware/media/c2/SettingResult.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::media::c2 {
class ParamFieldValues;
}  // namespace aidl::android::hardware::media::c2
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class SettingResult {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  enum class Failure : int32_t {
    BAD_TYPE = 0,
    BAD_PORT = 1,
    BAD_INDEX = 2,
    READ_ONLY = 3,
    MISMATCH = 4,
    BAD_VALUE = 5,
    CONFLICT = 6,
    UNSUPPORTED = 7,
    INFO_BAD_VALUE = 8,
    INFO_CONFLICT = 9,
  };

  ::aidl::android::hardware::media::c2::SettingResult::Failure failure = ::aidl::android::hardware::media::c2::SettingResult::Failure(0);
  ::aidl::android::hardware::media::c2::ParamFieldValues field;
  std::vector<::aidl::android::hardware::media::c2::ParamFieldValues> conflicts;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const SettingResult& _rhs) const {
    return std::tie(failure, field, conflicts) == std::tie(_rhs.failure, _rhs.field, _rhs.conflicts);
  }
  inline bool operator<(const SettingResult& _rhs) const {
    return std::tie(failure, field, conflicts) < std::tie(_rhs.failure, _rhs.field, _rhs.conflicts);
  }
  inline bool operator!=(const SettingResult& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const SettingResult& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const SettingResult& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const SettingResult& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "SettingResult{";
    _aidl_os << "failure: " << ::android::internal::ToString(failure);
    _aidl_os << ", field: " << ::android::internal::ToString(field);
    _aidl_os << ", conflicts: " << ::android::internal::ToString(conflicts);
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
[[nodiscard]] static inline std::string toString(SettingResult::Failure val) {
  switch(val) {
  case SettingResult::Failure::BAD_TYPE:
    return "BAD_TYPE";
  case SettingResult::Failure::BAD_PORT:
    return "BAD_PORT";
  case SettingResult::Failure::BAD_INDEX:
    return "BAD_INDEX";
  case SettingResult::Failure::READ_ONLY:
    return "READ_ONLY";
  case SettingResult::Failure::MISMATCH:
    return "MISMATCH";
  case SettingResult::Failure::BAD_VALUE:
    return "BAD_VALUE";
  case SettingResult::Failure::CONFLICT:
    return "CONFLICT";
  case SettingResult::Failure::UNSUPPORTED:
    return "UNSUPPORTED";
  case SettingResult::Failure::INFO_BAD_VALUE:
    return "INFO_BAD_VALUE";
  case SettingResult::Failure::INFO_CONFLICT:
    return "INFO_CONFLICT";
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
constexpr inline std::array<aidl::android::hardware::media::c2::SettingResult::Failure, 10> enum_values<aidl::android::hardware::media::c2::SettingResult::Failure> = {
  aidl::android::hardware::media::c2::SettingResult::Failure::BAD_TYPE,
  aidl::android::hardware::media::c2::SettingResult::Failure::BAD_PORT,
  aidl::android::hardware::media::c2::SettingResult::Failure::BAD_INDEX,
  aidl::android::hardware::media::c2::SettingResult::Failure::READ_ONLY,
  aidl::android::hardware::media::c2::SettingResult::Failure::MISMATCH,
  aidl::android::hardware::media::c2::SettingResult::Failure::BAD_VALUE,
  aidl::android::hardware::media::c2::SettingResult::Failure::CONFLICT,
  aidl::android::hardware::media::c2::SettingResult::Failure::UNSUPPORTED,
  aidl::android::hardware::media::c2::SettingResult::Failure::INFO_BAD_VALUE,
  aidl::android::hardware::media::c2::SettingResult::Failure::INFO_CONFLICT,
};
#pragma clang diagnostic pop
}  // namespace internal
}  // namespace ndk

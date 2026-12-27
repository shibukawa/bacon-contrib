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
#include <cassert>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>
#include <android/binder_enums.h>
#include <android/binder_interface_utils.h>
#include <android/binder_parcelable_utils.h>
#include <android/binder_to_string.h>
#include <aidl/android/hardware/media/c2/ValueRange.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

#ifndef __BIONIC__
#define __assert2(a,b,c,d) ((void)0)
#endif

namespace aidl::android::hardware::media::c2 {
class ValueRange;
}  // namespace aidl::android::hardware::media::c2
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class FieldSupportedValues {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  enum class Tag : int32_t {
    empty = 0,
    range = 1,
    values = 2,
    flags = 3,
  };

  // Expose tag symbols for legacy code
  static const inline Tag empty = Tag::empty;
  static const inline Tag range = Tag::range;
  static const inline Tag values = Tag::values;
  static const inline Tag flags = Tag::flags;

  template<typename _Tp>
  static constexpr bool _not_self = !std::is_same_v<std::remove_cv_t<std::remove_reference_t<_Tp>>, FieldSupportedValues>;

  FieldSupportedValues() : _value(std::in_place_index<static_cast<size_t>(empty)>, bool(false)) { }

  template <typename _Tp, typename = std::enable_if_t<
      _not_self<_Tp> &&
      std::is_constructible_v<std::variant<bool, ::aidl::android::hardware::media::c2::ValueRange, std::vector<int64_t>, std::vector<int64_t>>, _Tp>
    >>
  // NOLINTNEXTLINE(google-explicit-constructor)
  constexpr FieldSupportedValues(_Tp&& _arg)
      : _value(std::forward<_Tp>(_arg)) {}

  template <size_t _Np, typename... _Tp>
  constexpr explicit FieldSupportedValues(std::in_place_index_t<_Np>, _Tp&&... _args)
      : _value(std::in_place_index<_Np>, std::forward<_Tp>(_args)...) {}

  template <Tag _tag, typename... _Tp>
  static FieldSupportedValues make(_Tp&&... _args) {
    return FieldSupportedValues(std::in_place_index<static_cast<size_t>(_tag)>, std::forward<_Tp>(_args)...);
  }

  template <Tag _tag, typename _Tp, typename... _Up>
  static FieldSupportedValues make(std::initializer_list<_Tp> _il, _Up&&... _args) {
    return FieldSupportedValues(std::in_place_index<static_cast<size_t>(_tag)>, std::move(_il), std::forward<_Up>(_args)...);
  }

  Tag getTag() const {
    return static_cast<Tag>(_value.index());
  }

  template <Tag _tag>
  const auto& get() const {
    if (getTag() != _tag) { __assert2(__FILE__, __LINE__, __PRETTY_FUNCTION__, "bad access: a wrong tag"); }
    return std::get<static_cast<size_t>(_tag)>(_value);
  }

  template <Tag _tag>
  auto& get() {
    if (getTag() != _tag) { __assert2(__FILE__, __LINE__, __PRETTY_FUNCTION__, "bad access: a wrong tag"); }
    return std::get<static_cast<size_t>(_tag)>(_value);
  }

  template <Tag _tag, typename... _Tp>
  void set(_Tp&&... _args) {
    _value.emplace<static_cast<size_t>(_tag)>(std::forward<_Tp>(_args)...);
  }

  binder_status_t readFromParcel(const AParcel* _parcel);
  binder_status_t writeToParcel(AParcel* _parcel) const;

  inline bool operator==(const FieldSupportedValues& _rhs) const {
    return _value == _rhs._value;
  }
  inline bool operator<(const FieldSupportedValues& _rhs) const {
    return _value < _rhs._value;
  }
  inline bool operator!=(const FieldSupportedValues& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const FieldSupportedValues& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const FieldSupportedValues& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const FieldSupportedValues& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream os;
    os << "FieldSupportedValues{";
    switch (getTag()) {
    case empty: os << "empty: " << ::android::internal::ToString(get<empty>()); break;
    case range: os << "range: " << ::android::internal::ToString(get<range>()); break;
    case values: os << "values: " << ::android::internal::ToString(get<values>()); break;
    case flags: os << "flags: " << ::android::internal::ToString(get<flags>()); break;
    }
    os << "}";
    return os.str();
  }
private:
  std::variant<bool, ::aidl::android::hardware::media::c2::ValueRange, std::vector<int64_t>, std::vector<int64_t>> _value;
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
[[nodiscard]] static inline std::string toString(FieldSupportedValues::Tag val) {
  switch(val) {
  case FieldSupportedValues::Tag::empty:
    return "empty";
  case FieldSupportedValues::Tag::range:
    return "range";
  case FieldSupportedValues::Tag::values:
    return "values";
  case FieldSupportedValues::Tag::flags:
    return "flags";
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
constexpr inline std::array<aidl::android::hardware::media::c2::FieldSupportedValues::Tag, 4> enum_values<aidl::android::hardware::media::c2::FieldSupportedValues::Tag> = {
  aidl::android::hardware::media::c2::FieldSupportedValues::Tag::empty,
  aidl::android::hardware::media::c2::FieldSupportedValues::Tag::range,
  aidl::android::hardware::media::c2::FieldSupportedValues::Tag::values,
  aidl::android::hardware::media::c2::FieldSupportedValues::Tag::flags,
};
#pragma clang diagnostic pop
}  // namespace internal
}  // namespace ndk

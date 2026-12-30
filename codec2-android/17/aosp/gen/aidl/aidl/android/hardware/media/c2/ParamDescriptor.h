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
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class ParamDescriptor {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t index = 0;
  int32_t attrib = 0;
  std::string name;
  std::vector<int32_t> dependencies;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const ParamDescriptor& _rhs) const {
    return std::tie(index, attrib, name, dependencies) == std::tie(_rhs.index, _rhs.attrib, _rhs.name, _rhs.dependencies);
  }
  inline bool operator<(const ParamDescriptor& _rhs) const {
    return std::tie(index, attrib, name, dependencies) < std::tie(_rhs.index, _rhs.attrib, _rhs.name, _rhs.dependencies);
  }
  inline bool operator!=(const ParamDescriptor& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const ParamDescriptor& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const ParamDescriptor& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const ParamDescriptor& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  enum : int32_t { ATTRIBUTE_REQUIRED = 1 };
  enum : int32_t { ATTRIBUTE_PERSISTENT = 2 };
  enum : int32_t { ATTRIBUTE_STRICT = 4 };
  enum : int32_t { ATTRIBUTE_READ_ONLY = 8 };
  enum : int32_t { ATTRIBUTE_HIDDEN = 16 };
  enum : int32_t { ATTRIBUTE_INTERNAL = 32 };
  enum : int32_t { ATTRIBUTE_CONST = 64 };
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "ParamDescriptor{";
    _aidl_os << "index: " << ::android::internal::ToString(index);
    _aidl_os << ", attrib: " << ::android::internal::ToString(attrib);
    _aidl_os << ", name: " << ::android::internal::ToString(name);
    _aidl_os << ", dependencies: " << ::android::internal::ToString(dependencies);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl

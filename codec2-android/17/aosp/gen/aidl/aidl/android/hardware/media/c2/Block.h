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
#include <aidl/android/hardware/common/NativeHandle.h>
#include <aidl/android/hardware/media/c2/Params.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::common {
class NativeHandle;
}  // namespace aidl::android::hardware::common
namespace aidl::android::hardware::media::c2 {
class Params;
}  // namespace aidl::android::hardware::media::c2
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class Block {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t index = 0;
  ::aidl::android::hardware::media::c2::Params meta;
  ::aidl::android::hardware::common::NativeHandle fence;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const Block& _rhs) const {
    return std::tie(index, meta, fence) == std::tie(_rhs.index, _rhs.meta, _rhs.fence);
  }
  inline bool operator<(const Block& _rhs) const {
    return std::tie(index, meta, fence) < std::tie(_rhs.index, _rhs.meta, _rhs.fence);
  }
  inline bool operator!=(const Block& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const Block& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const Block& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const Block& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "Block{";
    _aidl_os << "index: " << ::android::internal::ToString(index);
    _aidl_os << ", meta: " << ::android::internal::ToString(meta);
    _aidl_os << ", fence: " << ::android::internal::ToString(fence);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl

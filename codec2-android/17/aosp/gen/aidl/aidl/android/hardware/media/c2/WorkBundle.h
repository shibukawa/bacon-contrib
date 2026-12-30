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
#include <aidl/android/hardware/media/c2/BaseBlock.h>
#include <aidl/android/hardware/media/c2/Work.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::media::c2 {
class Work;
}  // namespace aidl::android::hardware::media::c2
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class WorkBundle {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  std::vector<::aidl::android::hardware::media::c2::Work> works;
  std::vector<::aidl::android::hardware::media::c2::BaseBlock> baseBlocks;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const WorkBundle& _rhs) const {
    return std::tie(works, baseBlocks) == std::tie(_rhs.works, _rhs.baseBlocks);
  }
  inline bool operator<(const WorkBundle& _rhs) const {
    return std::tie(works, baseBlocks) < std::tie(_rhs.works, _rhs.baseBlocks);
  }
  inline bool operator!=(const WorkBundle& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const WorkBundle& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const WorkBundle& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const WorkBundle& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "WorkBundle{";
    _aidl_os << "works: " << ::android::internal::ToString(works);
    _aidl_os << ", baseBlocks: " << ::android::internal::ToString(baseBlocks);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl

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
#include <aidl/android/hardware/media/c2/FrameData.h>
#include <aidl/android/hardware/media/c2/SettingResult.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::media::c2 {
class FrameData;
class SettingResult;
}  // namespace aidl::android::hardware::media::c2
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class Worklet {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t componentId = 0;
  std::vector<uint8_t> tunings;
  std::vector<::aidl::android::hardware::media::c2::SettingResult> failures;
  ::aidl::android::hardware::media::c2::FrameData output;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const Worklet& _rhs) const {
    return std::tie(componentId, tunings, failures, output) == std::tie(_rhs.componentId, _rhs.tunings, _rhs.failures, _rhs.output);
  }
  inline bool operator<(const Worklet& _rhs) const {
    return std::tie(componentId, tunings, failures, output) < std::tie(_rhs.componentId, _rhs.tunings, _rhs.failures, _rhs.output);
  }
  inline bool operator!=(const Worklet& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const Worklet& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const Worklet& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const Worklet& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "Worklet{";
    _aidl_os << "componentId: " << ::android::internal::ToString(componentId);
    _aidl_os << ", tunings: " << ::android::internal::ToString(tunings);
    _aidl_os << ", failures: " << ::android::internal::ToString(failures);
    _aidl_os << ", output: " << ::android::internal::ToString(output);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl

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
#include <aidl/android/hardware/media/c2/Buffer.h>
#include <aidl/android/hardware/media/c2/InfoBuffer.h>
#include <aidl/android/hardware/media/c2/Params.h>
#include <aidl/android/hardware/media/c2/WorkOrdinal.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::media::c2 {
class Buffer;
class InfoBuffer;
class Params;
class WorkOrdinal;
}  // namespace aidl::android::hardware::media::c2
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class FrameData {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t flags = 0;
  ::aidl::android::hardware::media::c2::WorkOrdinal ordinal;
  std::vector<::aidl::android::hardware::media::c2::Buffer> buffers;
  ::aidl::android::hardware::media::c2::Params configUpdate;
  std::vector<::aidl::android::hardware::media::c2::InfoBuffer> infoBuffers;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const FrameData& _rhs) const {
    return std::tie(flags, ordinal, buffers, configUpdate, infoBuffers) == std::tie(_rhs.flags, _rhs.ordinal, _rhs.buffers, _rhs.configUpdate, _rhs.infoBuffers);
  }
  inline bool operator<(const FrameData& _rhs) const {
    return std::tie(flags, ordinal, buffers, configUpdate, infoBuffers) < std::tie(_rhs.flags, _rhs.ordinal, _rhs.buffers, _rhs.configUpdate, _rhs.infoBuffers);
  }
  inline bool operator!=(const FrameData& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const FrameData& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const FrameData& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const FrameData& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  enum : int32_t { DROP_FRAME = 1 };
  enum : int32_t { END_OF_STREAM = 2 };
  enum : int32_t { DISCARD_FRAME = 4 };
  enum : int32_t { FLAG_INCOMPLETE = 8 };
  enum : int32_t { CODEC_CONFIG = -2147483648 };
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "FrameData{";
    _aidl_os << "flags: " << ::android::internal::ToString(flags);
    _aidl_os << ", ordinal: " << ::android::internal::ToString(ordinal);
    _aidl_os << ", buffers: " << ::android::internal::ToString(buffers);
    _aidl_os << ", configUpdate: " << ::android::internal::ToString(configUpdate);
    _aidl_os << ", infoBuffers: " << ::android::internal::ToString(infoBuffers);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl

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
#include <aidl/android/hardware/media/c2/IComponentListener.h>
#include <aidl/android/hardware/media/c2/SettingResult.h>
#include <aidl/android/hardware/media/c2/Status.h>
#include <aidl/android/hardware/media/c2/WorkBundle.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::media::c2 {
class SettingResult;
class Status;
class WorkBundle;
}  // namespace aidl::android::hardware::media::c2
namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class IComponentListenerDelegator;

class IComponentListener : public ::ndk::ICInterface {
public:
  typedef IComponentListenerDelegator DefaultDelegator;
  static const char* descriptor;
  IComponentListener();
  virtual ~IComponentListener();

  class InputBuffer {
  public:
    typedef std::false_type fixed_size;
    static const char* descriptor;

    int64_t frameIndex = 0L;
    int32_t arrayIndex = 0;

    binder_status_t readFromParcel(const AParcel* parcel);
    binder_status_t writeToParcel(AParcel* parcel) const;

    inline bool operator==(const InputBuffer& _rhs) const {
      return std::tie(frameIndex, arrayIndex) == std::tie(_rhs.frameIndex, _rhs.arrayIndex);
    }
    inline bool operator<(const InputBuffer& _rhs) const {
      return std::tie(frameIndex, arrayIndex) < std::tie(_rhs.frameIndex, _rhs.arrayIndex);
    }
    inline bool operator!=(const InputBuffer& _rhs) const {
      return !(*this == _rhs);
    }
    inline bool operator>(const InputBuffer& _rhs) const {
      return _rhs < *this;
    }
    inline bool operator>=(const InputBuffer& _rhs) const {
      return !(*this < _rhs);
    }
    inline bool operator<=(const InputBuffer& _rhs) const {
      return !(_rhs < *this);
    }

    static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
    inline std::string toString() const {
      std::ostringstream _aidl_os;
      _aidl_os << "InputBuffer{";
      _aidl_os << "frameIndex: " << ::android::internal::ToString(frameIndex);
      _aidl_os << ", arrayIndex: " << ::android::internal::ToString(arrayIndex);
      _aidl_os << "}";
      return _aidl_os.str();
    }
  };
  class RenderedFrame {
  public:
    typedef std::false_type fixed_size;
    static const char* descriptor;

    int64_t bufferQueueId = 0L;
    int32_t slotId = 0;
    int64_t timestampNs = 0L;

    binder_status_t readFromParcel(const AParcel* parcel);
    binder_status_t writeToParcel(AParcel* parcel) const;

    inline bool operator==(const RenderedFrame& _rhs) const {
      return std::tie(bufferQueueId, slotId, timestampNs) == std::tie(_rhs.bufferQueueId, _rhs.slotId, _rhs.timestampNs);
    }
    inline bool operator<(const RenderedFrame& _rhs) const {
      return std::tie(bufferQueueId, slotId, timestampNs) < std::tie(_rhs.bufferQueueId, _rhs.slotId, _rhs.timestampNs);
    }
    inline bool operator!=(const RenderedFrame& _rhs) const {
      return !(*this == _rhs);
    }
    inline bool operator>(const RenderedFrame& _rhs) const {
      return _rhs < *this;
    }
    inline bool operator>=(const RenderedFrame& _rhs) const {
      return !(*this < _rhs);
    }
    inline bool operator<=(const RenderedFrame& _rhs) const {
      return !(_rhs < *this);
    }

    static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
    inline std::string toString() const {
      std::ostringstream _aidl_os;
      _aidl_os << "RenderedFrame{";
      _aidl_os << "bufferQueueId: " << ::android::internal::ToString(bufferQueueId);
      _aidl_os << ", slotId: " << ::android::internal::ToString(slotId);
      _aidl_os << ", timestampNs: " << ::android::internal::ToString(timestampNs);
      _aidl_os << "}";
      return _aidl_os.str();
    }
  };
  static inline const int32_t version = 2;
  static inline const std::string hash = "2f7448ba8211c5cd1de7bd6c17fe7c5fd034ebbe";
  static constexpr uint32_t TRANSACTION_onError = FIRST_CALL_TRANSACTION + 0;
  static constexpr uint32_t TRANSACTION_onFramesRendered = FIRST_CALL_TRANSACTION + 1;
  static constexpr uint32_t TRANSACTION_onInputBuffersReleased = FIRST_CALL_TRANSACTION + 2;
  static constexpr uint32_t TRANSACTION_onTripped = FIRST_CALL_TRANSACTION + 3;
  static constexpr uint32_t TRANSACTION_onWorkDone = FIRST_CALL_TRANSACTION + 4;

  static std::shared_ptr<IComponentListener> fromBinder(const ::ndk::SpAIBinder& binder);
  static binder_status_t writeToParcel(AParcel* parcel, const std::shared_ptr<IComponentListener>& instance);
  static binder_status_t readFromParcel(const AParcel* parcel, std::shared_ptr<IComponentListener>* instance);
  virtual ::ndk::ScopedAStatus onError(const ::aidl::android::hardware::media::c2::Status& in_status, int32_t in_errorCode) = 0;
  virtual ::ndk::ScopedAStatus onFramesRendered(const std::vector<::aidl::android::hardware::media::c2::IComponentListener::RenderedFrame>& in_renderedFrames) = 0;
  virtual ::ndk::ScopedAStatus onInputBuffersReleased(const std::vector<::aidl::android::hardware::media::c2::IComponentListener::InputBuffer>& in_inputBuffers) = 0;
  virtual ::ndk::ScopedAStatus onTripped(const std::vector<::aidl::android::hardware::media::c2::SettingResult>& in_settingResults) = 0;
  virtual ::ndk::ScopedAStatus onWorkDone(const ::aidl::android::hardware::media::c2::WorkBundle& in_workBundle) = 0;
  virtual ::ndk::ScopedAStatus getInterfaceVersion(int32_t* _aidl_return) = 0;
  virtual ::ndk::ScopedAStatus getInterfaceHash(std::string* _aidl_return) = 0;
};
class IComponentListenerDefault : public IComponentListener {
public:
  ::ndk::ScopedAStatus onError(const ::aidl::android::hardware::media::c2::Status& in_status, int32_t in_errorCode) override;
  ::ndk::ScopedAStatus onFramesRendered(const std::vector<::aidl::android::hardware::media::c2::IComponentListener::RenderedFrame>& in_renderedFrames) override;
  ::ndk::ScopedAStatus onInputBuffersReleased(const std::vector<::aidl::android::hardware::media::c2::IComponentListener::InputBuffer>& in_inputBuffers) override;
  ::ndk::ScopedAStatus onTripped(const std::vector<::aidl::android::hardware::media::c2::SettingResult>& in_settingResults) override;
  ::ndk::ScopedAStatus onWorkDone(const ::aidl::android::hardware::media::c2::WorkBundle& in_workBundle) override;
  ::ndk::ScopedAStatus getInterfaceVersion(int32_t* _aidl_return) override;
  ::ndk::ScopedAStatus getInterfaceHash(std::string* _aidl_return) override;
  ::ndk::SpAIBinder asBinder() override;
  bool isRemote() override;
};
}  // namespace c2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl

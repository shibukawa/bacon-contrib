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
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl {
namespace android {
namespace hardware {
namespace media {
namespace c2 {
class IInputSurfaceConnectionDelegator;

class IInputSurfaceConnection : public ::ndk::ICInterface {
public:
  typedef IInputSurfaceConnectionDelegator DefaultDelegator;
  static const char* descriptor;
  IInputSurfaceConnection();
  virtual ~IInputSurfaceConnection();

  static inline const int32_t version = 2;
  static inline const std::string hash = "2f7448ba8211c5cd1de7bd6c17fe7c5fd034ebbe";
  static constexpr uint32_t TRANSACTION_disconnect = FIRST_CALL_TRANSACTION + 0;
  static constexpr uint32_t TRANSACTION_signalEndOfStream = FIRST_CALL_TRANSACTION + 1;
  static constexpr uint32_t TRANSACTION_notifiesInputBufferDoneToClient = FIRST_CALL_TRANSACTION + 2;

  static std::shared_ptr<IInputSurfaceConnection> fromBinder(const ::ndk::SpAIBinder& binder);
  static binder_status_t writeToParcel(AParcel* parcel, const std::shared_ptr<IInputSurfaceConnection>& instance);
  static binder_status_t readFromParcel(const AParcel* parcel, std::shared_ptr<IInputSurfaceConnection>* instance);
  virtual ::ndk::ScopedAStatus disconnect() = 0;
  virtual ::ndk::ScopedAStatus signalEndOfStream() = 0;
  virtual ::ndk::ScopedAStatus notifiesInputBufferDoneToClient(bool* _aidl_return) = 0;
  virtual ::ndk::ScopedAStatus getInterfaceVersion(int32_t* _aidl_return) = 0;
  virtual ::ndk::ScopedAStatus getInterfaceHash(std::string* _aidl_return) = 0;
};
class IInputSurfaceConnectionDefault : public IInputSurfaceConnection {
public:
  ::ndk::ScopedAStatus disconnect() override;
  ::ndk::ScopedAStatus signalEndOfStream() override;
  ::ndk::ScopedAStatus notifiesInputBufferDoneToClient(bool* _aidl_return) override;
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

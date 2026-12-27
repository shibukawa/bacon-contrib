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
namespace bufferpool2 {
class IObserverDelegator;

class IObserver : public ::ndk::ICInterface {
public:
  typedef IObserverDelegator DefaultDelegator;
  static const char* descriptor;
  IObserver();
  virtual ~IObserver();

  static inline const int32_t version = 2;
  static inline const std::string hash = "c12818c51418fbfc76f1b81eba6678d75cf526c1";
  static constexpr uint32_t TRANSACTION_onMessage = FIRST_CALL_TRANSACTION + 0;

  static std::shared_ptr<IObserver> fromBinder(const ::ndk::SpAIBinder& binder);
  static binder_status_t writeToParcel(AParcel* parcel, const std::shared_ptr<IObserver>& instance);
  static binder_status_t readFromParcel(const AParcel* parcel, std::shared_ptr<IObserver>* instance);
  virtual ::ndk::ScopedAStatus onMessage(int64_t in_connectionId, int32_t in_msgId) = 0;
  virtual ::ndk::ScopedAStatus getInterfaceVersion(int32_t* _aidl_return) = 0;
  virtual ::ndk::ScopedAStatus getInterfaceHash(std::string* _aidl_return) = 0;
};
class IObserverDefault : public IObserver {
public:
  ::ndk::ScopedAStatus onMessage(int64_t in_connectionId, int32_t in_msgId) override;
  ::ndk::ScopedAStatus getInterfaceVersion(int32_t* _aidl_return) override;
  ::ndk::ScopedAStatus getInterfaceHash(std::string* _aidl_return) override;
  ::ndk::SpAIBinder asBinder() override;
  bool isRemote() override;
};
}  // namespace bufferpool2
}  // namespace media
}  // namespace hardware
}  // namespace android
}  // namespace aidl

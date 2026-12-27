/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: aidl --lang=ndk --structured --stability=vintf --min_sdk_version=37 --version=1 --hash=ef5889d8da1473ff5dfc481b9ce32a3f173ea048 -Icommon/aidl/aidl_api/android.hardware.common/2 -Icommon/fmq/aidl/aidl_api/android.hardware.common.fmq/1 -Igraphics/common/aidl/aidl_api/android.hardware.graphics.common/7 -Icamera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1 -Icamera/common/aidl/aidl_api/android.hardware.camera.common/1 -Icamera/device/aidl/aidl_api/android.hardware.camera.device/1 -Icamera/provider/aidl/aidl_api/android.hardware.camera.provider/1 -h aosp/gen/aidl/include -o aosp/gen/aidl/src camera/device/aidl/aidl_api/android.hardware.camera.device/1/android/hardware/camera/device/HalStream.aidl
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
#include <aidl/android/hardware/graphics/common/BufferUsage.h>
#include <aidl/android/hardware/graphics/common/Dataspace.h>
#include <aidl/android/hardware/graphics/common/PixelFormat.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl {
namespace android {
namespace hardware {
namespace camera {
namespace device {
class HalStream {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t id = 0;
  ::aidl::android::hardware::graphics::common::PixelFormat overrideFormat = ::aidl::android::hardware::graphics::common::PixelFormat(0);
  ::aidl::android::hardware::graphics::common::BufferUsage producerUsage = ::aidl::android::hardware::graphics::common::BufferUsage(0);
  ::aidl::android::hardware::graphics::common::BufferUsage consumerUsage = ::aidl::android::hardware::graphics::common::BufferUsage(0);
  int32_t maxBuffers = 0;
  ::aidl::android::hardware::graphics::common::Dataspace overrideDataSpace = ::aidl::android::hardware::graphics::common::Dataspace(0);
  std::string physicalCameraId;
  bool supportOffline = false;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const HalStream& _rhs) const {
    return std::tie(id, overrideFormat, producerUsage, consumerUsage, maxBuffers, overrideDataSpace, physicalCameraId, supportOffline) == std::tie(_rhs.id, _rhs.overrideFormat, _rhs.producerUsage, _rhs.consumerUsage, _rhs.maxBuffers, _rhs.overrideDataSpace, _rhs.physicalCameraId, _rhs.supportOffline);
  }
  inline bool operator<(const HalStream& _rhs) const {
    return std::tie(id, overrideFormat, producerUsage, consumerUsage, maxBuffers, overrideDataSpace, physicalCameraId, supportOffline) < std::tie(_rhs.id, _rhs.overrideFormat, _rhs.producerUsage, _rhs.consumerUsage, _rhs.maxBuffers, _rhs.overrideDataSpace, _rhs.physicalCameraId, _rhs.supportOffline);
  }
  inline bool operator!=(const HalStream& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const HalStream& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const HalStream& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const HalStream& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "HalStream{";
    _aidl_os << "id: " << ::android::internal::ToString(id);
    _aidl_os << ", overrideFormat: " << ::android::internal::ToString(overrideFormat);
    _aidl_os << ", producerUsage: " << ::android::internal::ToString(producerUsage);
    _aidl_os << ", consumerUsage: " << ::android::internal::ToString(consumerUsage);
    _aidl_os << ", maxBuffers: " << ::android::internal::ToString(maxBuffers);
    _aidl_os << ", overrideDataSpace: " << ::android::internal::ToString(overrideDataSpace);
    _aidl_os << ", physicalCameraId: " << ::android::internal::ToString(physicalCameraId);
    _aidl_os << ", supportOffline: " << ::android::internal::ToString(supportOffline);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace device
}  // namespace camera
}  // namespace hardware
}  // namespace android
}  // namespace aidl

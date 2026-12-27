/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: aidl --lang=ndk --structured --stability=vintf --min_sdk_version=37 --version=1 --hash=ef5889d8da1473ff5dfc481b9ce32a3f173ea048 -Icommon/aidl/aidl_api/android.hardware.common/2 -Icommon/fmq/aidl/aidl_api/android.hardware.common.fmq/1 -Igraphics/common/aidl/aidl_api/android.hardware.graphics.common/7 -Icamera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1 -Icamera/common/aidl/aidl_api/android.hardware.camera.common/1 -Icamera/device/aidl/aidl_api/android.hardware.camera.device/1 -Icamera/provider/aidl/aidl_api/android.hardware.camera.provider/1 -h aosp/gen/aidl/include -o aosp/gen/aidl/src camera/device/aidl/aidl_api/android.hardware.camera.device/1/android/hardware/camera/device/StreamConfiguration.aidl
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
#include <aidl/android/hardware/camera/device/CameraMetadata.h>
#include <aidl/android/hardware/camera/device/Stream.h>
#include <aidl/android/hardware/camera/device/StreamConfigurationMode.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::camera::device {
class CameraMetadata;
class Stream;
}  // namespace aidl::android::hardware::camera::device
namespace aidl {
namespace android {
namespace hardware {
namespace camera {
namespace device {
class StreamConfiguration {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  std::vector<::aidl::android::hardware::camera::device::Stream> streams;
  ::aidl::android::hardware::camera::device::StreamConfigurationMode operationMode = ::aidl::android::hardware::camera::device::StreamConfigurationMode(0);
  ::aidl::android::hardware::camera::device::CameraMetadata sessionParams;
  int32_t streamConfigCounter = 0;
  bool multiResolutionInputImage = false;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const StreamConfiguration& _rhs) const {
    return std::tie(streams, operationMode, sessionParams, streamConfigCounter, multiResolutionInputImage) == std::tie(_rhs.streams, _rhs.operationMode, _rhs.sessionParams, _rhs.streamConfigCounter, _rhs.multiResolutionInputImage);
  }
  inline bool operator<(const StreamConfiguration& _rhs) const {
    return std::tie(streams, operationMode, sessionParams, streamConfigCounter, multiResolutionInputImage) < std::tie(_rhs.streams, _rhs.operationMode, _rhs.sessionParams, _rhs.streamConfigCounter, _rhs.multiResolutionInputImage);
  }
  inline bool operator!=(const StreamConfiguration& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const StreamConfiguration& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const StreamConfiguration& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const StreamConfiguration& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "StreamConfiguration{";
    _aidl_os << "streams: " << ::android::internal::ToString(streams);
    _aidl_os << ", operationMode: " << ::android::internal::ToString(operationMode);
    _aidl_os << ", sessionParams: " << ::android::internal::ToString(sessionParams);
    _aidl_os << ", streamConfigCounter: " << ::android::internal::ToString(streamConfigCounter);
    _aidl_os << ", multiResolutionInputImage: " << ::android::internal::ToString(multiResolutionInputImage);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace device
}  // namespace camera
}  // namespace hardware
}  // namespace android
}  // namespace aidl

/*
 * This file is auto-generated.  DO NOT MODIFY.
 * Using: aidl --lang=ndk --structured --stability=vintf --min_sdk_version=37 --version=1 --hash=ef5889d8da1473ff5dfc481b9ce32a3f173ea048 -Icommon/aidl/aidl_api/android.hardware.common/2 -Icommon/fmq/aidl/aidl_api/android.hardware.common.fmq/1 -Igraphics/common/aidl/aidl_api/android.hardware.graphics.common/7 -Icamera/metadata/aidl/aidl_api/android.hardware.camera.metadata/1 -Icamera/common/aidl/aidl_api/android.hardware.camera.common/1 -Icamera/device/aidl/aidl_api/android.hardware.camera.device/1 -Icamera/provider/aidl/aidl_api/android.hardware.camera.provider/1 -h aosp/gen/aidl/include -o aosp/gen/aidl/src camera/device/aidl/aidl_api/android.hardware.camera.device/1/android/hardware/camera/device/CaptureRequest.aidl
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
#include <aidl/android/hardware/camera/device/PhysicalCameraSetting.h>
#include <aidl/android/hardware/camera/device/StreamBuffer.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::camera::device {
class CameraMetadata;
class PhysicalCameraSetting;
class StreamBuffer;
}  // namespace aidl::android::hardware::camera::device
namespace aidl {
namespace android {
namespace hardware {
namespace camera {
namespace device {
class CaptureRequest {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t frameNumber = 0;
  int64_t fmqSettingsSize = 0L;
  ::aidl::android::hardware::camera::device::CameraMetadata settings;
  ::aidl::android::hardware::camera::device::StreamBuffer inputBuffer;
  int32_t inputWidth = 0;
  int32_t inputHeight = 0;
  std::vector<::aidl::android::hardware::camera::device::StreamBuffer> outputBuffers;
  std::vector<::aidl::android::hardware::camera::device::PhysicalCameraSetting> physicalCameraSettings;

  binder_status_t readFromParcel(const AParcel* parcel);
  binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator==(const CaptureRequest& _rhs) const {
    return std::tie(frameNumber, fmqSettingsSize, settings, inputBuffer, inputWidth, inputHeight, outputBuffers, physicalCameraSettings) == std::tie(_rhs.frameNumber, _rhs.fmqSettingsSize, _rhs.settings, _rhs.inputBuffer, _rhs.inputWidth, _rhs.inputHeight, _rhs.outputBuffers, _rhs.physicalCameraSettings);
  }
  inline bool operator<(const CaptureRequest& _rhs) const {
    return std::tie(frameNumber, fmqSettingsSize, settings, inputBuffer, inputWidth, inputHeight, outputBuffers, physicalCameraSettings) < std::tie(_rhs.frameNumber, _rhs.fmqSettingsSize, _rhs.settings, _rhs.inputBuffer, _rhs.inputWidth, _rhs.inputHeight, _rhs.outputBuffers, _rhs.physicalCameraSettings);
  }
  inline bool operator!=(const CaptureRequest& _rhs) const {
    return !(*this == _rhs);
  }
  inline bool operator>(const CaptureRequest& _rhs) const {
    return _rhs < *this;
  }
  inline bool operator>=(const CaptureRequest& _rhs) const {
    return !(*this < _rhs);
  }
  inline bool operator<=(const CaptureRequest& _rhs) const {
    return !(_rhs < *this);
  }

  static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  inline std::string toString() const {
    std::ostringstream _aidl_os;
    _aidl_os << "CaptureRequest{";
    _aidl_os << "frameNumber: " << ::android::internal::ToString(frameNumber);
    _aidl_os << ", fmqSettingsSize: " << ::android::internal::ToString(fmqSettingsSize);
    _aidl_os << ", settings: " << ::android::internal::ToString(settings);
    _aidl_os << ", inputBuffer: " << ::android::internal::ToString(inputBuffer);
    _aidl_os << ", inputWidth: " << ::android::internal::ToString(inputWidth);
    _aidl_os << ", inputHeight: " << ::android::internal::ToString(inputHeight);
    _aidl_os << ", outputBuffers: " << ::android::internal::ToString(outputBuffers);
    _aidl_os << ", physicalCameraSettings: " << ::android::internal::ToString(physicalCameraSettings);
    _aidl_os << "}";
    return _aidl_os.str();
  }
};
}  // namespace device
}  // namespace camera
}  // namespace hardware
}  // namespace android
}  // namespace aidl

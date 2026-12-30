// Copyright 2026 bacon's authors. Apache-2.0.
//
// bacon's encoders of Codec2 (c2.bacon.avc.encoder, c2.bacon.hevc.encoder):
// bacon encodes their frames on the host's hardware (VideoToolbox on
// macOS, through hwmediacodec), reached through /dev/goldfish_address_space
// (HostEncoder).
#pragma once

#include <C2ComponentFactory.h>
#include <SimpleC2Component.h>
#include <SimpleC2Interface.h>
#include <util/C2InterfaceHelper.h>

#include <map>
#include <vector>

#include "HostEncoder.h"

namespace android {

// EncoderSpec is what tells one encoder from the other.
struct EncoderSpec {
    const char* name;
    const char* mediaType;
    uint8_t hostCodec;  // HostEncoder's codec type
    bool hevc;          // the NAL unit types of HEVC
    uint32_t defaultProfile, defaultLevel;
    std::vector<uint32_t> profiles, levels;
};

const EncoderSpec& AvcEncoderSpec();
const EncoderSpec& HevcEncoderSpec();

class C2BaconEnc : public SimpleC2Component {
  public:
    class IntfImpl;
    C2BaconEnc(const EncoderSpec& spec, c2_node_id_t id, const std::shared_ptr<IntfImpl>& intfImpl);
    ~C2BaconEnc() override;

    // From SimpleC2Component.
    c2_status_t onInit() override;
    c2_status_t onStop() override;
    void onReset() override;
    void onRelease() override;
    c2_status_t onFlush_sm() override;
    void process(const std::unique_ptr<C2Work>& work,
                 const std::shared_ptr<C2BlockPool>& pool) override;
    c2_status_t drain(uint32_t drainMode, const std::shared_ptr<C2BlockPool>& pool) override;

  private:
    bool openHost();
    // packFrame puts the input picture into the host's block, tightly
    // packed: RGBA or BGRA as it is, YUV as NV12. It returns the size, 0
    // when the picture cannot be read.
    size_t packFrame(const C2GraphicView& view, HostEncoder::Format* format);
    // outputPackets hands out the packets that the host has ready: each to
    // the work of its timestamp.
    void outputPackets(const std::unique_ptr<C2Work>& work, const std::shared_ptr<C2BlockPool>& pool);
    void restart();

    const EncoderSpec& mSpec;
    std::shared_ptr<IntfImpl> mIntf;
    HostEncoder mHost;
    std::map<uint64_t, uint64_t> mIndexOf;  // frame index by timestamp, of what the host has
    size_t mMostHeld = 0;  // of mIndexOf
    int mWidth = 0, mHeight = 0;
    bool mCsdSent = false;
    bool mSignalledError = false;
    bool mSignalledEos = false;
    bool mWarnedBitrate = false;
    std::shared_ptr<C2StreamRequestSyncFrameTuning::output> mRequestSync;
    std::shared_ptr<C2StreamBitrateInfo::output> mBitrate;
};

// The factory of the encoder of spec, whose parameters helper describes
// (the store's reflector).
C2ComponentFactory* CreateBaconEncFactory(const EncoderSpec& spec, std::shared_ptr<C2ReflectorHelper> helper);

}  // namespace android

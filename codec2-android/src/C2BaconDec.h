// Copyright 2026 bacon's authors. Apache-2.0.
//
// bacon's decoders of Codec2 (c2.bacon.avc.decoder, c2.bacon.hevc.decoder,
// c2.bacon.av1.decoder): their pictures bacon decodes on the host's
// hardware (VideoToolbox on macOS, through hwmediacodec), reached through
// /dev/goldfish_address_space (HostDecoder).
#pragma once

#include <C2ComponentFactory.h>
#include <SimpleC2Component.h>
#include <SimpleC2Interface.h>
#include <util/C2InterfaceHelper.h>

#include <map>
#include <vector>

#include "HostDecoder.h"

namespace android {

// DecoderSpec is what tells one decoder from the others.
struct DecoderSpec {
    const char* name;
    const char* mediaType;
    uint8_t hostCodec;       // HostDecoder's codec type
    bool sendsCodecConfig;   // the codec config (SPS, PPS, VPS) goes to the host
    uint32_t defaultProfile, defaultLevel;
    std::vector<uint32_t> profiles, levels;
};

const DecoderSpec& AvcDecoderSpec();
const DecoderSpec& HevcDecoderSpec();
const DecoderSpec& Av1DecoderSpec();

class C2BaconDec : public SimpleC2Component {
  public:
    class IntfImpl;
    C2BaconDec(const DecoderSpec& spec, c2_node_id_t id, const std::shared_ptr<IntfImpl>& intfImpl);
    ~C2BaconDec() override;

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
    // outputPictures hands out the pictures that the host has ready: each
    // to the work it came from (by its timestamp, which the host sorts the
    // pictures by, to the work's frame index).
    void outputPictures(const std::unique_ptr<C2Work>& work, const std::shared_ptr<C2BlockPool>& pool);
    bool outputPicture(const HostDecoder::Picture& pic, const std::unique_ptr<C2Work>& work,
                       const std::shared_ptr<C2BlockPool>& pool);
    c2_status_t drainInternal(uint32_t drainMode, const std::shared_ptr<C2BlockPool>& pool,
                              const std::unique_ptr<C2Work>& work);
    void restart();

    const DecoderSpec& mSpec;
    std::shared_ptr<IntfImpl> mIntf;
    HostDecoder mHost;
    std::map<uint64_t, uint64_t> mIndexOf;  // frame index by timestamp, of what the host has
    uint32_t mWidth = 320, mHeight = 240;
    bool mSignalledError = false;
    bool mSignalledOutputEos = false;
};

// The factory of the decoder of spec, whose parameters helper describes
// (the store's reflector).
C2ComponentFactory* CreateBaconDecFactory(const DecoderSpec& spec, std::shared_ptr<C2ReflectorHelper> helper);

}  // namespace android

// Copyright 2026 bacon's authors. Apache-2.0.
//
// The interface of the encoders follows AOSP's software ones (C2SoftAvcEnc,
// C2SoftHevcEnc in frameworks/av/media/codec2/components, Apache-2.0),
// without B-frames, intra refresh and quantization bounds, which the host's
// encoders do not take.

#define LOG_TAG "C2BaconEnc"
#include "C2BaconEnc.h"

#include <C2Config.h>
#include <C2Debug.h>
#include <log/log.h>
#include <media/stagefright/foundation/MediaDefs.h>
#include <string.h>

namespace android {

// How many frames VideoToolbox may hold.
constexpr uint32_t kPipelineDelay = 16;

class C2BaconEnc::IntfImpl : public SimpleInterface<void>::BaseParams {
  public:
    IntfImpl(const std::shared_ptr<C2ReflectorHelper>& helper, const EncoderSpec& spec)
        : SimpleInterface<void>::BaseParams(helper, spec.name, C2Component::KIND_ENCODER,
                                            C2Component::DOMAIN_VIDEO, spec.mediaType) {
        noPrivateBuffers();
        noInputReferences();
        noOutputReferences();
        noTimeStretch();
        setDerivedInstance(this);

        addParameter(DefineParam(mUsage, C2_PARAMKEY_INPUT_STREAM_USAGE)
                             .withConstValue(new C2StreamUsageTuning::input(0u, (uint64_t)C2MemoryUsage::CPU_READ))
                             .build());

        // The frames that the host holds before their packets come out,
        // their inputs given back: the framework keeps no more such works
        // than this (and a few) in flight.
        addParameter(DefineParam(mActualPipelineDelay, C2_PARAMKEY_PIPELINE_DELAY)
                             .withConstValue(new C2ActualPipelineDelayTuning(kPipelineDelay))
                             .build());

        addParameter(DefineParam(mAttrib, C2_PARAMKEY_COMPONENT_ATTRIBUTES)
                             .withConstValue(new C2ComponentAttributesSetting(C2Component::ATTRIB_IS_TEMPORAL))
                             .build());

        addParameter(DefineParam(mSize, C2_PARAMKEY_PICTURE_SIZE)
                             .withDefault(new C2StreamPictureSizeInfo::input(0u, 320, 240))
                             .withFields({C2F(mSize, width).inRange(16, 3840, 2),
                                          C2F(mSize, height).inRange(16, 3840, 2)})
                             .withSetter(SizeSetter)
                             .build());

        addParameter(DefineParam(mFrameRate, C2_PARAMKEY_FRAME_RATE)
                             .withDefault(new C2StreamFrameRateInfo::output(0u, 30.))
                             .withFields({C2F(mFrameRate, value).greaterThan(0.)})
                             .withSetter(Setter<decltype(*mFrameRate)>::StrictValueWithNoDeps)
                             .build());

        addParameter(DefineParam(mBitrateMode, C2_PARAMKEY_BITRATE_MODE)
                             .withDefault(new C2StreamBitrateModeTuning::output(0u, C2Config::BITRATE_VARIABLE))
                             .withFields({C2F(mBitrateMode, value)
                                                  .oneOf({C2Config::BITRATE_VARIABLE, C2Config::BITRATE_CONST})})
                             .withSetter(Setter<decltype(*mBitrateMode)>::StrictValueWithNoDeps)
                             .build());

        addParameter(DefineParam(mBitrate, C2_PARAMKEY_BITRATE)
                             .withDefault(new C2StreamBitrateInfo::output(0u, 2000000))
                             .withFields({C2F(mBitrate, value).inRange(4096, 120000000)})
                             .withSetter(BitrateSetter)
                             .build());

        addParameter(DefineParam(mProfileLevel, C2_PARAMKEY_PROFILE_LEVEL)
                             .withDefault(new C2StreamProfileLevelInfo::output(
                                     0u, C2Config::profile_t(spec.defaultProfile),
                                     C2Config::level_t(spec.defaultLevel)))
                             .withFields({C2F(mProfileLevel, profile).oneOf(spec.profiles),
                                          C2F(mProfileLevel, level).oneOf(spec.levels)})
                             .withSetter(ProfileLevelSetter)
                             .build());

        addParameter(DefineParam(mRequestSync, C2_PARAMKEY_REQUEST_SYNC_FRAME)
                             .withDefault(new C2StreamRequestSyncFrameTuning::output(0u, C2_FALSE))
                             .withFields({C2F(mRequestSync, value).oneOf({C2_FALSE, C2_TRUE})})
                             .withSetter(Setter<decltype(*mRequestSync)>::NonStrictValueWithNoDeps)
                             .build());

        addParameter(DefineParam(mSyncFramePeriod, C2_PARAMKEY_SYNC_FRAME_INTERVAL)
                             .withDefault(new C2StreamSyncFrameIntervalTuning::output(0u, 1000000))
                             .withFields({C2F(mSyncFramePeriod, value).any()})
                             .withSetter(Setter<decltype(*mSyncFramePeriod)>::StrictValueWithNoDeps)
                             .build());

        addParameter(
                DefineParam(mColorAspects, C2_PARAMKEY_COLOR_ASPECTS)
                        .withDefault(new C2StreamColorAspectsInfo::input(
                                0u, C2Color::RANGE_UNSPECIFIED, C2Color::PRIMARIES_UNSPECIFIED,
                                C2Color::TRANSFER_UNSPECIFIED, C2Color::MATRIX_UNSPECIFIED))
                        .withFields({C2F(mColorAspects, range).inRange(C2Color::RANGE_UNSPECIFIED, C2Color::RANGE_OTHER),
                                     C2F(mColorAspects, primaries)
                                             .inRange(C2Color::PRIMARIES_UNSPECIFIED, C2Color::PRIMARIES_OTHER),
                                     C2F(mColorAspects, transfer)
                                             .inRange(C2Color::TRANSFER_UNSPECIFIED, C2Color::TRANSFER_OTHER),
                                     C2F(mColorAspects, matrix)
                                             .inRange(C2Color::MATRIX_UNSPECIFIED, C2Color::MATRIX_OTHER)})
                        .withSetter(ColorAspectsSetter)
                        .build());

        // What the host's encoder writes: video range, BT.709 (VideoToolbox
        // converts RGB with BT.709).
        addParameter(DefineParam(mCodedColorAspects, C2_PARAMKEY_VUI_COLOR_ASPECTS)
                             .withConstValue(new C2StreamColorAspectsInfo::output(
                                     0u, C2Color::RANGE_LIMITED, C2Color::PRIMARIES_BT709,
                                     C2Color::TRANSFER_170M, C2Color::MATRIX_BT709))
                             .build());
    }

    static C2R SizeSetter(bool, const C2P<C2StreamPictureSizeInfo::input>& oldMe,
                          C2P<C2StreamPictureSizeInfo::input>& me) {
        C2R res = C2R::Ok();
        if (!me.F(me.v.width).supportsAtAll(me.v.width)) {
            res = res.plus(C2SettingResultBuilder::BadValue(me.F(me.v.width)));
            me.set().width = oldMe.v.width;
        }
        if (!me.F(me.v.height).supportsAtAll(me.v.height)) {
            res = res.plus(C2SettingResultBuilder::BadValue(me.F(me.v.height)));
            me.set().height = oldMe.v.height;
        }
        // RGBA of the frame must fit in the host's block.
        if (uint64_t(me.v.width) * me.v.height > 3840ull * 2160) {
            res = res.plus(C2SettingResultBuilder::BadValue(me.F(me.v.width)));
            me.set().width = oldMe.v.width;
            me.set().height = oldMe.v.height;
        }
        return res;
    }

    static C2R BitrateSetter(bool, C2P<C2StreamBitrateInfo::output>& me) {
        C2R res = C2R::Ok();
        if (me.v.value <= 4096) me.set().value = 4096;
        return res;
    }

    static C2R ProfileLevelSetter(bool, C2P<C2StreamProfileLevelInfo::output>& me) {
        if (!me.F(me.v.profile).supportsAtAll(me.v.profile)) me.set().profile = me.v.profile;
        return C2R::Ok();
    }

    static C2R ColorAspectsSetter(bool, C2P<C2StreamColorAspectsInfo::input>& me) {
        if (me.v.range > C2Color::RANGE_OTHER) me.set().range = C2Color::RANGE_OTHER;
        if (me.v.primaries > C2Color::PRIMARIES_OTHER) me.set().primaries = C2Color::PRIMARIES_OTHER;
        if (me.v.transfer > C2Color::TRANSFER_OTHER) me.set().transfer = C2Color::TRANSFER_OTHER;
        if (me.v.matrix > C2Color::MATRIX_OTHER) me.set().matrix = C2Color::MATRIX_OTHER;
        return C2R::Ok();
    }

    // The keyframe interval in frames, as AOSP's encoders count it.
    uint32_t getKeyframeInterval_l() const {
        if (mSyncFramePeriod->value < 0 || mSyncFramePeriod->value == INT64_MAX) return 0;
        double period = mSyncFramePeriod->value / 1e6 * mFrameRate->value;
        return (uint32_t)c2_max(c2_min(period + 0.5, double(UINT32_MAX)), 1.);
    }

    // The host's profile: 1 baseline, 2 main, 3 high; 0 its own.
    int getHostProfile_l() const {
        switch (mProfileLevel->profile) {
            case C2Config::PROFILE_AVC_BASELINE:
            case C2Config::PROFILE_AVC_CONSTRAINED_BASELINE:
                return 1;
            case C2Config::PROFILE_AVC_MAIN:
            case C2Config::PROFILE_HEVC_MAIN:
                return 2;
            case C2Config::PROFILE_AVC_HIGH:
            case C2Config::PROFILE_AVC_CONSTRAINED_HIGH:
                return 3;
            default:
                return 0;
        }
    }

    std::shared_ptr<C2StreamPictureSizeInfo::input> getSize_l() const { return mSize; }
    std::shared_ptr<C2StreamFrameRateInfo::output> getFrameRate_l() const { return mFrameRate; }
    std::shared_ptr<C2StreamBitrateInfo::output> getBitrate_l() const { return mBitrate; }
    std::shared_ptr<C2StreamBitrateModeTuning::output> getBitrateMode_l() const { return mBitrateMode; }
    std::shared_ptr<C2StreamRequestSyncFrameTuning::output> getRequestSync_l() const { return mRequestSync; }

  private:
    std::shared_ptr<C2StreamUsageTuning::input> mUsage;
    std::shared_ptr<C2StreamPictureSizeInfo::input> mSize;
    std::shared_ptr<C2StreamFrameRateInfo::output> mFrameRate;
    std::shared_ptr<C2StreamBitrateModeTuning::output> mBitrateMode;
    std::shared_ptr<C2StreamBitrateInfo::output> mBitrate;
    std::shared_ptr<C2StreamProfileLevelInfo::output> mProfileLevel;
    std::shared_ptr<C2StreamRequestSyncFrameTuning::output> mRequestSync;
    std::shared_ptr<C2StreamSyncFrameIntervalTuning::output> mSyncFramePeriod;
    std::shared_ptr<C2StreamColorAspectsInfo::input> mColorAspects;
    std::shared_ptr<C2StreamColorAspectsInfo::output> mCodedColorAspects;
};

C2BaconEnc::C2BaconEnc(const EncoderSpec& spec, c2_node_id_t id, const std::shared_ptr<IntfImpl>& intfImpl)
    : SimpleC2Component(std::make_shared<SimpleInterface<IntfImpl>>(spec.name, id, intfImpl)),
      mSpec(spec),
      mIntf(intfImpl),
      mHost(spec.hostCodec) {}

C2BaconEnc::~C2BaconEnc() { onRelease(); }

c2_status_t C2BaconEnc::onInit() {
    restart();
    return C2_OK;
}

void C2BaconEnc::restart() {
    mHost.close();  // opened again, with the configuration then, at the first frame
    mIndexOf.clear();
    mCsdSent = mSignalledError = mSignalledEos = false;
    mRequestSync.reset();
    mBitrate.reset();
}

c2_status_t C2BaconEnc::onStop() {
    restart();
    return C2_OK;
}

void C2BaconEnc::onReset() { restart(); }

void C2BaconEnc::onRelease() { mHost.close(); }

c2_status_t C2BaconEnc::onFlush_sm() {
    restart();
    return C2_OK;
}

bool C2BaconEnc::openHost() {
    if (mHost.isOpen()) return true;
    HostEncoder::Config c{};
    {
        IntfImpl::Lock lock = mIntf->lock();
        auto size = mIntf->getSize_l();
        mWidth = size->width;
        mHeight = size->height;
        c.width = mWidth;
        c.height = mHeight;
        mBitrate = mIntf->getBitrate_l();
        c.bitrate = mBitrate->value;
        c.frameRate = mIntf->getFrameRate_l()->value;
        c.keyframeInterval = mIntf->getKeyframeInterval_l();
        c.cbr = mIntf->getBitrateMode_l()->value == C2Config::BITRATE_CONST;
        c.profile = mIntf->getHostProfile_l();
        mRequestSync = mIntf->getRequestSync_l();
    }
    ALOGI("%s: %dx%d, %u b/s, %.1f fps, a keyframe every %u frames", mSpec.name, c.width, c.height,
          c.bitrate, c.frameRate, c.keyframeInterval);
    return mHost.open(c);
}

namespace {

void fillEmptyWork(const std::unique_ptr<C2Work>& work) {
    uint32_t flags = 0;
    if (work->input.flags & C2FrameData::FLAG_END_OF_STREAM) flags |= C2FrameData::FLAG_END_OF_STREAM;
    work->worklets.front()->output.flags = (C2FrameData::flags_t)flags;
    work->worklets.front()->output.buffers.clear();
    work->worklets.front()->output.ordinal = work->input.ordinal;
    work->workletsProcessed = 1u;
}

// parameterSets are the NAL units of the parameter sets in an access unit
// (Annex B), with their start codes: SPS and PPS of H.264, VPS, SPS and PPS
// of HEVC.
std::vector<uint8_t> parameterSets(const uint8_t* p, size_t n, bool hevc) {
    std::vector<uint8_t> out;
    size_t i = 0;
    auto startCode = [&](size_t at) -> size_t {  // its length at at, or 0
        if (at + 3 <= n && p[at] == 0 && p[at + 1] == 0 && p[at + 2] == 1) return 3;
        if (at + 4 <= n && p[at] == 0 && p[at + 1] == 0 && p[at + 2] == 0 && p[at + 3] == 1) return 4;
        return 0;
    };
    while (i < n && !startCode(i)) i++;
    while (i < n) {
        size_t sc = startCode(i);
        size_t start = i, body = i + sc;
        size_t j = body;
        while (j < n && !startCode(j)) j++;
        if (body < n) {
            uint8_t type = hevc ? (p[body] >> 1) & 0x3f : p[body] & 0x1f;
            bool ps = hevc ? (type >= 32 && type <= 34) : (type == 7 || type == 8);
            if (ps) out.insert(out.end(), p + start, p + j);
        }
        i = j;
    }
    return out;
}

}  // namespace

size_t C2BaconEnc::packFrame(const C2GraphicView& view, HostEncoder::Format* format) {
    const C2PlanarLayout& layout = view.layout();
    uint8_t* dst = mHost.input();
    const int w = mWidth, h = mHeight;
    if (!dst || int(view.width()) < w || int(view.height()) < h) return 0;
    switch (layout.type) {
        case C2PlanarLayout::TYPE_RGB:
        case C2PlanarLayout::TYPE_RGBA: {
            const C2PlaneInfo& r = layout.planes[C2PlanarLayout::PLANE_R];
            const C2PlaneInfo& g = layout.planes[C2PlanarLayout::PLANE_G];
            const C2PlaneInfo& b = layout.planes[C2PlanarLayout::PLANE_B];
            const uint8_t* pr = view.data()[C2PlanarLayout::PLANE_R];
            const uint8_t* pg = view.data()[C2PlanarLayout::PLANE_G];
            const uint8_t* pb = view.data()[C2PlanarLayout::PLANE_B];
            const bool alpha = layout.type == C2PlanarLayout::TYPE_RGBA;
            const uint8_t* pa = alpha ? view.data()[C2PlanarLayout::PLANE_A] : nullptr;
            // Pixels of 4 bytes, R G B A or B G R A, rows as they are.
            if (r.colInc == 4 && g.colInc == 4 && b.colInc == 4 && pg == pr + 1 &&
                (pb == pr + 2 || pb == pr - 2)) {
                const bool bgra = pb == pr - 2;
                const uint8_t* base = bgra ? pb : pr;
                for (int y = 0; y < h; y++) memcpy(dst + y * w * 4, base + y * r.rowInc, size_t(w) * 4);
                *format = bgra ? HostEncoder::kBGRA : HostEncoder::kRGBA;
                return size_t(w) * h * 4;
            }
            for (int y = 0; y < h; y++) {
                uint8_t* d = dst + y * w * 4;
                for (int x = 0; x < w; x++) {
                    d[4 * x] = pr[y * r.rowInc + x * r.colInc];
                    d[4 * x + 1] = pg[y * g.rowInc + x * g.colInc];
                    d[4 * x + 2] = pb[y * b.rowInc + x * b.colInc];
                    const C2PlaneInfo& a = layout.planes[C2PlanarLayout::PLANE_A];
                    d[4 * x + 3] = pa ? pa[y * a.rowInc + x * a.colInc] : 255;
                }
            }
            *format = HostEncoder::kRGBA;
            return size_t(w) * h * 4;
        }
        case C2PlanarLayout::TYPE_YUV: {
            const C2PlaneInfo& py = layout.planes[C2PlanarLayout::PLANE_Y];
            const C2PlaneInfo& pu = layout.planes[C2PlanarLayout::PLANE_U];
            const C2PlaneInfo& pv = layout.planes[C2PlanarLayout::PLANE_V];
            if (py.allocatedDepth != 8 || pu.colSampling != 2 || pu.rowSampling != 2) {
                ALOGE("YUV of %u bits, chroma sampled %ux%u: not 4:2:0 of 8 bits", py.allocatedDepth,
                      pu.colSampling, pu.rowSampling);
                return 0;
            }
            const uint8_t* y0 = view.data()[C2PlanarLayout::PLANE_Y];
            const uint8_t* u0 = view.data()[C2PlanarLayout::PLANE_U];
            const uint8_t* v0 = view.data()[C2PlanarLayout::PLANE_V];
            for (int y = 0; y < h; y++) {
                const uint8_t* s = y0 + y * py.rowInc;
                uint8_t* d = dst + y * w;
                if (py.colInc == 1) {
                    memcpy(d, s, w);
                } else {
                    for (int x = 0; x < w; x++) d[x] = s[x * py.colInc];
                }
            }
            uint8_t* uv = dst + w * h;
            const bool nv12 = pu.colInc == 2 && pv.colInc == 2 && v0 == u0 + 1;
            for (int y = 0; y < h / 2; y++) {
                uint8_t* d = uv + y * w;
                if (nv12) {
                    memcpy(d, u0 + y * pu.rowInc, w);
                    continue;
                }
                for (int x = 0; x < w / 2; x++) {
                    d[2 * x] = u0[y * pu.rowInc + x * pu.colInc];
                    d[2 * x + 1] = v0[y * pv.rowInc + x * pv.colInc];
                }
            }
            *format = HostEncoder::kNV12;
            return size_t(w) * h * 3 / 2;
        }
        default:
            ALOGE("input of layout type %d", layout.type);
            return 0;
    }
}

void C2BaconEnc::outputPackets(const std::unique_ptr<C2Work>& work, const std::shared_ptr<C2BlockPool>& pool) {
    HostEncoder::Packet p;
    while (mHost.packet(&p)) {
        uint64_t index = work ? work->input.ordinal.frameIndex.peeku() : 0;
        if (auto it = mIndexOf.find(p.timestamp); it != mIndexOf.end()) {
            index = it->second;
            mIndexOf.erase(it);
        } else if (!work) {
            ALOGW("a packet of timestamp %llu that no work has", (unsigned long long)p.timestamp);
            continue;
        }
        std::shared_ptr<C2LinearBlock> block;
        C2MemoryUsage usage = {C2MemoryUsage::CPU_READ, C2MemoryUsage::CPU_WRITE};
        c2_status_t err = pool->fetchLinearBlock(p.size, usage, &block);
        if (err != C2_OK) {
            ALOGE("fetchLinearBlock %zu: %d", p.size, err);
            mSignalledError = true;
            if (work) {
                work->result = err;
                work->workletsProcessed = 1u;
            }
            return;
        }
        {
            C2WriteView wv = block->map().get();
            if (wv.error()) {
                ALOGE("map of the output: %d", wv.error());
                mSignalledError = true;
                if (work) {
                    work->result = C2_CORRUPTED;
                    work->workletsProcessed = 1u;
                }
                return;
            }
            memcpy(wv.data(), p.data, p.size);
        }
        std::shared_ptr<C2Buffer> buffer = createLinearBuffer(block, 0, p.size);
        if (p.keyframe) {
            buffer->setInfo(std::make_shared<C2StreamPictureTypeMaskInfo::output>(0u, C2Config::SYNC_FRAME));
        }
        // The codec config, once: the parameter sets of the first keyframe.
        std::shared_ptr<C2StreamInitDataInfo::output> csd;
        if (!mCsdSent && p.keyframe) {
            std::vector<uint8_t> ps = parameterSets(p.data, p.size, mSpec.hevc);
            if (!ps.empty()) {
                csd = C2StreamInitDataInfo::output::AllocShared(ps.size(), 0u);
                memcpy(csd->m.value, ps.data(), ps.size());
                mCsdSent = true;
            }
        }
        auto fill = [buffer, index, csd](const std::unique_ptr<C2Work>& w) {
            uint32_t flags = 0;
            if ((w->input.flags & C2FrameData::FLAG_END_OF_STREAM) && c2_cntr64_t(index) == w->input.ordinal.frameIndex) {
                flags |= C2FrameData::FLAG_END_OF_STREAM;
            }
            if (csd) w->worklets.front()->output.configUpdate.push_back(C2Param::Copy(*csd));
            w->worklets.front()->output.flags = (C2FrameData::flags_t)flags;
            w->worklets.front()->output.buffers.clear();
            w->worklets.front()->output.buffers.push_back(buffer);
            w->worklets.front()->output.ordinal = w->input.ordinal;
            w->workletsProcessed = 1u;
        };
        if (work && c2_cntr64_t(index) == work->input.ordinal.frameIndex) {
            fill(work);
        } else {
            finish(index, fill);
        }
    }
}

void C2BaconEnc::process(const std::unique_ptr<C2Work>& work, const std::shared_ptr<C2BlockPool>& pool) {
    work->result = C2_OK;
    work->workletsProcessed = 0u;
    work->worklets.front()->output.configUpdate.clear();
    work->worklets.front()->output.flags = work->input.flags;
    if (mSignalledError || mSignalledEos) {
        work->result = C2_BAD_VALUE;
        return;
    }
    const bool eos = (work->input.flags & C2FrameData::FLAG_END_OF_STREAM) != 0;
    std::shared_ptr<const C2GraphicView> view;
    if (!work->input.buffers.empty() && work->input.buffers[0] &&
        !work->input.buffers[0]->data().graphicBlocks().empty()) {
        view = std::make_shared<const C2GraphicView>(
                work->input.buffers[0]->data().graphicBlocks().front().map().get());
        if (view->error() != C2_OK) {
            ALOGE("map of the input: %d", view->error());
            work->result = C2_CORRUPTED;
            work->workletsProcessed = 1u;
            return;
        }
    }
    const bool hasFrame = view != nullptr;
    if (hasFrame) {
        if (!openHost()) {
            mSignalledError = true;
            work->result = C2_CORRUPTED;
            work->workletsProcessed = 1u;
            return;
        }
        bool key = false;
        {
            IntfImpl::Lock lock = mIntf->lock();
            auto requestSync = mIntf->getRequestSync_l();
            auto bitrate = mIntf->getBitrate_l();
            lock.unlock();
            if (requestSync != mRequestSync) {
                if (requestSync->value) {
                    C2StreamRequestSyncFrameTuning::output clearSync(0u, C2_FALSE);
                    std::vector<std::unique_ptr<C2SettingResult>> failures;
                    mIntf->config({&clearSync}, C2_MAY_BLOCK, &failures);
                    key = true;
                }
                mRequestSync = requestSync;
            }
            if (bitrate != mBitrate && !mWarnedBitrate) {
                ALOGW("the host's encoder keeps its bitrate (%u b/s asked)", bitrate->value);
                mWarnedBitrate = true;
            }
        }
        HostEncoder::Format format;
        size_t size = packFrame(*view, &format);
        const uint64_t ts = work->input.ordinal.timestamp.peeku();
        if (!size) {
            mSignalledError = true;
            work->result = C2_BAD_VALUE;
            work->workletsProcessed = 1u;
            return;
        }
        mIndexOf[ts] = work->input.ordinal.frameIndex.peeku();
        if (mIndexOf.size() > mMostHeld) {
            mMostHeld = mIndexOf.size();
            if (mMostHeld > kPipelineDelay) ALOGW("the host holds %zu frames, more than %u", mMostHeld, kPipelineDelay);
            else ALOGV("the host holds %zu frames", mMostHeld);
        }
        if (!mHost.encode(size, format, ts, key)) {
            ALOGE("the host did not take a frame of %dx%d", mWidth, mHeight);
            mSignalledError = true;
            work->result = C2_CORRUPTED;
            work->workletsProcessed = 1u;
            return;
        }
        // The host has the frame: the client has its buffer back now, not
        // once the packet comes out (VideoToolbox holds several frames, more
        // than the client has buffers).
        view.reset();
        work->input.buffers.clear();
    }
    outputPackets(work, pool);
    if (eos) {
        mHost.flush();
        outputPackets(work, pool);
        mSignalledEos = true;
        if (work->workletsProcessed == 0u) fillEmptyWork(work);
    } else if (!hasFrame) {
        fillEmptyWork(work);
    }
}

c2_status_t C2BaconEnc::drain(uint32_t drainMode, const std::shared_ptr<C2BlockPool>& pool) {
    if (drainMode == NO_DRAIN) return C2_OK;
    if (drainMode == DRAIN_CHAIN) return C2_OMITTED;
    mHost.flush();
    outputPackets(nullptr, pool);
    return C2_OK;
}

namespace {

class Factory : public C2ComponentFactory {
  public:
    Factory(const EncoderSpec& spec, std::shared_ptr<C2ReflectorHelper> helper)
        : mSpec(spec), mHelper(std::move(helper)) {}

    c2_status_t createComponent(c2_node_id_t id, std::shared_ptr<C2Component>* const component,
                                std::function<void(C2Component*)> deleter) override {
        *component = std::shared_ptr<C2Component>(
                new C2BaconEnc(mSpec, id, std::make_shared<C2BaconEnc::IntfImpl>(mHelper, mSpec)), deleter);
        return C2_OK;
    }

    c2_status_t createInterface(c2_node_id_t id, std::shared_ptr<C2ComponentInterface>* const interface,
                                std::function<void(C2ComponentInterface*)> deleter) override {
        *interface = std::shared_ptr<C2ComponentInterface>(
                new SimpleInterface<C2BaconEnc::IntfImpl>(mSpec.name, id,
                                                          std::make_shared<C2BaconEnc::IntfImpl>(mHelper, mSpec)),
                deleter);
        return C2_OK;
    }

  private:
    const EncoderSpec& mSpec;
    std::shared_ptr<C2ReflectorHelper> mHelper;
};

}  // namespace

C2ComponentFactory* CreateBaconEncFactory(const EncoderSpec& spec, std::shared_ptr<C2ReflectorHelper> helper) {
    return new Factory(spec, std::move(helper));
}

const EncoderSpec& AvcEncoderSpec() {
    static const EncoderSpec spec{
            "c2.bacon.avc.encoder", MEDIA_MIMETYPE_VIDEO_AVC, HostEncoder::kH264, false,
            C2Config::PROFILE_AVC_HIGH, C2Config::LEVEL_AVC_4_1,
            {C2Config::PROFILE_AVC_BASELINE, C2Config::PROFILE_AVC_CONSTRAINED_BASELINE, C2Config::PROFILE_AVC_MAIN,
             C2Config::PROFILE_AVC_CONSTRAINED_HIGH, C2Config::PROFILE_AVC_HIGH},
            {C2Config::LEVEL_AVC_1, C2Config::LEVEL_AVC_1B, C2Config::LEVEL_AVC_1_1, C2Config::LEVEL_AVC_1_2,
             C2Config::LEVEL_AVC_1_3, C2Config::LEVEL_AVC_2, C2Config::LEVEL_AVC_2_1, C2Config::LEVEL_AVC_2_2,
             C2Config::LEVEL_AVC_3, C2Config::LEVEL_AVC_3_1, C2Config::LEVEL_AVC_3_2, C2Config::LEVEL_AVC_4,
             C2Config::LEVEL_AVC_4_1, C2Config::LEVEL_AVC_4_2, C2Config::LEVEL_AVC_5, C2Config::LEVEL_AVC_5_1,
             C2Config::LEVEL_AVC_5_2}};
    return spec;
}

const EncoderSpec& HevcEncoderSpec() {
    static const EncoderSpec spec{
            "c2.bacon.hevc.encoder", MEDIA_MIMETYPE_VIDEO_HEVC, HostEncoder::kHEVC, true,
            C2Config::PROFILE_HEVC_MAIN, C2Config::LEVEL_HEVC_MAIN_4_1,
            {C2Config::PROFILE_HEVC_MAIN},
            {C2Config::LEVEL_HEVC_MAIN_1, C2Config::LEVEL_HEVC_MAIN_2, C2Config::LEVEL_HEVC_MAIN_2_1,
             C2Config::LEVEL_HEVC_MAIN_3, C2Config::LEVEL_HEVC_MAIN_3_1, C2Config::LEVEL_HEVC_MAIN_4,
             C2Config::LEVEL_HEVC_MAIN_4_1, C2Config::LEVEL_HEVC_MAIN_5, C2Config::LEVEL_HEVC_MAIN_5_1,
             C2Config::LEVEL_HEVC_MAIN_5_2}};
    return spec;
}

}  // namespace android

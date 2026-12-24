// Copyright 2026 bacon's authors. Apache-2.0.
//
// The interface of the component follows AOSP's C2SoftGav1Dec
// (frameworks/av/media/codec2/components/gav1, Apache-2.0), without HDR10+
// and 10-bit output for now.

#define LOG_TAG "C2BaconAv1Dec"
#include "C2BaconAv1Dec.h"

#include <C2Config.h>
#include <C2Debug.h>
#include <log/log.h>
#include <media/stagefright/foundation/MediaDefs.h>
#include <util/C2InterfaceHelper.h>

namespace android {

namespace {
constexpr size_t kMinInputBufferSize = 2 * 1024 * 1024;
}  // namespace

class C2BaconAv1Dec::IntfImpl : public SimpleInterface<void>::BaseParams {
  public:
    explicit IntfImpl(const std::shared_ptr<C2ReflectorHelper>& helper)
        : SimpleInterface<void>::BaseParams(helper, kBaconAv1DecName, C2Component::KIND_DECODER,
                                            C2Component::DOMAIN_VIDEO, MEDIA_MIMETYPE_VIDEO_AV1) {
        noPrivateBuffers();
        noInputReferences();
        noOutputReferences();
        noInputLatency();
        noTimeStretch();

        addParameter(DefineParam(mAttrib, C2_PARAMKEY_COMPONENT_ATTRIBUTES)
                             .withConstValue(new C2ComponentAttributesSetting(
                                     C2Component::ATTRIB_IS_TEMPORAL))
                             .build());

        addParameter(DefineParam(mSize, C2_PARAMKEY_PICTURE_SIZE)
                             .withDefault(new C2StreamPictureSizeInfo::output(0u, 320, 240))
                             .withFields({
                                     C2F(mSize, width).inRange(2, 4096),
                                     C2F(mSize, height).inRange(2, 4096),
                             })
                             .withSetter(SizeSetter)
                             .build());

        addParameter(DefineParam(mProfileLevel, C2_PARAMKEY_PROFILE_LEVEL)
                             .withDefault(new C2StreamProfileLevelInfo::input(
                                     0u, C2Config::PROFILE_AV1_0, C2Config::LEVEL_AV1_2_1))
                             .withFields({C2F(mProfileLevel, profile).oneOf({C2Config::PROFILE_AV1_0}),
                                          C2F(mProfileLevel, level)
                                                  .oneOf({
                                                          C2Config::LEVEL_AV1_2, C2Config::LEVEL_AV1_2_1,
                                                          C2Config::LEVEL_AV1_2_2, C2Config::LEVEL_AV1_2_3,
                                                          C2Config::LEVEL_AV1_3, C2Config::LEVEL_AV1_3_1,
                                                          C2Config::LEVEL_AV1_3_2, C2Config::LEVEL_AV1_3_3,
                                                          C2Config::LEVEL_AV1_4, C2Config::LEVEL_AV1_4_1,
                                                          C2Config::LEVEL_AV1_4_2, C2Config::LEVEL_AV1_4_3,
                                                          C2Config::LEVEL_AV1_5, C2Config::LEVEL_AV1_5_1,
                                                          C2Config::LEVEL_AV1_5_2, C2Config::LEVEL_AV1_5_3,
                                                  })})
                             .withSetter(ProfileLevelSetter, mSize)
                             .build());

        addParameter(DefineParam(mMaxSize, C2_PARAMKEY_MAX_PICTURE_SIZE)
                             .withDefault(new C2StreamMaxPictureSizeTuning::output(0u, 320, 240))
                             .withFields({
                                     C2F(mSize, width).inRange(2, 4096, 2),
                                     C2F(mSize, height).inRange(2, 4096, 2),
                             })
                             .withSetter(MaxPictureSizeSetter, mSize)
                             .build());

        addParameter(DefineParam(mMaxInputSize, C2_PARAMKEY_INPUT_MAX_BUFFER_SIZE)
                             .withDefault(new C2StreamMaxBufferSizeInfo::input(0u, kMinInputBufferSize))
                             .withFields({C2F(mMaxInputSize, value).any()})
                             .calculatedAs(MaxInputSizeSetter, mMaxSize)
                             .build());

        std::shared_ptr<C2StreamColorInfo::output> defaultColorInfo =
                C2StreamColorInfo::output::AllocShared({C2ChromaOffsetStruct::ITU_YUV_420_0()}, 0u,
                                                       8u /* bitDepth */, C2Color::YUV_420);
        helper->addStructDescriptors<C2ChromaOffsetStruct>();
        addParameter(DefineParam(mColorInfo, C2_PARAMKEY_CODED_COLOR_INFO)
                             .withConstValue(defaultColorInfo)
                             .build());

        addParameter(
                DefineParam(mDefaultColorAspects, C2_PARAMKEY_DEFAULT_COLOR_ASPECTS)
                        .withDefault(new C2StreamColorAspectsTuning::output(
                                0u, C2Color::RANGE_UNSPECIFIED, C2Color::PRIMARIES_UNSPECIFIED,
                                C2Color::TRANSFER_UNSPECIFIED, C2Color::MATRIX_UNSPECIFIED))
                        .withFields({C2F(mDefaultColorAspects, range)
                                             .inRange(C2Color::RANGE_UNSPECIFIED, C2Color::RANGE_OTHER),
                                     C2F(mDefaultColorAspects, primaries)
                                             .inRange(C2Color::PRIMARIES_UNSPECIFIED,
                                                      C2Color::PRIMARIES_OTHER),
                                     C2F(mDefaultColorAspects, transfer)
                                             .inRange(C2Color::TRANSFER_UNSPECIFIED,
                                                      C2Color::TRANSFER_OTHER),
                                     C2F(mDefaultColorAspects, matrix)
                                             .inRange(C2Color::MATRIX_UNSPECIFIED,
                                                      C2Color::MATRIX_OTHER)})
                        .withSetter(DefaultColorAspectsSetter)
                        .build());

        addParameter(
                DefineParam(mCodedColorAspects, C2_PARAMKEY_VUI_COLOR_ASPECTS)
                        .withDefault(new C2StreamColorAspectsInfo::input(
                                0u, C2Color::RANGE_LIMITED, C2Color::PRIMARIES_UNSPECIFIED,
                                C2Color::TRANSFER_UNSPECIFIED, C2Color::MATRIX_UNSPECIFIED))
                        .withFields({C2F(mCodedColorAspects, range)
                                             .inRange(C2Color::RANGE_UNSPECIFIED, C2Color::RANGE_OTHER),
                                     C2F(mCodedColorAspects, primaries)
                                             .inRange(C2Color::PRIMARIES_UNSPECIFIED,
                                                      C2Color::PRIMARIES_OTHER),
                                     C2F(mCodedColorAspects, transfer)
                                             .inRange(C2Color::TRANSFER_UNSPECIFIED,
                                                      C2Color::TRANSFER_OTHER),
                                     C2F(mCodedColorAspects, matrix)
                                             .inRange(C2Color::MATRIX_UNSPECIFIED,
                                                      C2Color::MATRIX_OTHER)})
                        .withSetter(CodedColorAspectsSetter)
                        .build());

        addParameter(
                DefineParam(mColorAspects, C2_PARAMKEY_COLOR_ASPECTS)
                        .withDefault(new C2StreamColorAspectsInfo::output(
                                0u, C2Color::RANGE_UNSPECIFIED, C2Color::PRIMARIES_UNSPECIFIED,
                                C2Color::TRANSFER_UNSPECIFIED, C2Color::MATRIX_UNSPECIFIED))
                        .withFields({C2F(mColorAspects, range)
                                             .inRange(C2Color::RANGE_UNSPECIFIED, C2Color::RANGE_OTHER),
                                     C2F(mColorAspects, primaries)
                                             .inRange(C2Color::PRIMARIES_UNSPECIFIED,
                                                      C2Color::PRIMARIES_OTHER),
                                     C2F(mColorAspects, transfer)
                                             .inRange(C2Color::TRANSFER_UNSPECIFIED,
                                                      C2Color::TRANSFER_OTHER),
                                     C2F(mColorAspects, matrix)
                                             .inRange(C2Color::MATRIX_UNSPECIFIED,
                                                      C2Color::MATRIX_OTHER)})
                        .withSetter(ColorAspectsSetter, mDefaultColorAspects, mCodedColorAspects)
                        .build());

        // YCBCR_420_888 for byte buffers, IMPLEMENTATION_DEFINED to know
        // when a Surface takes the pictures.
        std::vector<uint32_t> pixelFormats = {HAL_PIXEL_FORMAT_YCBCR_420_888,
                                              HAL_PIXEL_FORMAT_IMPLEMENTATION_DEFINED};
        addParameter(DefineParam(mPixelFormat, C2_PARAMKEY_PIXEL_FORMAT)
                             .withDefault(new C2StreamPixelFormatInfo::output(
                                     0u, HAL_PIXEL_FORMAT_YCBCR_420_888))
                             .withFields({C2F(mPixelFormat, value).oneOf(pixelFormats)})
                             .withSetter((Setter<decltype(*mPixelFormat)>::StrictValueWithNoDeps))
                             .build());
    }

    static C2R SizeSetter(bool, const C2P<C2StreamPictureSizeInfo::output>& oldMe,
                          C2P<C2StreamPictureSizeInfo::output>& me) {
        C2R res = C2R::Ok();
        if (!me.F(me.v.width).supportsAtAll(me.v.width)) {
            res = res.plus(C2SettingResultBuilder::BadValue(me.F(me.v.width)));
            me.set().width = oldMe.v.width;
        }
        if (!me.F(me.v.height).supportsAtAll(me.v.height)) {
            res = res.plus(C2SettingResultBuilder::BadValue(me.F(me.v.height)));
            me.set().height = oldMe.v.height;
        }
        return res;
    }

    static C2R MaxPictureSizeSetter(bool, C2P<C2StreamMaxPictureSizeTuning::output>& me,
                                    const C2P<C2StreamPictureSizeInfo::output>& size) {
        me.set().width = c2_min(c2_max(me.v.width, size.v.width), 4096u);
        me.set().height = c2_min(c2_max(me.v.height, size.v.height), 4096u);
        return C2R::Ok();
    }

    static C2R MaxInputSizeSetter(bool, C2P<C2StreamMaxBufferSizeInfo::input>& me,
                                  const C2P<C2StreamMaxPictureSizeTuning::output>& maxSize) {
        // a compression ratio of 2, with a floor
        me.set().value = c2_max(
                (((maxSize.v.width + 63) / 64) * ((maxSize.v.height + 63) / 64) * 3072),
                kMinInputBufferSize);
        return C2R::Ok();
    }

    static C2R DefaultColorAspectsSetter(bool, C2P<C2StreamColorAspectsTuning::output>& me) {
        if (me.v.range > C2Color::RANGE_OTHER) me.set().range = C2Color::RANGE_OTHER;
        if (me.v.primaries > C2Color::PRIMARIES_OTHER) me.set().primaries = C2Color::PRIMARIES_OTHER;
        if (me.v.transfer > C2Color::TRANSFER_OTHER) me.set().transfer = C2Color::TRANSFER_OTHER;
        if (me.v.matrix > C2Color::MATRIX_OTHER) me.set().matrix = C2Color::MATRIX_OTHER;
        return C2R::Ok();
    }

    static C2R CodedColorAspectsSetter(bool, C2P<C2StreamColorAspectsInfo::input>& me) {
        if (me.v.range > C2Color::RANGE_OTHER) me.set().range = C2Color::RANGE_OTHER;
        if (me.v.primaries > C2Color::PRIMARIES_OTHER) me.set().primaries = C2Color::PRIMARIES_OTHER;
        if (me.v.transfer > C2Color::TRANSFER_OTHER) me.set().transfer = C2Color::TRANSFER_OTHER;
        if (me.v.matrix > C2Color::MATRIX_OTHER) me.set().matrix = C2Color::MATRIX_OTHER;
        return C2R::Ok();
    }

    static C2R ColorAspectsSetter(bool, C2P<C2StreamColorAspectsInfo::output>& me,
                                  const C2P<C2StreamColorAspectsTuning::output>& def,
                                  const C2P<C2StreamColorAspectsInfo::input>& coded) {
        // default values for what is unspecified, coded values for the rest
        me.set().range = coded.v.range == RANGE_UNSPECIFIED ? def.v.range : coded.v.range;
        me.set().primaries =
                coded.v.primaries == PRIMARIES_UNSPECIFIED ? def.v.primaries : coded.v.primaries;
        me.set().transfer =
                coded.v.transfer == TRANSFER_UNSPECIFIED ? def.v.transfer : coded.v.transfer;
        me.set().matrix = coded.v.matrix == MATRIX_UNSPECIFIED ? def.v.matrix : coded.v.matrix;
        return C2R::Ok();
    }

    static C2R ProfileLevelSetter(bool, C2P<C2StreamProfileLevelInfo::input>&,
                                  const C2P<C2StreamPictureSizeInfo::output>&) {
        return C2R::Ok();
    }

    std::shared_ptr<C2StreamPixelFormatInfo::output> getPixelFormat_l() const { return mPixelFormat; }

  private:
    std::shared_ptr<C2StreamProfileLevelInfo::input> mProfileLevel;
    std::shared_ptr<C2StreamPictureSizeInfo::output> mSize;
    std::shared_ptr<C2StreamMaxPictureSizeTuning::output> mMaxSize;
    std::shared_ptr<C2StreamMaxBufferSizeInfo::input> mMaxInputSize;
    std::shared_ptr<C2StreamColorInfo::output> mColorInfo;
    std::shared_ptr<C2StreamPixelFormatInfo::output> mPixelFormat;
    std::shared_ptr<C2StreamColorAspectsTuning::output> mDefaultColorAspects;
    std::shared_ptr<C2StreamColorAspectsInfo::input> mCodedColorAspects;
    std::shared_ptr<C2StreamColorAspectsInfo::output> mColorAspects;
};

C2BaconAv1Dec::C2BaconAv1Dec(const char* name, c2_node_id_t id,
                             const std::shared_ptr<IntfImpl>& intfImpl)
    : SimpleC2Component(std::make_shared<SimpleInterface<IntfImpl>>(name, id, intfImpl)),
      mIntf(intfImpl) {}

C2BaconAv1Dec::~C2BaconAv1Dec() { onRelease(); }

c2_status_t C2BaconAv1Dec::onInit() {
    mSignalledError = mSignalledOutputEos = false;
    return mHost.open(mWidth, mHeight) ? C2_OK : C2_CORRUPTED;
}

c2_status_t C2BaconAv1Dec::onStop() {
    mSignalledError = mSignalledOutputEos = false;
    mHost.reset(mWidth, mHeight);
    return C2_OK;
}

void C2BaconAv1Dec::onReset() { (void)onStop(); }

void C2BaconAv1Dec::onRelease() { mHost.close(); }

c2_status_t C2BaconAv1Dec::onFlush_sm() {
    // What the host holds belongs to the works that are flushed.
    mHost.reset(mWidth, mHeight);
    mSignalledError = mSignalledOutputEos = false;
    return C2_OK;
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

// copyI420 copies a tightly packed I420 picture into a view, by its layout:
// planes with their own row and column steps (YV12's, NV12's, any).
void copyI420(C2GraphicView& view, const uint8_t* src, int w, int h) {
    const C2PlanarLayout& layout = view.layout();
    const uint8_t* srcPlane[3] = {src, src + w * h, src + w * h + (w / 2) * (h / 2)};
    const int srcStride[3] = {w, w / 2, w / 2};
    const int planeW[3] = {w, w / 2, w / 2};
    const int planeH[3] = {h, h / 2, h / 2};
    const int idx[3] = {C2PlanarLayout::PLANE_Y, C2PlanarLayout::PLANE_U, C2PlanarLayout::PLANE_V};
    for (int p = 0; p < 3; p++) {
        const C2PlaneInfo& info = layout.planes[idx[p]];
        uint8_t* dst = const_cast<uint8_t*>(view.data()[idx[p]]);
        const int32_t row = info.rowInc, col = info.colInc;
        for (int y = 0; y < planeH[p]; y++) {
            const uint8_t* s = srcPlane[p] + y * srcStride[p];
            uint8_t* d = dst + y * row;
            if (col == 1) {
                memcpy(d, s, planeW[p]);
            } else {
                for (int x = 0; x < planeW[p]; x++) d[x * col] = s[x];
            }
        }
    }
}

}  // namespace

bool C2BaconAv1Dec::outputPicture(const HostDecoder::Picture& pic, const std::unique_ptr<C2Work>& work,
                                  const std::shared_ptr<C2BlockPool>& pool) {
    if (uint32_t(pic.width) != mWidth || uint32_t(pic.height) != mHeight) {
        mWidth = pic.width;
        mHeight = pic.height;
        C2StreamPictureSizeInfo::output size(0u, mWidth, mHeight);
        std::vector<std::unique_ptr<C2SettingResult>> failures;
        if (mIntf->config({&size}, C2_MAY_BLOCK, &failures) != C2_OK) {
            ALOGE("config of the picture size %ux%u failed", mWidth, mHeight);
            mSignalledError = true;
            if (work) {
                work->result = C2_CORRUPTED;
                work->workletsProcessed = 1u;
            }
            return false;
        }
        if (work) work->worklets.front()->output.configUpdate.push_back(C2Param::Copy(size));
    }
    std::shared_ptr<C2GraphicBlock> block;
    // The flexible format: minigbm (with bacon's patch) makes it YV12 for
    // the CPU and NV12 for the GPU and the display.
    C2MemoryUsage usage = {C2MemoryUsage::CPU_READ, C2MemoryUsage::CPU_WRITE};
    c2_status_t err = pool->fetchGraphicBlock(mWidth, mHeight, HAL_PIXEL_FORMAT_YCBCR_420_888, usage, &block);
    if (err != C2_OK) {
        ALOGE("fetchGraphicBlock %ux%u: %d", mWidth, mHeight, err);
        if (work) work->result = err;
        return false;
    }
    {
        C2GraphicView view = block->map().get();
        if (view.error()) {
            ALOGE("map of the graphic block: %d", view.error());
            if (work) work->result = C2_CORRUPTED;
            return false;
        }
        copyI420(view, pic.i420, pic.width, pic.height);
    }
    std::shared_ptr<C2Buffer> buffer = createGraphicBuffer(std::move(block), C2Rect(mWidth, mHeight));
    uint64_t index = pic.index;
    auto fill = [buffer, index](const std::unique_ptr<C2Work>& w) {
        uint32_t flags = 0;
        if ((w->input.flags & C2FrameData::FLAG_END_OF_STREAM) && c2_cntr64_t(index) == w->input.ordinal.frameIndex) {
            flags |= C2FrameData::FLAG_END_OF_STREAM;
        }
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
    return true;
}

void C2BaconAv1Dec::outputPictures(const std::unique_ptr<C2Work>& work,
                                   const std::shared_ptr<C2BlockPool>& pool) {
    HostDecoder::Picture pic;
    while (mHost.picture(&pic)) {
        if (!outputPicture(pic, work, pool)) return;
    }
}

void C2BaconAv1Dec::process(const std::unique_ptr<C2Work>& work, const std::shared_ptr<C2BlockPool>& pool) {
    work->result = C2_OK;
    work->workletsProcessed = 0u;
    work->worklets.front()->output.configUpdate.clear();
    work->worklets.front()->output.flags = work->input.flags;
    if (mSignalledError || mSignalledOutputEos) {
        work->result = C2_BAD_VALUE;
        return;
    }
    size_t inSize = 0;
    C2ReadView view = mDummyReadView;
    if (!work->input.buffers.empty()) {
        view = work->input.buffers[0]->data().linearBlocks().front().map().get();
        inSize = view.capacity();
        if (inSize && view.error()) {
            ALOGE("map of the input: %d", view.error());
            work->result = C2_CORRUPTED;
            return;
        }
    }
    const bool eos = (work->input.flags & C2FrameData::FLAG_END_OF_STREAM) != 0;
    // The codec config (av1C) is not for the host: the sequence header is
    // in the temporal units too.
    if (work->input.flags & C2FrameData::FLAG_CODEC_CONFIG) {
        fillEmptyWork(work);
        return;
    }
    if (inSize) {
        if (!mHost.open(mWidth, mHeight) ||
            !mHost.decode(view.data(), inSize, work->input.ordinal.frameIndex.peeku())) {
            ALOGE("the host did not take a temporal unit of %zu bytes", inSize);
            mSignalledError = true;
            work->result = C2_CORRUPTED;
            work->workletsProcessed = 1u;
            return;
        }
    }
    outputPictures(work, pool);
    if (eos) {
        drainInternal(DRAIN_COMPONENT_WITH_EOS, pool, work);
        mSignalledOutputEos = true;
    } else if (!inSize) {
        fillEmptyWork(work);
    }
}

c2_status_t C2BaconAv1Dec::drainInternal(uint32_t drainMode, const std::shared_ptr<C2BlockPool>& pool,
                                         const std::unique_ptr<C2Work>& work) {
    if (drainMode == NO_DRAIN) return C2_OK;
    if (drainMode == DRAIN_CHAIN) return C2_OMITTED;
    mHost.flush();
    outputPictures(work, pool);
    if (drainMode == DRAIN_COMPONENT_WITH_EOS && work && work->workletsProcessed == 0u) {
        fillEmptyWork(work);
    }
    return C2_OK;
}

c2_status_t C2BaconAv1Dec::drain(uint32_t drainMode, const std::shared_ptr<C2BlockPool>& pool) {
    return drainInternal(drainMode, pool, nullptr);
}

namespace {

class Factory : public C2ComponentFactory {
  public:
    explicit Factory(std::shared_ptr<C2ReflectorHelper> helper) : mHelper(std::move(helper)) {}

    c2_status_t createComponent(c2_node_id_t id, std::shared_ptr<C2Component>* const component,
                                std::function<void(C2Component*)> deleter) override {
        *component = std::shared_ptr<C2Component>(
                new C2BaconAv1Dec(kBaconAv1DecName, id,
                                  std::make_shared<C2BaconAv1Dec::IntfImpl>(mHelper)),
                deleter);
        return C2_OK;
    }

    c2_status_t createInterface(c2_node_id_t id,
                                std::shared_ptr<C2ComponentInterface>* const interface,
                                std::function<void(C2ComponentInterface*)> deleter) override {
        *interface = std::shared_ptr<C2ComponentInterface>(
                new SimpleInterface<C2BaconAv1Dec::IntfImpl>(
                        kBaconAv1DecName, id, std::make_shared<C2BaconAv1Dec::IntfImpl>(mHelper)),
                deleter);
        return C2_OK;
    }

  private:
    std::shared_ptr<C2ReflectorHelper> mHelper;
};

}  // namespace

C2ComponentFactory* CreateBaconAv1DecFactory(std::shared_ptr<C2ReflectorHelper> helper) {
    return new Factory(std::move(helper));
}

}  // namespace android

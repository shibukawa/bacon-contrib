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

c2_status_t C2BaconAv1Dec::onInit() { return C2_OK; }

c2_status_t C2BaconAv1Dec::onStop() { return C2_OK; }

void C2BaconAv1Dec::onReset() {}

void C2BaconAv1Dec::onRelease() {}

c2_status_t C2BaconAv1Dec::onFlush_sm() { return C2_OK; }

void C2BaconAv1Dec::process(const std::unique_ptr<C2Work>& work, const std::shared_ptr<C2BlockPool>&) {
    // Decoding on the host comes next: no pictures yet.
    ALOGW("no decoding yet");
    work->result = C2_OMITTED;
    work->workletsProcessed = 1u;
}

c2_status_t C2BaconAv1Dec::drain(uint32_t, const std::shared_ptr<C2BlockPool>&) { return C2_OK; }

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

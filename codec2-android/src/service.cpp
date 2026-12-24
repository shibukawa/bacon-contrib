// Copyright 2026 bacon's authors. Apache-2.0.
//
// android.hardware.media.c2@1.2-service-bacon: bacon's Codec2 HAL, as
// IComponentStore/default1 (the framework takes default[0-9]*), with the
// codecs that bacon runs on the host's hardware: those that bacon names in
// ro.boot.bacon.codecs (androidboot.bacon.codecs, what the host has: avcdec,
// hevcdec, av1dec, avcenc, hevcenc; "none"), all of them when it is not set. It follows AOSP's
// sample vendor service (frameworks/av/media/codec2/hal/services/vendor.cpp,
// Apache-2.0).

#define LOG_TAG "android.hardware.media.c2@1.2-service-bacon"

#include <C2Component.h>
#include <C2Config.h>
#include <codec2/hidl/1.2/ComponentStore.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>
#include <util/C2InterfaceHelper.h>

#include <sys/system_properties.h>

#include <map>
#include <set>
#include <sstream>
#include <string.h>
#include <memory>

#include "C2BaconDec.h"
#include "C2BaconEnc.h"

namespace {

using namespace android;

// The store of bacon's components.
class Store : public C2ComponentStore {
  public:
    Store() : mReflector(std::make_shared<C2ReflectorHelper>()), mInterface(mReflector) {
        std::set<std::string> host = HostCodecs();
        auto has = [&](const char* name) { return host.empty() || host.count(name) > 0; };
        if (has("avcdec")) add(CreateBaconDecFactory(AvcDecoderSpec(), mReflector));
        if (has("hevcdec")) add(CreateBaconDecFactory(HevcDecoderSpec(), mReflector));
        if (has("av1dec")) add(CreateBaconDecFactory(Av1DecoderSpec(), mReflector));
        if (has("avcenc")) add(CreateBaconEncFactory(AvcEncoderSpec(), mReflector));
        if (has("hevcenc")) add(CreateBaconEncFactory(HevcEncoderSpec(), mReflector));
        std::string names;
        for (auto& [name, f] : mFactories) names += (names.empty() ? "" : ", ") + name;
        ALOGI("components: %s", names.empty() ? "none (the host has no codec)" : names.c_str());
    }

    // HostCodecs are the names in ro.boot.bacon.codecs; none when it is not
    // set (a bacon before it, which had them all).
    static std::set<std::string> HostCodecs() {
        char value[PROP_VALUE_MAX] = "";
        __system_property_get("ro.boot.bacon.codecs", value);
        std::set<std::string> out;
        std::stringstream ss(value);
        for (std::string name; std::getline(ss, name, ',');) {
            if (!name.empty()) out.insert(name);
        }
        return out;  // "none" matches no component
    }

    C2String getName() const override { return "bacon"; }

    c2_status_t createComponent(C2String name,
                                std::shared_ptr<C2Component>* const component) override {
        auto it = mFactories.find(name);
        if (it == mFactories.end()) return C2_NOT_FOUND;
        return it->second.factory->createComponent(mNextId++, component);
    }

    c2_status_t createInterface(C2String name,
                                std::shared_ptr<C2ComponentInterface>* const interface) override {
        auto it = mFactories.find(name);
        if (it == mFactories.end()) return C2_NOT_FOUND;
        return it->second.factory->createInterface(mNextId++, interface);
    }

    std::vector<std::shared_ptr<const C2Component::Traits>> listComponents() override {
        std::vector<std::shared_ptr<const C2Component::Traits>> l;
        for (auto& [name, f] : mFactories) l.push_back(f.traits);
        return l;
    }

    c2_status_t copyBuffer(std::shared_ptr<C2GraphicBuffer>, std::shared_ptr<C2GraphicBuffer>) override {
        return C2_OMITTED;
    }

    c2_status_t query_sm(const std::vector<C2Param*>& stackParams,
                         const std::vector<C2Param::Index>& heapParamIndices,
                         std::vector<std::unique_ptr<C2Param>>* const heapParams) const override {
        return mInterface.query(stackParams, heapParamIndices, C2_MAY_BLOCK, heapParams);
    }

    c2_status_t config_sm(const std::vector<C2Param*>& params,
                          std::vector<std::unique_ptr<C2SettingResult>>* const failures) override {
        return mInterface.config(params, C2_MAY_BLOCK, failures);
    }

    std::shared_ptr<C2ParamReflector> getParamReflector() const override { return mReflector; }

    c2_status_t querySupportedParams_nb(
            std::vector<std::shared_ptr<C2ParamDescriptor>>* const params) const override {
        return mInterface.querySupportedParams(params);
    }

    c2_status_t querySupportedValues_sm(std::vector<C2FieldSupportedValuesQuery>& fields) const override {
        return mInterface.querySupportedValues(fields, C2_MAY_BLOCK);
    }

  private:
    struct Entry {
        std::unique_ptr<C2ComponentFactory> factory;
        std::shared_ptr<C2Component::Traits> traits;
    };

    // add lists a component by what its interface says of it.
    void add(C2ComponentFactory* f) {
        std::shared_ptr<C2ComponentInterface> intf;
        if (f->createInterface(0, &intf) != C2_OK) {
            ALOGE("a component without an interface");
            delete f;
            return;
        }
        auto traits = std::make_shared<C2Component::Traits>();
        traits->name = intf->getName();
        C2ComponentDomainSetting domain;
        C2ComponentKindSetting kind;
        std::vector<std::unique_ptr<C2Param>> heap;
        // A decoder's media type is that of its input, an encoder's that of
        // its output.
        intf->query_vb({&domain, &kind}, {C2PortMediaTypeSetting::input::PARAM_TYPE, C2PortMediaTypeSetting::output::PARAM_TYPE},
                       C2_MAY_BLOCK, &heap);
        traits->domain = domain.value;
        traits->kind = kind.value;
        traits->rank = 0x100;  // before the software ones (0x200)
        traits->owner = "bacon";
        for (auto& p : heap) {
            const bool in = p->index() == C2PortMediaTypeSetting::input::PARAM_TYPE;
            if (in == (kind.value == C2Component::KIND_DECODER)) {
                traits->mediaType = static_cast<C2PortMediaTypeSetting*>(p.get())->m.value;
            }
        }
        ALOGI("component %s (%s)", traits->name.c_str(), traits->mediaType.c_str());
        mFactories[traits->name] = Entry{std::unique_ptr<C2ComponentFactory>(f), traits};
    }

    // The store's own parameters: the heaps of linear blocks (an encoder's
    // output), which the platform's allocators map usages to by them, as
    // AOSP's sample store has them (the system heap).
    class Interface : public C2InterfaceHelper {
      public:
        explicit Interface(const std::shared_ptr<C2ReflectorHelper>& helper) : C2InterfaceHelper(helper) {
            setDerivedInstance(this);
            addParameter(DefineParam(mIonUsageInfo, "ion-usage")
                                 .withDefault(new C2StoreIonUsageInfo())
                                 .withFields({C2F(mIonUsageInfo, usage)
                                                      .flags({C2MemoryUsage::CPU_READ | C2MemoryUsage::CPU_WRITE}),
                                              C2F(mIonUsageInfo, capacity).inRange(0, UINT32_MAX, 1024),
                                              C2F(mIonUsageInfo, heapMask).any(),
                                              C2F(mIonUsageInfo, allocFlags).flags({}),
                                              C2F(mIonUsageInfo, minAlignment).equalTo(0)})
                                 .withSetter(SetIonUsage)
                                 .build());
            addParameter(DefineParam(mDmaBufUsageInfo, "dmabuf-usage")
                                 .withDefault(C2StoreDmaBufUsageInfo::AllocShared(64, 0, 0))
                                 .withFields({C2F(mDmaBufUsageInfo, m.usage)
                                                      .flags({C2MemoryUsage::CPU_READ | C2MemoryUsage::CPU_WRITE}),
                                              C2F(mDmaBufUsageInfo, m.capacity).inRange(0, UINT32_MAX, 1024),
                                              C2F(mDmaBufUsageInfo, m.heapName).any(),
                                              C2F(mDmaBufUsageInfo, m.allocFlags).flags({})})
                                 .withSetter(SetDmaBufUsage)
                                 .build());
        }

      private:
        static C2R SetIonUsage(bool, C2P<C2StoreIonUsageInfo>& me) {
            me.set().heapMask = ~0;
            me.set().allocFlags = 0;
            me.set().minAlignment = 0;
            return C2R::Ok();
        }

        static C2R SetDmaBufUsage(bool, C2P<C2StoreDmaBufUsageInfo>& me) {
            strncpy(me.set().m.heapName, "system", me.v.flexCount());
            me.set().m.allocFlags = 0;
            return C2R::Ok();
        }

        std::shared_ptr<C2StoreIonUsageInfo> mIonUsageInfo;
        std::shared_ptr<C2StoreDmaBufUsageInfo> mDmaBufUsageInfo;
    };

    std::shared_ptr<C2ReflectorHelper> mReflector;
    Interface mInterface;
    std::map<C2String, Entry> mFactories;
    c2_node_id_t mNextId = 1;
};

}  // namespace

int main(int /* argc */, char** /* argv */) {
    using namespace ::android;
    ALOGI("starting");
    hardware::configureRpcThreadpool(8, true /* callerWillJoin */);

    sp<hardware::media::c2::V1_2::IComponentStore> store =
            new hardware::media::c2::V1_2::utils::ComponentStore(std::make_shared<Store>());
    if (store == nullptr) {
        ALOGE("cannot create the store");
    } else if (store->registerAsService("default1") != OK) {
        ALOGE("cannot register IComponentStore/default1");
    } else {
        ALOGI("IComponentStore/default1 registered");
    }
    hardware::joinRpcThreadpool();
    return 0;
}

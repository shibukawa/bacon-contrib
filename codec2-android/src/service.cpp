// Copyright 2026 bacon's authors. Apache-2.0.
//
// android.hardware.media.c2@1.2-service-bacon: bacon's Codec2 HAL, as
// IComponentStore/default1 (the framework takes default[0-9]*), with the
// components whose pictures bacon decodes on the host. It follows AOSP's
// sample vendor service (frameworks/av/media/codec2/hal/services/vendor.cpp,
// Apache-2.0).

#define LOG_TAG "android.hardware.media.c2@1.2-service-bacon"

#include <C2Component.h>
#include <C2Config.h>
#include <codec2/hidl/1.2/ComponentStore.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>
#include <util/C2InterfaceHelper.h>

#include <map>
#include <memory>

#include "C2BaconDec.h"

namespace {

using namespace android;

// The store of bacon's components.
class Store : public C2ComponentStore {
  public:
    Store() : mReflector(std::make_shared<C2ReflectorHelper>()), mInterface(mReflector) {
        add(CreateBaconDecFactory(AvcDecoderSpec(), mReflector));
        add(CreateBaconDecFactory(HevcDecoderSpec(), mReflector));
        add(CreateBaconDecFactory(Av1DecoderSpec(), mReflector));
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
        intf->query_vb({&domain, &kind}, {C2PortMediaTypeSetting::input::PARAM_TYPE}, C2_MAY_BLOCK, &heap);
        traits->domain = domain.value;
        traits->kind = kind.value;
        traits->rank = 0x100;  // before the software ones (0x200)
        traits->owner = "bacon";
        if (!heap.empty()) {
            traits->mediaType = static_cast<C2PortMediaTypeSetting::input*>(heap[0].get())->m.value;
        }
        ALOGI("component %s (%s)", traits->name.c_str(), traits->mediaType.c_str());
        mFactories[traits->name] = Entry{std::unique_ptr<C2ComponentFactory>(f), traits};
    }

    // The store's own parameters: none of note.
    class Interface : public C2InterfaceHelper {
      public:
        explicit Interface(const std::shared_ptr<C2ReflectorHelper>& helper) : C2InterfaceHelper(helper) {
            setDerivedInstance(this);
        }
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

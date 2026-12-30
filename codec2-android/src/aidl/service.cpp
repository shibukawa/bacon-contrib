// Copyright 2026 bacon's authors. Apache-2.0.
//
// android.hardware.media.c2-service-bacon: bacon's Codec2 HAL for Android 17
// (AIDL, android.hardware.media.c2 V2), as IComponentStore/default1 beside
// the emulator's IComponentStore/default (the framework takes every instance
// that the VINTF manifests declare), with the components of Store. It
// follows AOSP's sample vendor service
// (frameworks/av/media/codec2/hal/services/vendor.cpp, Apache-2.0).

#define LOG_TAG "android.hardware.media.c2-service-bacon"

#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <codec2/aidl/ComponentStore.h>

#include <string>

#include "Store.h"

int main(int /* argc */, char** /* argv */) {
    using namespace ::aidl::android::hardware::media::c2;
    ALOGI("starting");
    ABinderProcess_setThreadPoolMaxThreadCount(8);
    ABinderProcess_startThreadPool();

    const std::string instance = std::string(IComponentStore::descriptor) + "/default1";
    std::shared_ptr<IComponentStore> store =
            ::ndk::SharedRefBase::make<utils::ComponentStore>(std::make_shared<Store>());
    if (store == nullptr) {
        ALOGE("cannot create the store");
    } else if (AServiceManager_addService(store->asBinder().get(), instance.c_str()) != EX_NONE) {
        ALOGE("cannot register %s", instance.c_str());
    } else {
        ALOGI("%s registered", instance.c_str());
    }
    ABinderProcess_joinThreadPool();
    return 0;
}

// Copyright 2026 bacon's authors. Apache-2.0.
//
// android.hardware.media.c2@1.2-service-bacon: bacon's Codec2 HAL for
// Android 14 (HIDL), as IComponentStore/default1 (the framework takes
// default[0-9]*), with the components of Store. It follows AOSP's sample
// vendor service (frameworks/av/media/codec2/hal/services/vendor.cpp,
// Apache-2.0).

#define LOG_TAG "android.hardware.media.c2@1.2-service-bacon"

#include <codec2/hidl/1.2/ComponentStore.h>
#include <hidl/HidlTransportSupport.h>

#include "Store.h"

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

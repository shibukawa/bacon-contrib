// c2.bacon.av1.decoder: an AV1 decoder of Codec2 whose pictures bacon
// decodes on the host's hardware (VideoToolbox on macOS, through
// hwmediacodec), reached through /dev/goldfish_address_space.
#pragma once

#include <SimpleC2Component.h>
#include <SimpleC2Interface.h>
#include <C2ComponentFactory.h>
#include <util/C2InterfaceHelper.h>

namespace android {

constexpr char kBaconAv1DecName[] = "c2.bacon.av1.decoder";

class C2BaconAv1Dec : public SimpleC2Component {
  public:
    class IntfImpl;
    C2BaconAv1Dec(const char* name, c2_node_id_t id, const std::shared_ptr<IntfImpl>& intfImpl);
    ~C2BaconAv1Dec() override;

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
    std::shared_ptr<IntfImpl> mIntf;
};

// The factory of the component, whose parameters helper describes (the
// store's reflector).
C2ComponentFactory* CreateBaconAv1DecFactory(std::shared_ptr<C2ReflectorHelper> helper);

}  // namespace android

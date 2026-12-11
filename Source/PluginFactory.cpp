#include "ShivakMax.h"
#include "pluginterfaces/plugglobals.h"
#include "public.sdk/source/common/pluginfoundation/ipluginfactory.h"
#include "pluginterfaces/vst/ivstcomponents.h"
#include "base/source/modularcomponent.h"

#include <array>

using namespace Steinberg;

// Plugin UUIDs (you need to generate your own for release!)
static const FUID kShivakMaxUUID[4] = {0xA33B4A12, 0x9C7E6D34, 0xB09F2AD5, 0x8E1C6F9B};
static const FUID kShivakMaxControllerUUID[4] = {0xB97C5D23, 0x4A8F1B67, 0xC20E9AF4, 0x7D3C8AA1};

// Plugin class IDs
static const FUID kShivakMaxComponentUUID[4] = {0x4A3D8E2F, 0x6B1C5A9E, 0x8D3F2B7C, 0x1E5A9D4F};

//-------------------------------------------------------------------------------------------------------
class ShivakMaxFactory : public publicsdk::PluginFactoryBase<kShivakMaxComponentUUID> {
public:
    ShivakMaxFactory() : PluginFactoryBase<kShivakMaxComponentUUID>(kShivakMaxComponentUUID, kShivakMaxControllerUUID) {}

    uint32 getPluginCount() override { return 1; }

    tresult getPluginInfo(atkins::PluginInfo* info, uint32 index) override {
        if (index >= 1) return kInvalidArgument;

        info->id = 0;
        info->isWritable = true;
        info->category = Vst::kInstrument;
        info->name = "SHIVAKMAX";
        info->vendor = "Voice to MIDI";
        info->version = Vst::PLUGIN_VERSION(0, 1, 0, 0);
        info->sdkVersion = Vst::kVstSdkVersion;
        info->flags = Vst::kAudioEffect | Vst::kPluginIsSynth | Vst::kPluginCanSendMidi | Vst::kPluginCanReceiveMidi;

        info->numInputs = 1;
        info->numOutputs = 1;
        info->inputChannels = 1;
        info->outputChannels = 1;

        return kResultOk;
    }

    Vst::IComponent* createComponent() override {
        return new ShivakMax();
    }

    Vst::IController* createController() override {
        return nullptr;
    }
};

//-------------------------------------------------------------------------------------------------------
static ShivakMaxFactory factory;

extern "C" {
#if WINDOWS
__declspec(dllexport) Steinberg::FUnknown* PLUGIN_ENTRY(Steinberg::FUID cid) {
    if (cid == kShivakMaxUUID || cid == Steinberg::FUID()) {
        return &factory;
    }
    return nullptr;
}
#elif MAC
__attribute__((visibility("default"))) Steinberg::FUnknown* PLUGIN_ENTRY(Steinberg::FUID cid) {
    if (cid == kShivakMaxUUID || cid == Steinberg::FUID()) {
        return &factory;
    }
    return nullptr;
}
#endif
}
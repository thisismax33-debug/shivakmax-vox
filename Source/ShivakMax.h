#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstcomponents.h"

#include <atomic>
#include <vector>

#include "PitchDetector.h"
#include "MIDIGenerator.h"

class ShivakMax : public Steinberg::Vst::AudioEffect {
public:
    ShivakMax();
    virtual ~ShivakMax();

    tresult PLUGIN_API initialize(FUnknown* context) override;
    tresult PLUGIN_API terminate() override;
    tresult PLUGIN_API setComponentState(IBStream* state) override;
    tresult PLUGIN_API setState(IBStream* state) override;
    tresult PLUGIN_API getState(IBStream* state) override;

    int32 PLUGIN_API getNumVoices() override;

    tresult PLUGIN_API setupProcessing(Steinberg::Vst::ProcessData& data) override;
    tresult PLUGIN_API setProcessing(bool active) override;

    tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) override;

private:
    // Parameters
    std::atomic<int> fSource;         // 0=voice, 1=instrument
    std::atomic<int> fKeyMode;        // 0=auto, 1=C, etc.
    std::atomic<int> fSnapMode;       // 0=off, 1=soft, 2=perfect
    std::atomic<int> fCatchLevel;     // 0=low, 1=mid, 2=high
    std::atomic<int> fTimingGrid;     // 0=off, 1=1/8, 2=1/16, 3=1/32
    std::atomic<double> fBpm;
    std::atomic<int> fTuneMode;       // 0=off, 1=auto
    std::atomic<double> fFineTune;    // cents
    std::atomic<int> fFeelMode;       // 0=natural, 1=tight
    std::atomic<int> fChordMode;      // 0=off, 1=major, etc.
    std::atomic<int> fOctShift;       // -1, 0, +1
    std::atomic<int> fAutoBPM;        // 0=manual, 1=auto detect BPM

    // Audio processing state
    std::vector<float> fAudioBuffer;
    double fSampleRate;
    double fDuration;
    size_t fBufferSize;

    // Processing flags
    std::atomic<bool> fProcessing;
    std::atomic<bool> fNeedProcess;

    // Pitch detection and MIDI generation
    PitchDetector fPitchDetector;
    MIDIGenerator fMidiGenerator;
    std::vector<Note> fNotes;
    std::vector<uint8_t> fMidiData;

    // MIDI output queue
    Steinberg::Vst::EventList fMidiEvents;

    // Helper methods
    void processAudio(const Steinberg::Vst::ProcessData& data);
    void generateMIDI();
    void sendMIDIEvents(Steinberg::Vst::ProcessData& data);
    void resetState();
    double getKeyRoot() const;
    void updateParameters();

    // Parameter IDs
    static constexpr Steinberg::Vst::ParamID kParamSource = 1000;
    static constexpr Steinberg::Vst::ParamID kParamKeyMode = 1001;
    static constexpr Steinberg::Vst::ParamID kParamKey = 1002;
    static constexpr Steinberg::Vst::ParamID kParamSnap = 1003;
    static constexpr Steinberg::Vst::ParamID kParamCatch = 1004;
    static constexpr Steinberg::Vst::ParamID kParamGrid = 1005;
    static constexpr Steinberg::Vst::ParamID kParamBpm = 1006;
    static constexpr Steinberg::Vst::ParamID kParamTune = 1007;
    static constexpr Steinberg::Vst::ParamID kParamFine = 1008;
    static constexpr Steinberg::Vst::ParamID kParamFeel = 1009;
    static constexpr Steinberg::Vst::ParamID kParamChord = 1010;
    static constexpr Steinberg::Vst::ParamID kParamOct = 1011;
    static constexpr Steinberg::Vst::ParamID kParamAutoBPM = 1012;

    // Disable copy
    ShivakMax(const ShivakMax&) = delete;
    ShivakMax& operator=(const ShivakMax&) = delete;
};
#include "ShivakMax.h"
#include "pluginterfaces/vst/ivstparameters.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "public.sdk/source/common/vstaudiodeviceclass.h"
#include "base/public/sdkstrings.h"

#include <cmath>
#include <algorithm>
#include <cstring>

using namespace Steinberg::Vst;

// Constants
#define MODULE_NAME "SHIVAKMAX"

//---------------------------------------------------------------------------
class ShivakMaxController : public AudioEffect {
public:
    tresult PLUGIN_API initialize(FUnknown* context) override;
    int32 PLUGIN_API getRoutingInfo(Vst::Component routings[2]) override;
    tresult PLUGIN_API setState(IBStream* state) override;
    tresult PLUGIN_API getState(IBStream* state) override;
};

//---------------------------------------------------------------------------
class ShivakMaxAudioEffect : public AudioEffect {
public:
    ShivakMaxAudioEffect();
    ~ShivakMaxAudioEffect();

    tresult PLUGIN_API initialize(FUnknown* context) override;
    tresult PLUGIN_API terminate() override;
    tresult PLUGIN_API setComponentState(IBStream* state) override;

    int32 PLUGIN_API getNumVoices() override { return 1; }

    tresult PLUGIN_API setupProcessing(ProcessData& data) override;
    tresult PLUGIN_API setProcessing(bool active) override;

    tresult PLUGIN_API process(ProcessData& data) override;

private:
    // Parameters
    int32 fSource;
    int32 fKeyMode;
    int32 fKey;
    int32 fSnap;
    int32 fCatch;
    int32 fGrid;
    double fBpm;
    int32 fTune;
    double fFine;
    int32 fFeel;
    int32 fChord;
    int32 fOct;
    int32 fAutoBPM;

    // Processing state
    std::vector<float> fAudioBuffer;
    double fSampleRate;
    std::vector<AudioSampleFloat> fInputBuffer;
    std::vector<AudioSampleFloat> fOutputBuffer;

    // Processing flags
    bool fProcessing;
    bool fNeedProcess;

    // MIDI generation
    std::vector<Note> fNotes;
    std::vector<uint8_t> fMidiData;

    // Helper
    void resetState();
    double getKeyRoot() const;
    void processAudio(ProcessData& data);
    void generateMIDI(ProcessData& data);
    void sendMIDIEvents(ProcessData& data);

    enum {
        kSourceParamIndex = 0,
        kKeyModeParamIndex,
        kKeyParamIndex,
        kSnapParamIndex,
        kCatchParamIndex,
        kGridParamIndex,
        kBpmParamIndex,
        kTuneParamIndex,
        kFineParamIndex,
        kFeelParamIndex,
        kChordParamIndex,
        kOctParamIndex
    };

    static constexpr ParamID kParamSource = 1000;
    static constexpr ParamID kParamKeyMode = 1001;
    static constexpr ParamID kParamKey = 1002;
    static constexpr ParamID kParamSnap = 1003;
    static constexpr ParamID kParamCatch = 1004;
    static constexpr ParamID kParamGrid = 1005;
    static constexpr ParamID kParamBpm = 1006;
    static constexpr ParamID kParamTune = 1007;
    static constexpr ParamID kParamFine = 1008;
    static constexpr ParamID kParamFeel = 1009;
    static constexpr ParamID kParamChord = 1010;
    static constexpr ParamID kParamOct = 1011;
    static constexpr ParamID kParamAutoBPM = 1012;
};

//---------------------------------------------------------------------------
const FUID kShivakMaxUUID[4] = {0xA33B4A12, 0x9C7E6D34, 0xB09F2AD5, 0x8E1C6F9B};
const FUID kShivakMaxControllerUUID[4] = {0xB97C5D23, 0x4A8F1B67, 0xC20E9AF4, 0x7D3C8AA1};

//-----------------------------------------------------------------------
tresult PLUGIN_API ShivakMaxController::initialize(FUnknown* context) {
    tresult result = AudioEffect::initialize(context);
    if (result != kResultOk) return result;

    addPort(PortInfo::kAudio, "Input", PortInfo::kCanOperate);
    addPort(PortInfo::kAudio, "Output", PortInfo::kCanOperate);

    return kResultOk;
}

//---------------------------------------------------------------------------
tresult PLUGIN_API ShivakMaxController::setState(IBStream* state) {
    return kResultOk;
}

//---------------------------------------------------------------------------
tresult PLUGIN_API ShivakMaxController::getState(IBStream* state) {
    return kResultOk;
}

//---------------------------------------------------------------------------
// ShivakMax Implementation
//---------------------------------------------------------------------------
ShivakMax::ShivakMax()
    : fSource(0), fKeyMode(0), fKey(0), fSnap(0), fCatch(1), fGrid(0),
      fBpm(90.0), fTune(0), fFine(0.0), fFeel(0), fChord(0), fOct(0), fAutoBPM(0),
      fProcessing(false), fNeedProcess(true), fSampleRate(44100.0), fDuration(0) {
    setUniqueID(kShivakMaxUUID);
}

ShivakMax::~ShivakMax() {}

tresult PLUGIN_API ShivakMax::initialize(FUnknown* context) {
    tresult result = AudioEffect::initialize(context);
    if (result != kResultOk) return result;

    // Set bus arrangements
    kAudioBus * audioBuses = new kAudioBus();
    audioBuses->setChannelConfig(1, 1, 0, 1);  // Mono input
    addInputBus(audioBuses);

    kAudioBus * outBuses = new kAudioBus();
    outBuses->setChannelConfig(1, 1, 0, 1);  // Mono output
    addOutputBus(outBuses);

    // Add parameters
    // Source: Voice or Instrument
    StateVar * varSource = new StateVar("Source", "What you are feeding in.", 0.0, 0.0, 1.0);
    varSource->setLabel("voice,instrument");
    varSource->setSymbolicPKid(String("Source").toUTF8(), kParamSource);
    addParameter(varSource);
    fSourceParam = varSource;

    // Key mode: Auto or manual selection
    StateVar * varKeyMode = new StateVar("Key", "Auto finds the key from your take. Or pick one.", 0.0, 0.0, 1.0);
    varKeyMode->setLabel("auto,manual");
    varKeyMode->setSymbolicPKid(String("Key").toUTF8(), kParamKeyMode);
    addParameter(varKeyMode);

    // Key selection (shown when not auto)
    const char* keys[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B",
                          "C maj", "C# maj", "D maj", "D# maj", "E maj", "F maj", "F# maj", "G maj", "G# maj", "A maj", "A# maj", "B maj",
                          "C min", "C# min", "D min", "D# min", "E min", "F min", "F# min", "G min", "G# min", "A min", "A# min", "B min"};
    StateVar * varKey = new StateVar("Key", "", 0.0, 0.0, 1.0);
    varKey->setLabels(keys, 36);
    varKey->setSymbolicPKid(String("KeySel").toUTF8(), kParamKey);
    addParameter(varKey);
    fKeyParam = varKey;

    // Note snap
    const char* snapLabels[] = {"off", "soft", "perfect"};
    StateVar * varSnap = new StateVar("Note snap", "Off keeps every semitone. Soft fixes clearly off-key notes. Perfect puts every note in the key.", 0.0, 0.0, 2.0);
    varSnap->setLabels(snapLabels, 3);
    varSnap->setSymbolicPKid(String("Snap").toUTF8(), kParamSnap);
    addParameter(varSnap);
    fSnapParam = varSnap;

    // Catch every note
    const char* catchLabels[] = {"low", "mid", "high"};
    StateVar * varCatch = new StateVar("Catch every note", "Low keeps the main notes. High also picks up small ones.", 1.0, 0.0, 2.0);
    varCatch->setLabels(catchLabels, 3);
    varCatch->setSymbolicPKid(String("Catch").toUTF8(), kParamCatch);
    addParameter(varCatch);
    fCatchParam = varCatch;

    // Timing grid
    const char* gridLabels[] = {"off", "1/8", "1/16", "1/32"};
    StateVar * varGrid = new StateVar("Timing grid", "Lines notes up with the beat at the tempo below.", 0.0, 0.0, 3.0);
    varGrid->setLabels(gridLabels, 4);
    varGrid->setSymbolicPKid(String("Grid").toUTF8(), kParamGrid);
    addParameter(varGrid);
    fGridParam = varGrid;

    // Tempo
    StateVar * varBpm = new StateVar("Tempo", "Set this to your project tempo. Used by the timing grid.", 90.0, 40.0, 240.0);
    varBpm->setUnitSymbol(String("BPM").toUTF8());
    varBpm->setSymbolicPKid(String("Bpm").toUTF8(), kParamBpm);
    addParameter(varBpm);
    fBpmParam = varBpm;

    // Auto BPM
    const char* autoBpmLabels[] = {"off", "on"};
    StateVar * varAutoBPM = new StateVar("Auto BPM", "Detect tempo automatically from audio", 0.0, 0.0, 1.0);
    varAutoBPM->setLabels(autoBpmLabels, 2);
    varAutoBPM->setSymbolicPKid(String("AutoBpm").toUTF8(), kParamAutoBPM);
    addParameter(varAutoBPM);
    fAutoBPMParam = varAutoBPM;

    // Tuning
    StateVar * varTune = new StateVar("Tuning", "Auto fixes a voice that is a little sharp or flat overall.", 0.0, 0.0, 1.0);
    varTune->setLabel("off,auto");
    varTune->setSymbolicPKid(String("Tune").toUTF8(), kParamTune);
    addParameter(varTune);
    fTuneParam = varTune;

    // Fine tune
    StateVar * varFine = new StateVar("Fine tune", "Shift all notes a little sharper or flatter. 100 cents is one note.", 0.0, -50.0, 50.0);
    varFine->setUnitSymbol(String("cents").toUTF8());
    varFine->setSymbolicPKid(String("Fine").toUTF8(), kParamFine);
    addParameter(varFine);
    fFineParam = varFine;

    // Feel
    const char* feelLabels[] = {"natural", "tight"};
    StateVar * varFeel = new StateVar("Feel", "Natural keeps your loudness and pitch slides. Tight makes plain notes.", 0.0, 0.0, 1.0);
    varFeel->setLabels(feelLabels, 2);
    varFeel->setSymbolicPKid(String("Feel").toUTF8(), kParamFeel);
    addParameter(varFeel);
    fFeelParam = varFeel;

    // Chord
    const char* chordLabels[] = {"off", "major", "minor", "7th", "maj7", "min7", "sus2", "sus4", "dim", "aug", "add9", "six", "power"};
    StateVar * varChord = new StateVar("Chord", "Turns each note into a full chord.", 0.0, 0.0, 12.0);
    varChord->setLabels(chordLabels, 13);
    varChord->setSymbolicPKid(String("Chord").toUTF8(), kParamChord);
    addParameter(varChord);
    fChordParam = varChord;

    // Octave shift
    const char* octLabels[] = {"-1", "0", "+1"};
    StateVar * varOct = new StateVar("Octave", "Shift all notes up or down.", 0.0, 0.0, 2.0);
    varOct->setLabels(octLabels, 3);
    varOct->setSymbolicPKid(String("Oct").toUTF8(), kParamOct);
    addParameter(varOct);
    fOctParam = varOct;

    // Allocate buffers
    fAudioBuffer.resize(16384);
    return kResultOk;
}

tresult PLUGIN_API ShivakMax::terminate() {
    return AudioEffect::terminate();
}

tresult PLUGIN_API ShivakMax::setComponentState(IBStream* state) {
    if (!state) return kInvalidArgument;

    int32 version = 1;
    state->readPlain(version);

    // Read parameters
    int32 paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fSource = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fKeyMode = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fKey = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fSnap = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fCatch = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fGrid = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fBpm = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fAutoBPM = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fTune = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fFine = static_cast<double>(paramValue);
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fFeel = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fChord = paramValue;
    if (state->read(0, &paramValue, sizeof(int32)) == kResultOk) fOct = paramValue;

    return kResultOk;
}

tresult PLUGIN_API ShivakMax::setupProcessing(ProcessData& data) {
    if (data.numSamples > 0) {
        fSampleRate = data.sampleRate;
    }
    return kResultOk;
}

tresult PLUGIN_API ShivakMax::setProcessing(bool active) {
    fProcessing = active;
    return kResultOk;
}

tresult PLUGIN_API ShivakMax::process(ProcessData& data) {
    // Initialize MIDI event list
    fMidiEvents.clear();

    // Process audio input
    if (data.numInputs > 0 && data.inputs[0].channelBuffers32) {
        processAudio(data);
    }

    // Generate MIDI from processed notes
    generateMIDI();

    // Send MIDI events
    sendMIDIEvents(data);

    return kResultOk;
}

void ShivakMax::processAudio(ProcessData& data) {
    if (!data.inputs[0].channelBuffers32 || data.numSamples == 0) return;

    AudioSampleFloat* input = data.inputs[0].channelBuffers32[0];

    // Store audio data for later processing
    if (fAudioBuffer.size() < fDuration * fSampleRate + data.numSamples) {
        fAudioBuffer.resize(static_cast<size_t>(fDuration * fSampleRate) + data.numSamples);
    }

    // Copy input to buffer
    size_t offset = static_cast<size_t>(fDuration * fSampleRate);
    for (Steinberg::Vst::SampleCount i = 0; i < data.numSamples; i++) {
        fAudioBuffer[offset + i] = input[i];
    }

    fDuration += static_cast<double>(data.numSamples) / fSampleRate;
}

void ShivakMax::generateMIDI() {
    if (fAudioBuffer.empty() || fSampleRate <= 0) return;

    // Update BPM from auto-detection if enabled
    if (fAutoBPM.load() > 0) {
        std::vector<PitchFrame> frames = fPitchDetector.detect(
            fAudioBuffer.data(),
            fAudioBuffer.size(),
            fSampleRate
        );

        std::vector<Note> notes = fPitchDetector.segmentNotes(frames, fDuration);
        double detectedBPM = fMidiGenerator.detectBPM(notes);
        fBpm.store(detectedBPM);
        fNotes = notes;
    } else {
        fMidiGenerator.setTempo(fBpm.load());
    }
}

void ShivakMax::sendMIDIEvents(ProcessData& data) {
    if (fNotes.empty()) return;

    // Convert notes to MIDI events
    double ticksPerQuarter = 480.0;
    double tps = ticksPerQuarter * fBpm / 60.0;

    for (const auto& note : fNotes) {
        int64_t tick = static_cast<int64_t>(note.t * tps);
        int64_t endTick = static_cast<int64_t>((note.t + note.d) * tps);

        int midiChannel = 0;
        int noteNum = static_cast<int>(std::round(note.m)) + fOct * 12;
        noteNum = std::clamp(noteNum, 0, 127);

        // Note on
        if (tick >= 0) {
            Event ev;
            ev.type = Event::kNoteOnEvent;
            ev.bus = 0;
            ev.sampleOffset = static_cast<SampleCount>(tick);
            NoteOnEvent& noteOn = ev.noteOn;
            noteOn.noteId = 1;
            noteOn.channel = midiChannel;
            noteOn.pitch = static_cast<uint8>(noteNum);
            noteOn.velocity = static_cast<uint8>(std::clamp(note.vel, 0, 127));
            fMidiEvents.addEvent(ev);
        }

        // Note off
        if (endTick >= 0) {
            Event ev;
            ev.type = Event::kNoteOffEvent;
            ev.bus = 0;
            ev.sampleOffset = static_cast<SampleCount>(endTick);
            NoteOffEvent& noteOff = ev.noteOff;
            noteOff.noteId = 1;
            noteOff.channel = midiChannel;
            noteOff.pitch = static_cast<uint8>(noteNum);
            noteOff.velocity = 0;
            fMidiEvents.addEvent(ev);
        }
    }

    // Pass MIDI events to host
    if (data.numOutputs > 0 && data.outputs[0].numEvents <= 0) {
        data.outputs[0].events = &fMidiEvents;
    }
}

tresult PLUGIN_API ShivakMax::getState(IBStream* state) {
    if (!state) return kInvalidArgument;

    int32 version = 1;
    state->write(0, &version, sizeof(int32));

    state->write(0, &fSource, sizeof(int32));
    state->write(0, &fKeyMode, sizeof(int32));
    state->write(0, &fKey, sizeof(int32));
    state->write(0, &fSnap, sizeof(int32));
    state->write(0, &fCatch, sizeof(int32));
    state->write(0, &fGrid, sizeof(int32));
    state->write(0, &fBpm, sizeof(int32));
    state->write(0, &fAutoBPM, sizeof(int32));
    state->write(0, &fTune, sizeof(int32));
    state->write(0, &fFine, sizeof(int32));
    state->write(0, &fFeel, sizeof(int32));
    state->write(0, &fChord, sizeof(int32));
    state->write(0, &fOct, sizeof(int32));

    return kResultOk;
}
EOF
echo "ShivakMax.cpp created"
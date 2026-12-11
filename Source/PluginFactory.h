#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstevents.h"
#include "pluginterfaces/vst/ivstcomponents.h"

// Forward declarations
class VoiceToMidiController;

// Constants
#define MODULE_NAME "Voice to MIDI VST"

// UUIDs for the plugin class
static const FUID kVoiceToMidiUUID[4] = {0xA33B4A12, 0x9C7E6D34, 0xB09F2AD5, 0x8E1C6F9B};
static const FUID kVoiceToMidiControllerUUID[4] = {0xB97C5D23, 0x4A8F1B67, 0xC20E9AF4, 0x7D3C8AA1};

// Parameter IDs
enum {
    kParamSource = 0,
    kParamKeyMode,
    kParamKey,
    kParamSnap,
    kParamCatch,
    kParamGrid,
    kParamBpm,
    kParamTune,
    kParamFine,
    kParamFeel,
    kParamChord,
    kParamOct
};

// Parameter value ranges
enum {
    kValueVoice = 0,
    kValueInstrument = 1,
    kValueAuto = 0,
    kValueOff = 0,
    kValueSoft = 1,
    kValuePerfect = 2,
    kValueLow = 0,
    kValueMid = 1,
    kValueHigh = 2,
    kValueNatural = 0,
    kValueTight = 1
};

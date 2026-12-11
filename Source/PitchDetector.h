#pragma once

#include <vector>
#include <cmath>
#include <algorithm>
#include "Note.h"

// Constants
constexpr double PI = 3.14159265358979323846;
constexpr double TWO_PI = 6.28318530717958647692;
constexpr double LOG2 = 0.693147180559945309417;

struct PitchFrame {
    double pitch;  // MIDI pitch (69 = A4 = 440Hz)
    double amplitude;
    double time;
    bool valid;
};

class PitchDetector {
public:
    enum SourceType {
        VOICE,
        INSTRUMENT
    };

    struct DetectionParams {
        SourceType source = VOICE;
        bool autoKey = true;
        std::string keySignature; // "C", "C# maj", "D min", etc.
        int noteSnapMode = 0;  // 0=off, 1=soft, 2=perfect
        int catchLevel = 1;    // 0=low, 1=mid, 2=high
        int timingGrid = 0;    // 0=off, 1=1/8, 2=1/16, 3=1/32
        double bpm = 90.0;
        bool autoTune = false;
        double fineTune = 0.0; // cents
        int feelMode = 0;      // 0=natural, 1=tight
        int chordMode = 0;     // 0=off, 1=major, etc.
        int octaveShift = 0;
    };

    PitchDetector();
    
    std::vector<PitchFrame> detect(const float* audioData, size_t numSamples, double sampleRate);
    std::vector<Note> segmentNotes(const std::vector<PitchFrame>& frames, double duration);
    double detectKey(const std::vector<Note>& notes);
    
private:
    DetectionParams params;
    
    double mod12(double n) const;
    double autocorrelation(const float* buffer, size_t bufferSize, size_t lag) const;
    double fundamentalFrequency(const float* buffer, size_t bufferSize, double sampleRate) const;
};

#pragma once

#include <vector>
#include <algorithm>

struct Note {
    double t;           // Start time (seconds)
    double d;           // Duration (seconds)
    double m;           // MIDI pitch (can be fractional)
    int vel;            // Velocity 0-127
    std::vector<double> pts;  // Pitch bend points [time_offset, value]
    std::vector<int> ps;      // All pitch positions (for chords)
    int bendControl;      // MIDI controller value for bend

    Note() : t(0), d(0), m(0), vel(64), bendControl(0) {}
    Note(double time, double dur, double pitch, int velocity = 64)
        : t(time), d(dur), m(pitch), vel(velocity) {}
};

struct SegmentResult {
    std::vector<Note> notes;
    double maxAmplitude;
    double hopSec;
    double offSec;
};

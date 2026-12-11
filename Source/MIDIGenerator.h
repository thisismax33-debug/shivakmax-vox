#pragma once

#include <vector>
#include <cstdint>
#include <set>
#include "Note.h"

// Standard MIDI file event structure
struct MIDIEvent {
    double time;  // Time in seconds
    uint8_t status;
    uint8_t channel;
    uint8_t data1;
    uint8_t data2;
};

class MIDIGenerator {
public:
    enum VoiceMode {
        MODE_SYNTH = 0,
        MODE_GUITAR = 1,
        MODE_DRUMS = 2
    };

    struct ChordProfiles {
        static constexpr int Off[1] = {0};
        static constexpr int Major[3] = {0, 4, 7};
        static constexpr int Minor[3] = {0, 3, 7};
        static constexpr int Seven[4] = {0, 4, 7, 10};
        static constexpr int Maj7[4] = {0, 4, 7, 11};
        static constexpr int Min7[4] = {0, 3, 7, 10};
        static constexpr int Sus2[3] = {0, 2, 7};
        static constexpr int Sus4[3] = {0, 5, 7};
        static constexpr int Dim[3] = {0, 3, 6};
        static constexpr int Aug[3] = {0, 4, 8};
        static constexpr int Add9[5] = {0, 4, 7, 14, 21};
        static constexpr int Sixth[4] = {0, 4, 7, 9};
        static constexpr int Power[2] = {0, 7};
    };

    MIDIGenerator(double tempo = 120.0);
    
    void setTempo(double bpm);
    void setVoiceMode(VoiceMode mode);
    void setKeyRoot(int root);  // 0-11 for major, 12-23 for minor (root + 12 if minor)
    void setOctaveShift(int shift);  // -1, 0, +1
    void setNoteSnap(int mode);  // 0=off, 1=soft, 2=perfect
    void setAutoKey(bool autoKey);
    void setFineTune(double cents);  // -50 to 50
    
    // Automatic BPM detection
    double detectBPM(const std::vector<Note>& notes);
    void setAutoBPM(bool autoBPM);
    bool getAutoBPM() const { return fAutoBPM; }
    double getDetectedBPM() const { return fDetectedBPM; }
    
    std::vector<MIDIEvent> generateMIDI(const std::vector<Note>& notes, double duration);
    std::vector<uint8_t> createMIDIFile(const std::vector<MIDIEvent>& events);
    
private:
    double bpm;
    VoiceMode voiceMode;
    int keyRoot;
    int octaveShift;
    int noteSnapMode;
    bool autoKey;
    double fineTuneCents;
    bool fAutoBPM;
    double fDetectedBPM;
    
    double ticksPerQuarter = 480.0;
    
    int nearestKeyNote(double pitch, const std::set<int>& keyNotes) const;
    std::set<int> getKeyNotes() const;
    std::vector<uint8_t> encodeVariableLength(int value) const;
    std::vector<uint8_t> createSMF(const std::vector<MIDIEvent>& events) const;
    
    // Helper for chord notes
    static constexpr int getChordNotes(int chordIndex);
    
    // Internal BPM estimation helpers
    double estimateTempoFromNoteOnset(const std::vector<Note>& notes);
    double estimateTempoFromNoteDurations(const std::vector<Note>& notes);
};

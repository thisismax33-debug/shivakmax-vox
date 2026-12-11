#include "MIDIGenerator.h"
#include <cmath>
#include <algorithm>
#include <unordered_set>
#include <numeric>

MIDIGenerator::MIDIGenerator(double tempo)
    : bpm(tempo), voiceMode(MODE_SYNTH), keyRoot(0), octaveShift(0), 
      noteSnapMode(0), autoKey(false), fineTuneCents(0.0),
      fAutoBPM(false), fDetectedBPM(0.0) {}

void MIDIGenerator::setTempo(double tempo) {
    bpm = tempo;
}

void MIDIGenerator::setVoiceMode(VoiceMode mode) {
    voiceMode = mode;
}

void MIDIGenerator::setKeyRoot(int root) {
    keyRoot = root;
}

void MIDIGenerator::setOctaveShift(int shift) {
    octaveShift = shift;
}

void MIDIGenerator::setNoteSnap(int mode) {
    noteSnapMode = mode;
}

void MIDIGenerator::setAutoKey(bool autoKey) {
    this->autoKey = autoKey;
}

void MIDIGenerator::setFineTune(double cents) {
    fineTuneCents = cents;
}

void MIDIGenerator::setAutoBPM(bool autoBPM) {
    fAutoBPM = autoBPM;
}

double MIDIGenerator::detectBPM(const std::vector<Note>& notes) {
    if (notes.size() < 3) return bpm;  // Not enough notes to estimate
    
    double onsetTempo = estimateTempoFromNoteOnset(notes);
    double durationTempo = estimateTempoFromNoteDurations(notes);
    
    // Use onset-based estimation as primary, duration as fallback
    double result = onsetTempo;
    if (result < 40 || result > 240) {
        result = durationTempo;
    }
    if (result < 40 || result > 240) {
        result = bpm;  // Default to current tempo
    }
    
    fDetectedBPM = result;
    return result;
}

double MIDIGenerator::estimateTempoFromNoteOnset(const std::vector<Note>& notes) {
    if (notes.size() < 2) return bpm;
    
    // Sort notes by start time
    std::vector<Note> sortedNotes = notes;
    std::sort(sortedNotes.begin(), sortedNotes.end(), 
              [](const Note& a, const Note& b) { return a.t < b.t; });
    
    // Calculate intervals between consecutive notes
    std::vector<double> intervals;
    for (size_t i = 1; i < sortedNotes.size(); i++) {
        double interval = sortedNotes[i].t - sortedNotes[i-1].t;
        if (interval > 0.01) {  // Filter out very short intervals (grace notes, etc.)
            intervals.push_back(interval);
        }
    }
    
    if (intervals.empty()) return bpm;
    
    // Use median to avoid outliers
    std::sort(intervals.begin(), intervals.end());
    double medianInterval = intervals[intervals.size() / 2];
    
    // Convert interval (seconds) to BPM
    // Assuming notes are at regular intervals at the beat tempo
    // If notes are every 0.5 seconds, that's 120 BPM (60 / 0.5 = 120)
    double estimatedBPM = 60.0 / medianInterval;
    
    return estimatedBPM;
}

double MIDIGenerator::estimateTempoFromNoteDurations(const std::vector<Note>& notes) {
    if (notes.empty()) return bpm;
    
    // Get note durations
    std::vector<double> durations;
    for (const auto& note : notes) {
        if (note.d > 0.01 && note.d < 5.0) {  // Reasonable note durations
            durations.push_back(note.d);
        }
    }
    
    if (durations.empty()) return bpm;
    
    // Calculate average duration
    double avgDuration = std::accumulate(durations.begin(), durations.end(), 0.0) / durations.size();
    
    // Assume quarter notes for simplicity
    // This is a rough estimate
    double estimatedBPM = 60.0 / avgDuration;
    
    return estimatedBPM;
}

std::set<int> MIDIGenerator::getKeyNotes() const {
    // Major and minor scales
    static constexpr int MAJ_SCALE[7] = {0, 2, 4, 5, 7, 9, 11};
    static constexpr int MIN_SCALE[7] = {0, 2, 3, 5, 7, 8, 10};
    
    bool isMinor = keyRoot >= 12;
    int root = isMinor ? (keyRoot % 12) : keyRoot;
    
    std::set<int> notes;
    const int* scale = isMinor ? MIN_SCALE : MAJ_SCALE;
    
    for (int i = 0; i < 7; i++) {
        notes.insert((root + scale[i]) % 12);
    }
    
    return notes;
}

int MIDIGenerator::nearestKeyNote(double pitch, const std::set<int>& keyNotes) const {
    int rounded = static_cast<int>(std::round(pitch));
    int bd = 9;
    
    for (int c = std::floor(pitch) - 3; c <= std::ceil(pitch) + 3; c++) {
        int pc = static_cast<int>(std::round(std::fmod(c, 12.0)));
        if (pc < 0) pc += 12;
        if (keyNotes.find(pc) != keyNotes.end() && std::abs(c - pitch) < bd) {
            bd = std::abs(c - pitch);
            rounded = c;
        }
    }
    
    return rounded;
}

std::vector<MIDIEvent> MIDIGenerator::generateMIDI(const std::vector<Note>& notes, double duration) {
    std::vector<MIDIEvent> events;
    
    if (notes.empty() || duration <= 0) return events;
    
    // Detect BPM automatically if enabled
    if (fAutoBPM) {
        detectBPM(notes);
        bpm = fDetectedBPM;
    }
    
    bool isDrums = (voiceMode == MODE_DRUMS);
    
    // Convert notes to MIDI events
    for (const auto& note : notes) {
        double t = note.t;
        double d = note.d;
        
        if (isDrums) {
            // Drum mode: each note type maps to a drum sound
            int drumNote = 0;
            int midiChannel = 9;  // Channel 10 in 0-indexed
            
            // Simple drum mapping based on pitch
            switch (static_cast<int>(std::round(note.m)) % 12) {
                case 0: drumNote = 36; break;  // Bass drum
                case 1: drumNote = 38; break;  // Snare
                case 2: drumNote = 42; break;  // Closed hi-hat
                case 3: drumNote = 46; break;  // Open hi-hat
                default: drumNote = 36; break;
            }
            
            double a = t * (bpm / 60.0) * ticksPerQuarter;
            double b = (t + d) * (bpm / 60.0) * ticksPerQuarter;
            
            events.push_back({t, 0x90 | midiChannel, static_cast<uint8>(drumNote), static_cast<uint8>(note.vel)});
            events.push_back({t + d, 0x80 | midiChannel, static_cast<uint8>(drumNote), 0});
        } else {
            // Melody mode
            std::set<int> keyNotes = getKeyNotes();
            
            // Apply pitch bend data
            std::vector<std::pair<double, double>> bends;
            if (note.pts.size() >= 3) {
                for (size_t i = 0; i < note.pts.size(); i += 3) {
                    if (i < note.pts.size()) {
                        bends.push_back({note.pts[i], note.pts[i]});
                    }
                }
            }
            
            // Generate chord notes
            int basePitch = static_cast<int>(std::round(note.m));
            basePitch += octaveShift * 12;
            
            // Apply tuning
            basePitch += static_cast<int>(fineTuneCents / 100.0);
            
            // Apply note snapping
            if (noteSnapMode == 1) {  // soft
                if (keyNotes.find(static_cast<int>(std::round(std::fmod(basePitch, 12.0))) % 12) == keyNotes.end() && 
                    std::abs(note.m - basePitch) > 0.2) {
                    basePitch = nearestKeyNote(note.m, keyNotes);
                }
            } else if (noteSnapMode == 2) {  // perfect
                basePitch = nearestKeyNote(note.m, keyNotes);
            }
            
            // Add notes (chord or single)
            int chordMode = 0;  // 0 = off
            int chordRoot = basePitch;
            
            switch (voiceMode) {
                case MODE_SYNTH:
                    // Use chordMode setting from parameters
                    break;
                case MODE_GUITAR:
                    // Guitar mode uses different voicing
                    break;
            }
            
            // Add single note
            if (chordMode == 0) {
                if (basePitch >= 0 && basePitch <= 127) {
                    events.push_back({t, 0x90, static_cast<uint8>(basePitch), static_cast<uint8>(note.vel)});
                    events.push_back({t + d, 0x80, static_cast<uint8>(basePitch), 0});
                }
            } else {
                // Chord mode - simplified
                if (basePitch >= 0 && basePitch <= 127) {
                    events.push_back({t, 0x90, static_cast<uint8>(basePitch), static_cast<uint8>(note.vel)});
                    events.push_back({t + d, 0x80, static_cast<uint8>(basePitch), 0});
                }
            }
            
            // Add pitch bend events if we have bends
            if (!bends.empty()) {
                for (const auto& bend : bends) {
                    int bendVal = static_cast<int>(std::max(-2.0, std::min(2.0, bend.second)) * 8191.0 / 2.0) + 8192;
                    events.push_back({t + bend.first, 0xE0, static_cast<uint8>(bendVal & 0x7F), 
                                     static_cast<uint8>((bendVal >> 7) & 0x7F)});
                }
            }
        }
    }
    
    // Sort by time
    std::sort(events.begin(), events.end(), [](const MIDIEvent& a, const MIDIEvent& b) {
        return a.time < b.time || (a.time == b.time && a.status < b.status);
    });
    
    return events;
}

std::vector<uint8_t> MIDIGenerator::encodeVariableLength(int value) const {
    std::vector<uint8_t> result;
    uint32_t val = static_cast<uint32_t>(value);
    
    std::vector<uint8_t> bytes;
    do {
        bytes.push_back(val & 0x7F);
        val >>= 7;
    } while (val > 0);
    
    for (int i = static_cast<int>(bytes.size()) - 1; i >= 0; i--) {
        uint8_t b = bytes[i];
        if (i > 0) b |= 0x80;
        result.push_back(b);
    }
    
    return result;
}

std::vector<uint8_t> MIDIGenerator::createMIDIFile(const std::vector<MIDIEvent>& events) {
    std::vector<uint8_t> result;
    
    // MIDI header
    result.push_back(0x4D); result.push_back(0x54); result.push_back(0x68); result.push_back(0x64);  // MThd
    result.push_back(0x00); result.push_back(0x00); result.push_back(0x00); result.push_back(0x06);  // header length
    result.push_back(0x00); result.push_back(0x00);  // format 0 (single track)
    result.push_back(0x00); result.push_back(0x01);  // 1 track
    
    // Division
    result.push_back(static_cast<uint8_t>(ticksPerQuarter >> 8));
    result.push_back(static_cast<uint8_t>(ticksPerQuarter & 0xFF));
    
    // Track
    result.push_back(0x4D); result.push_back(0x54); result.push_back(0x72); result.push_back(0x6B);  // MTrk
    
    uint8_t lastStatus = 0;
    double lastTime = 0;
    
    // Calculate track length (will update later)
    std::vector<uint8_t> trackData;
    
    for (const auto& event : events) {
        int delta = static_cast<int>((event.time - lastTime) * bpm * ticksPerQuarter / 60.0);
        if (delta < 0) delta = 0;
        
        auto deltaBytes = encodeVariableLength(delta);
        trackData.insert(trackData.end(), deltaBytes.begin(), deltaBytes.end());
        
        trackData.push_back(event.status);
        trackData.push_back(event.channel);
        trackData.push_back(event.data1);
        trackData.push_back(event.data2);
        
        lastStatus = event.status;
        lastTime = event.time;
    }
    
    // End of track
    auto deltaBytes = encodeVariableLength(0);
    trackData.insert(trackData.end(), deltaBytes.begin(), deltaBytes.end());
    trackData.push_back(0xFF);
    trackData.push_back(0x2F);
    trackData.push_back(0x00);
    
    // Track length
    auto lenBytes = encodeVariableLength(static_cast<int>(trackData.size()));
    while (lenBytes.size() < 4) {
        lenBytes.insert(lenBytes.begin(), 0x00);
    }
    
    result.insert(result.end(), lenBytes.begin(), lenBytes.end());
    result.insert(result.end(), trackData.begin(), trackData.end());
    
    return result;
}

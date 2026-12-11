#include "PitchDetector.h"
#include <cmath>
#include <numeric>
#include <algorithm>

constexpr double PI = 3.14159265358979323846;
constexpr double TWO_PI = 6.28318530717958647692;
constexpr double LOG2 = 0.693147180559945309417;

PitchDetector::PitchDetector() {
}

double PitchDetector::mod12(double n) const {
    double result = std::fmod(n, 12.0);
    if (result < 0) result += 12.0;
    return result;
}

double PitchDetector::autocorrelation(const float* buffer, size_t bufferSize, size_t lag) const {
    double sum = 0.0;
    for (size_t i = 0; i < bufferSize - lag; i++) {
        sum += buffer[i] * buffer[i + lag];
    }
    return sum;
}

double PitchDetector::fundamentalFrequency(const float* buffer, size_t bufferSize, double sampleRate) const {
    // Pre-emphasis filter
    double alpha = 1.0 - std::exp(-2.0 * PI * (params.source == VOICE ? 1200.0 : 2200.0) / sampleRate);
    double y1 = 0, y2 = 0;
    
    std::vector<double> filtered(bufferSize);
    for (size_t i = 0; i < bufferSize; i++) {
        y1 += alpha * (buffer[i] - y1);
        y2 += alpha * (y1 - y2);
        filtered[i] = y2;
    }
    
    // Calculate mean and subtract (mean removal)
    double mu = std::accumulate(filtered.begin(), filtered.end(), 0.0) / bufferSize;
    for (size_t i = 0; i < bufferSize; i++) {
        filtered[i] -= mu;
    }
    
    // Frequency range based on source type
    double rate = sampleRate;
    size_t n = bufferSize;
    
    size_t lo = static_cast<size_t>(std::floor(rate / (params.source == VOICE ? 1000.0 : 2000.0)));
    size_t hi = static_cast<size_t>(std::ceil(rate / (params.source == VOICE ? 70.0 : 60.0)));
    
    size_t N = 512;
    size_t H = 128;
    
    double bestCorr = 0;
    size_t bestLag = 0;
    
    // Find fundamental frequency using autocorrelation
    for (size_t p = 0; p + N + hi < n; p += H) {
        double maxVal = 0;
        for (size_t l = lo; l <= hi; l++) {
            double ac = autocorrelation(filtered.data() + p, n, l);
            double energy = 0;
            for (size_t i = 0; i < N; i++) {
                energy += filtered[p + i] * filtered[p + i];
            }
            double corr = ac / std::sqrt(energy + 1e-9);
            if (corr > bestCorr) {
                bestCorr = corr;
                bestLag = l;
            }
        }
    }
    
    if (bestCorr > 0.5) {
        // Refine with parabolic interpolation
        std::vector<size_t> candidateLags;
        for (size_t l = lo + 1; l < hi; l++) {
            // Simplified peak detection - in full version would check neighborhood
        }
        
        if (bestLag > 0) {
            double freq = sampleRate / static_cast<double>(bestLag);
            return freq;
        }
    }
    
    return 0;
}

std::vector<PitchFrame> PitchDetector::detect(const float* audioData, size_t numSamples, double sampleRate) {
    std::vector<PitchFrame> frames;
    
    if (numSamples == 0) return frames;
    
    double f = std::max(1.0, std::round(sampleRate / 11025.0));
    size_t n = static_cast<size_t>(numSamples / f);
    
    std::vector<double> d(n);
    
    // Pre-emphasis and high-pass filtering
    double alpha = 1.0 - std::exp(-2.0 * PI * (params.source == VOICE ? 1200.0 : 2200.0) / sampleRate);
    double y1 = 0, y2 = 0;
    
    for (size_t i = 0; i < numSamples; i++) {
        y1 += alpha * (audioData[i] - y1);
        y2 += alpha * (y1 - y2);
        if (i % static_cast<size_t>(f) == 0) {
            d[i / static_cast<size_t>(f)] = y2;
        }
    }
    
    // Mean removal
    double mu = std::accumulate(d.begin(), d.end(), 0.0) / n;
    for (size_t i = 0; i < n; i++) {
        d[i] -= mu;
    }
    
    double rate = sampleRate / f;
    size_t N = 512;
    size_t H = 128;
    
    size_t lo = static_cast<size_t>(std::floor(rate / (params.source == VOICE ? 1000.0 : 2000.0)));
    size_t hi = static_cast<size_t>(std::ceil(rate / (params.source == VOICE ? 70.0 : 60.0)));
    
    double maxr = 0;
    double mv = 0;  // max value for normalization
    
    for (size_t p = 0; p + N + hi < n; p += H) {
        double e = 0;
        for (size_t i = 0; i < N; i++) {
            e += d[p + i] * d[p + i];
        }
        double rms = std::sqrt(e / N);
        maxr = std::max(maxr, rms);
        
        std::vector<double> c(hi + 2, 0);
        double best = 0;
        size_t bestL = 0;
        
        for (size_t l = lo; l <= hi; l++) {
            double s = 0, e2 = 0;
            for (size_t i = 0; i < N; i++) {
                double q = d[p + i + l];
                s += d[p + i] * q;
                e2 += q * q;
            }
            c[l] = s / std::sqrt(e * e2 + 1e-9);
            if (c[l] > best) {
                best = c[l];
                bestL = l;
            }
        }
        
        size_t lag = 0;
        if (best > 0.5) {
            // Find peaks
            std::vector<size_t> cd;
            for (size_t l = lo + 1; l < hi; l++) {
                if (c[l] >= 0.85 * best && c[l] >= c[l - 1] && c[l] >= c[l + 1]) {
                    cd.push_back(l);
                }
            }
            if (!cd.empty()) {
                lag = cd[0];
            }
        }
        
        std::vector<double> pitchHistory;
        if (lag > 0) {
            // Parabolic interpolation for sub-sample accuracy
            double a = c[lag - 1];
            double b = c[lag];
            double g = c[lag + 1];
            double sh = (a - g) / (2.0 * (a - 2.0 * b + g) + 1e-9);
            double freq = sampleRate / (lag + sh);
            double midiPitch = 69.0 + 12.0 * std::log2(freq / 440.0);
            
            frames.push_back({midiPitch, d[p + H], static_cast<double>(p) * 1000.0 / sampleRate, true});
        } else {
            mv = std::max(mv, rms);
        }
    }
    
    return frames;
}

std::vector<Note> PitchDetector::segmentNotes(const std::vector<PitchFrame>& frames, double duration) {
    std::vector<Note> notes;
    if (frames.empty()) return notes;
    
    // Segment pitch frames into notes based on amplitude threshold
    double thresholdLow = 0.2;
    double thresholdMid = 0.08;
    double thresholdHigh = 0.04;
    
    double thr = [thresholdLow, thresholdMid, thresholdHigh, this]() -> double {
        switch (params.catchLevel) {
            case 0: return thresholdLow;
            case 2: return thresholdHigh;
            default: return thresholdMid;
        }
    }();
    
    double minDuration = [this, &thr]() -> double {
        switch (params.catchLevel) {
            case 0: return 0.1;
            case 2: return 0.03;
            default: return 0.05;
        }
    }();
    
    // Simple note segmentation - in full version would use more sophisticated methods
    std::vector<std::vector<PitchFrame>> segments;
    std::vector<PitchFrame> currentSegment;
    
    for (const auto& frame : frames) {
        if (frame.valid && frame.amplitude >= thr) {
            currentSegment.push_back(frame);
        } else {
            if (!currentSegment.empty()) {
                segments.push_back(currentSegment);
                currentSegment.clear();
            }
        }
    }
    
    if (!currentSegment.empty()) {
        segments.push_back(currentSegment);
    }
    
    // Convert segments to notes
    for (const auto& seg : segments) {
        if (seg.empty() || seg.back().time > duration) continue;
        
        double startTime = seg.front().time;
        double endTime = seg.back().time;
        double dur = endTime - startTime;
        
        if (dur < minDuration) continue;
        
        // Average pitch from the segment
        double sumPitch = 0;
        int validCount = 0;
        for (const auto& frame : seg) {
            if (frame.valid) {
                sumPitch += frame.pitch;
                validCount++;
            }
        }
        
        if (validCount == 0) continue;
        
        double avgPitch = sumPitch / validCount;
        
        // Calculate velocity from amplitude
        double avgAmp = 0;
        for (const auto& frame : seg) {
            avgAmp += frame.amplitude;
        }
        avgAmp /= seg.size();
        
        int vel = static_cast<int>(std::min(127.0, std::max(0.0, 40 + 65 * avgAmp)));
        
        Note note(startTime, dur, avgPitch, vel);
        notes.push_back(note);
    }
    
    // Merge overlapping notes (similar time and pitch)
    std::vector<Note> merged;
    for (size_t i = 0; i < notes.size(); i++) {
        Note& current = notes[i];
        if (i == 0) {
            merged.push_back(current);
            continue;
        }
        
        Note& prev = merged.back();
        if (params.catchLevel != 2 &&  // not "high"
            current.t - (prev.t + prev.dur) < 0.1 && 
            std::abs(current.m - prev.m) < 0.5) {
            // Merge notes
            prev.d = current.t + current.d - prev.t;
            prev.vel = std::max(prev.vel, current.vel);
        } else {
            merged.push_back(current);
        }
    }
    
    // Final cleanup: fix very short adjacent notes
    std::vector<Note> finalNotes;
    for (size_t i = 0; i < merged.size(); i++) {
        Note& current = merged[i];
        Note* next = (i + 1 < merged.size()) ? &merged[i + 1] : nullptr;
        
        if (next && current.d < 0.11 && next->t - (current.t + current.d) < 0.06 && 
            std::abs(current.m - next->m) <= 1.8) {
            // Merge with next
            next->t = current.t;
            next->d = next->t + next->d - current.t;
            next->vel = std::max(current.vel, next->vel);
        } else {
            finalNotes.push_back(current);
        }
    }
    
    if (finalNotes.empty() && !merged.empty()) {
        finalNotes = merged;
    }
    
    return finalNotes;
}

double PitchDetector::detectKey(const std::vector<Note>& notes) {
    if (notes.empty()) return 0;
    
    // Key profiles for major and minor
    static const double KMaj[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
    static const double Kmin[12] = {6.33, 2.68, 3.52, 5.38, 2.6, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
    
    // Build histogram of pitch classes
    std::vector<double> hist(12, 0);
    for (const auto& note : notes) {
        int pc = static_cast<int>(std::round(mod12(std::floor(note.m))));
        hist[pc] += note.d;
    }
    
    // Correlation with major/minor profiles
    double bestCorr = -9;
    int bestRoot = 0;
    bool isMinor = false;
    
    for (int r = 0; r < 12; r++) {
        std::vector<double> pattern(12);
        for (int i = 0; i < 12; i++) {
            pattern[i] = hist[(r + i) % 12];
        }
        
        // Correlation with major
        double corrMaj = 0;
        double meanP = std::accumulate(pattern.begin(), pattern.end(), 0.0) / 12;
        double meanK = std::accumulate(KMaj, KMaj + 12, 0.0) / 12;
        double stdP = 0, stdK = 0;
        for (int i = 0; i < 12; i++) {
            corrMaj += (pattern[i] - meanP) * (KMaj[i] - meanK);
            stdP += (pattern[i] - meanP) * (pattern[i] - meanP);
            stdK += (KMaj[i] - meanK) * (KMaj[i] - meanK);
        }
        corrMaj /= std::sqrt(stdP * stdK + 1e-9);
        
        if (corrMaj > bestCorr) {
            bestCorr = corrMaj;
            bestRoot = r;
            isMinor = false;
        }
        
        // Correlation with minor
        double corrMin = 0;
        double meanK2 = std::accumulate(Kmin, Kmin + 12, 0.0) / 12;
        stdK = 0;
        for (int i = 0; i < 12; i++) {
            corrMin += (pattern[i] - meanP) * (Kmin[i] - meanK2);
            stdK += (Kmin[i] - meanK2) * (Kmin[i] - meanK2);
        }
        corrMin /= std::sqrt(stdP * stdK + 1e-9);
        
        if (corrMin > bestCorr) {
            bestCorr = corrMin;
            bestRoot = r;
            isMinor = true;
        }
    }
    
    return bestRoot + (isMinor ? 12 : 0);  // Return 0-11 for major, 12-23 for minor
}

//LEVEL MATCHING: makes the same music read the same however loud the file is. (The same file is in the Analyser as analyser/src/LevelMatch.h: keep them identical.)
//Chris's audio loop always measures the audio as it is. Each finished window is then scaled, before his scoring sees it, by a gain that puts the track's own recent
//peak ceiling at -1 dBFS: a louder peak sets the ceiling at once, it is held for 8 seconds, then falls with a 20 second time constant (at most +40 dB of gain, so near-silence is not blown up).
//Because the gain is worked out from whole windows and never touches the audio, it adds nothing of its own to the slews, and both apps get the same number.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>

namespace mddsp {

class LevelMatch {
public:
    void reset() {ceiling = 0.0; hold = 0.0;}
    //peak = the loudest sample of the window (amplitude, 1 = full scale). Returns the gain for this window.
    double next(double peak) {
        if (peak > ceiling) {ceiling = peak; hold = 8.0;}
        else if (hold > 0.0) hold -= windowSeconds;
        else ceiling *= std::exp(-windowSeconds/20.0);
        return std::min(100.0, std::max(0.1, 0.8912509381337456/std::max(ceiling, 1.0e-9)));
    }
    //what a gain does to each kind of value in a window: peaks are sent square-rooted, slews and levels scale with the amplitude, zero-cross lengths don't change
    static double factor(const std::string& what, double gain) {
        auto starts = [&](const char* p) {return what.rfind(p, 0) == 0;};
        if (starts("PEAK")) return std::sqrt(gain);
        if (starts("SLEW") || starts("BSLW") || starts("DSLW") || starts("BEAM") || starts("DEPT") || starts("BRMS") || starts("DRMS")) return gain;
        return 1.0;
    }
private:
    static constexpr double windowSeconds = 1881.0/44100.0;
    double ceiling = 0.0, hold = 0.0;
};

} //namespace mddsp

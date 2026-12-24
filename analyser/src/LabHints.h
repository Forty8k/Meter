// meterDARK Analyser: hintLAB's simulation of meterDARK's three hints (thin/full, headroom/squashed, dark/bright).
// It is the plugin's own hint maths (AirwindowsUI.cpp scoreColumn + the state machine in paint), run over the window data stored
// in the library, with every constant that shapes the readings turned into a setting.
// With every setting at its default it reads exactly as the plugin does. KEEP THE TWO IN STEP: a change to one is a change to both.
#pragma once
#include "OriginalScorer.h"
#include <vector>
#include <string>
#include <array>
#include <functional>

namespace mdark {

struct HintParam {
    const char* key;      // file/settings name
    const char* group;    // "weight", "dynamics", "detail", "all"
    const char* label;
    const char* unit;
    double lo, hi, def;
    int decimals;
    const char* help;
};
const std::vector<HintParam>& hintParams();
int hintParamIndex(const std::string& key);

struct HintSettings {
    std::vector<double> v;           // one per hintParams(), in order
    HintSettings();                  // the defaults
    double operator[](const char* key) const;
};

struct HintTrackResult {
    double weight = 0, dynamics = 0, tilt = 0, width = 0;  // average readings over the audible windows (0-1). tilt: 0 = dark, 0.5 = balanced, 1 = bright. width: share of the time the dots are not neutral
    double thin = 0, full = 0, headroom = 0, squashed = 0, dark = 0, bright = 0; // share of the audible time each hint shows (0-1)
    double oldWeight = 0;  // the retired weight reading (dot mass with the frequency push, factory constants), kept only so hintLAB can compare it with the new one
    int windows = 0, audible = 0;
};

// names/values: one track's stored core windows (PEAK_LEFT ... DEPT_RIGHT, as read by Library::readCore)
HintTrackResult simulateHints(const std::vector<std::string>& names, const std::vector<float>& values, const HintSettings& s);

// LEVEL TEST: how much do the readings move when the same music is played quieter? Each track's stored windows are scaled by the given
// gains (peaks, which are square roots of amplitude, by sqrt(g); slews, beam, departure and RMS by g; zero-cross lengths unchanged: exactly
// what the plugin's level modes do) and run through the hint maths again. A level-independent hint does not move.
std::vector<float> scaleWindows(const std::vector<std::string>& names, const std::vector<float>& values, double db);
// LEVEL MATCHING (LevelMatch.h, the same code as meterDARK's): stored windows scaled so the track's own recent peak ceiling sits at -1 dBFS. The stored data stays as measured.
std::vector<float> levelMatched(const std::vector<std::string>& names, const std::vector<float>& values);
// One Meter version's verdict on stored windows, level-matched or as the file is.
OriginalResult gradeWindows(const MeterVersion& version, double sampleRate, const std::vector<std::string>& names, const std::vector<float>& values, bool matched);
struct LevelTestRow {
    double db = 0;
    double reading[3] = {};      // mean shift of the weight, dynamics and dark <-> bright readings from the 0 dB result (signed)
    double readingAbs[3] = {};   // mean size of the shift
    double on[6] = {};           // mean shift of the share of time each hint shows (thin, full, headroom, squashed, dark, bright), signed
    double onAbs[6] = {};        // mean size of that shift
    double audible = 0;          // mean share of the windows counted as audible
    int tracks = 0;
};
struct LevelTestTrack { const std::vector<std::string>* names; const std::vector<float>* values; };
std::vector<LevelTestRow> levelTest(const std::vector<LevelTestTrack>& tracks, const HintSettings& s, const std::vector<double>& dbs, const std::function<bool()>& shouldStop = {});
std::string levelTestReport(const std::vector<LevelTestRow>& rows);

} // namespace mdark

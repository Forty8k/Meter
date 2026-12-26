// meterDARK Analyser: hintLAB's simulation of meterDARK's three swing bars (foundation static/jittery, punch dynamic/squashed, detail dull/bright).
// It is the plugin's own hint maths (AirwindowsUI.cpp scoreColumn + updateHints), run over the window data stored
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
    const char* group;    // "foundation", "punch", "detail", "all"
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
    double reading[3] = {};     // average readings over the audible windows (0-1): foundation (0 = static, 1 = jittery), punch (0 = dynamic, 1 = squashed), detail (0 = dull, 1 = bright)
    double under[3] = {}, over[3] = {}; // share of the audible time each swing bar lights up on its left (static, dynamic, dull) and on its right (jittery, squashed, bright)
    static constexpr int bins = 200;
    std::vector<float> spread[3];       // where each reading spends the audible time: the share in each of `bins` steps from 0 to 1 (empty when nothing is audible)
    int windows = 0, audible = 0;
};

// names/values: one track's stored core windows (PEAK_LEFT ... DEPT_RIGHT, as read by Library::readCore)
HintTrackResult simulateHints(const std::vector<std::string>& names, const std::vector<float>& values, const HintSettings& s);

struct HintTrack { const std::vector<std::string>* names = nullptr; const std::vector<float>* values = nullptr; }; // one track's stored windows (null = skip it)
// Many tracks at once, on every core; the results are in the same order (a skipped track gives an empty result).
std::vector<HintTrackResult> simulateMany(const std::vector<HintTrack>& tracks, const HintSettings& s, const std::function<bool()>& shouldStop = {});
// SET FROM THE LIBRARY. First the scale of each reading, so that nearly all of the library's playing time fits on it (a loud library used to pile up at one end); then each balance
// point = the middle of the library's playing time, and each end = where the chosen share of the time on that side begins. Every track counts the same, whatever its length.
bool fitHints(const std::vector<HintTrack>& tracks, HintSettings& s, double share, const std::function<bool()>& shouldStop = {});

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
    double reading[3] = {};      // mean shift of the foundation, punch and detail readings from the 0 dB result (signed)
    double readingAbs[3] = {};   // mean size of the shift
    double on[6] = {};           // mean shift of the share of time each hint shows (static, jittery, dynamic, squashed, dull, bright), signed
    double onAbs[6] = {};        // mean size of that shift
    double audible = 0;          // mean share of the windows counted as audible
    int tracks = 0;
};
std::vector<LevelTestRow> levelTest(const std::vector<HintTrack>& tracks, const HintSettings& s, const std::vector<double>& dbs, const std::function<bool()>& shouldStop = {});
std::string levelTestReport(const std::vector<LevelTestRow>& rows);

} // namespace mdark

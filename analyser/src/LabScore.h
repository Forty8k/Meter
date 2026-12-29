// The Lab's settings for the original Meter's scoring (see ScoreParams in OriginalScorer.h): labels, ranges, help.
#pragma once
#include "OriginalScorer.h"
#include <vector>

namespace mdark {

// level: 0 = shown first (what the grade rewards), 1 = under ADVANCED, 2 = never shown in gradeLAB: it cannot reach meterDARK's grade, or only moves colours
struct ScoreParamInfo { const char* key; const char* label; double lo, hi; int decimals; const char* help; double ScoreParams::* member; int level; };

inline const std::vector<ScoreParamInfo>& scoreParamInfo()
{
    static const std::vector<ScoreParamInfo> v = {
        {"gainBass",   "foundation weight",   0.3, 3.0, 3, "How much the foundation (zero cross) meter counts when the three meters are compared. Higher: a song needs less low-end movement to keep up with the other two.", &ScoreParams::gainBass, 0},
        {"gainPeak",   "punch weight",        0.3, 3.0, 3, "The same for the punch (peak) meter.", &ScoreParams::gainPeak, 0},
        {"gainSlew",   "detail weight",       1.0, 4.0, 3, "The same for the detail (slew) meter. The loudness is taken off it, so louder moments need more detail.", &ScoreParams::gainSlew, 0},
        {"matchPower", "match",               0.0, 3.0, 2, "How much the grade suffers when the three meters disagree. 0 = not at all, 1 = Chris's original.", &ScoreParams::matchPower, 0},
        {"buildPower", "build",              -4.0, 4.0, 2, "How much it helps when the score keeps rising through the song. 0 = not at all, 1.62 = Chris's original, below 0 = rising counts against a song.", &ScoreParams::buildPower, 0},
        {"spreadPower", "spread",             0.0, 3.0, 2, "How much it helps when the strong moments come at many different energy levels. 0 = not at all, 1 = Chris's original.", &ScoreParams::spreadPower, 0},
        {"gradeExp",   "curve",               1.0, 2.5, 3, "How sharply a fuller cloud counts for more than a thin one, in all three meters.", &ScoreParams::gradeExp, 0},
        {"decayBass",  "foundation memory",   0.02, 0.6, 3, "How fast the foundation meter forgets what it just heard (lower = longer memory).", &ScoreParams::decayBass, 1},
        {"decayPeak",  "punch memory",        0.02, 0.6, 3, "The same for the punch meter.", &ScoreParams::decayPeak, 1},
        {"decaySlew",  "detail memory",       0.02, 0.6, 3, "The same for the detail meter.", &ScoreParams::decaySlew, 1},
        {"binCap",     "limit per level",     0.5,  4.0, 3, "How much one busy level can count, so a flat line can't score like a cloud.", &ScoreParams::binCap, 1},
        {"curveBass",  "foundation favours",  0.5, 3.15, 3, "Which heights count most in the foundation meter (3.14 = the middle, 1.57 = the bottom of the scale).", &ScoreParams::curveBass, 1},
        {"curvePS",    "punch/detail favour", 0.5, 3.15, 3, "Which heights count most in the punch and detail meters (1.57 = the top, 3.14 = the middle).", &ScoreParams::curvePS, 1},
        {"clipLevel",  "clip level",          180, 200, 1, "The peak height that counts as clipping (200 = 0 dB).", &ScoreParams::clipLevel, 1},
        {"clipWeight", "clip length weight",  0.0, 4.0, 3, "How much long clipping moves the punch meter.", &ScoreParams::clipWeight, 1},
        {"numSize",   "size of the numbers", -6.0, 6.0, 3, "Makes every number bigger or smaller: 0 = as Chris has it, 1 = ten times bigger, -1 = ten times smaller. It never changes which song beats which. Step 3 sets it so the grades keep their usual size.", &ScoreParams::numSize, 1},
        {"numPower",   "range of the numbers", 0.05, 5.0, 3, "Below 1 the songs' numbers sit closer together, above 1 further apart. It never changes which song beats which. Step 3 sets it so the grades keep their usual range.", &ScoreParams::numPower, 1},
        {"blackLine",  "black line",          0.01, 3.0, 3, "How strongly the black line counts, against the time the song has had to build up its score.", &ScoreParams::blackLine, 1},
        {"gradeRise",  "grade rise speed",    0.01, 0.5, 3, "Older Meters with letters: how fast a grade climbs to a higher score.", &ScoreParams::gradeRise, 1},
        {"balanceExp", "balance curve",       1.0, 3.0, 3, "Older Meters with letters: how the balance of the three scores is curved before it adds up.", &ScoreParams::balanceExp, 1},
        {"letterExp",  "letter curve",        1.0, 3.0, 3, "Older Meters with letters: how overall balance turns into the letter.", &ScoreParams::letterExp, 1},
        {"clipDecay",  "clip allowance (one channel)", 0.9, 1.0, 3, "", &ScoreParams::clipDecay, 2},
        {"clipDecayBoth", "clip allowance (both)", 0.9, 1.0, 3, "", &ScoreParams::clipDecayBoth, 2},
        {"toneDecay",  "tone colour pull",    0.0, 0.5, 3, "", &ScoreParams::toneDecay, 2},
        {"detailDecay", "meterDARK detail decay", 0.0, 0.98, 2, "", &ScoreParams::detailDecay, 2},
        {"fillGate",   "meterDARK fill gate",  0.0, 0.98, 2, "", &ScoreParams::fillGate, 2},
        {"width",      "meter width",         200, 5150, 0, "", &ScoreParams::width, 2},
    };
    return v;
}

} // namespace mdark

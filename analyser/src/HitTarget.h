// THE HIT TARGET: "this moves and balances like a finished hit record". One number: HOW MANY OUT OF 100 HITS ARE CLOSER TO THE TARGET THAN THIS SONG. 1 = closer than nearly all of them, 50 = a typical hit, 100 = further off than practically any.
// THE SAME FILE is in meterDARK 3D (source/HitTarget.h) and in the Analyser (analyser/src/HitTarget.h), like HitBlob.h: change both together, so both always give the same number. (The original meterDARK still has the one without the blob.)
// It does not touch Chris's grade. No JUCE in here.
//
// Three parts. BALANCE: foundation (steady / wild), punch (dynamic / squashed), detail (warm / bright), read as the swing bars read them, always with the factory scales (so hintLAB settings
// never move the target). MOVEMENT, once a minute has played: the beat (how strong and even it is), how much the meter's black line swings beyond what foundation and detail already explain,
// how steadily the loudest moments come back to the same height, and how little the song just keeps climbing. Movement is what tells hits apart: measured 30 Dec 2026 on 779 songs with a high
// Chart score and 777 with a low one, the number picks the bigger hit in 64% of pairs from the same years (62-63% on the half of the artists kept aside; balance alone 54%). A lean, not a verdict.
// THE BLOB (31 Dec 2026, his idea): where the dots sit on the flat map (Hz against tone) and the shape they make in 4 and 16 seconds, against where the hits' dots sit (HitBlob.h). It joins in with movement.
// Only falling short of the middle of the hits costs, nothing is earned past it, and the level is left out of it, so limiting harder does not help. Measured on 1064 hits and 2260 songs that never charted, on the
// half of the artists kept aside: the number picks the hit in 74% of pairs from the same five years (66% without the blob; the box round the dots, tried first, 72%); long against short chart runs 64%, as before;
// against tracks of the same album 65%, also as before: there it adds nothing.
// THE RANKING (31 Dec 2026, his go): the number used to be the distance itself, with 33 at the edge. Three in ten of all songs landed at 15 to 25, a typical hit started at 14, and punch three times past its edge still
// read 32. As a ranking the hits fill the scale evenly. The order of the songs is the same, so the ranking changes nothing in the figures above. The first minute (balance only) has a ranking of its own.
// ONE BIG FAULT counts for more than several small ones: what foundation, punch or detail is past its edge is added once more (kFault). That costs about half a point (73.1 to 72.4% in the app), which he found worth it for a mixing tool.
// 1 JAN 2027 (his go), three changes. SQUASHED means a flat line: punch's high edge is no longer where 85% of the hits are (a cloud of peaks about 6.6 dB tall, dense but lively), but the swing bar's own mark, never under kFlat
// (about 3.5 dB). On 1064 hits and 2258 songs that never charted, in pairs of the same genre and five years, the number picks the hit in 72.2% instead of 69.9%. OVER: more highs past the line than in the hits (about 7% of
// the song) costs, squared, so a little costs next to nothing. That tells hits apart no better and no worse; it is there because such a mix is harsh. FOUNDATION no longer wants a low end before it trusts itself: without
// one it read a fixed 0.5, which the limits taken from the hits had turned into "wild".
// Steady loudest moments are also what a limiter makes. So being less steady than most hits costs points, and being steadier earns none.
#pragma once
#include "HitBlob.h"
#include "LevelMatch.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace mdhit {

enum { kFoundation, kPunch, kDetail, kSwing, kBuild, kBeat, kTop, kBlob, kReadings };
constexpr double kWindowSeconds = 4096.0/96000.0;
constexpr double kEdge = 70.0;              // up to here a song is on target: 70 out of 100 hits are
constexpr double kFault = 3.0;              // how much more the biggest fault in the balance counts, once it is past the edge
constexpr double kFlat = 0.889, kFlatPast = 0.112;  // punch: where squashed starts, at the least, and how far past the hits' own edge (what a song swings about on its way, measured on them)
constexpr double kOver = 2.0, kOverLeast = 0.04, kOverMost = 4.0;   // highs past the line: how much they count, the least the limit can be, and where it stops growing (five times the limit)
constexpr int kOverPoints = 8; constexpr double kOverAt[kOverPoints] = {0.5, 0.3, 0.2, 0.1, 0.07, 0.04, 0.01, 0.0002};   // how high the highs are: what these shares of the song are above (the last: nothing is)
constexpr double kSettled = 90.0;           // seconds of music before the grade can be trusted (punch is the slow one)
constexpr double kMoveFrom = 60.0, kMoveFull = 150.0;   // movement joins in between these
constexpr int kFewHits = 50;                // fewer hits than this in the chosen years: say so
constexpr int kGenreMin = 25;               // a genre with at least this many hits counts as a group of its own; the rest are one group together. Every group weighs the same.

struct Reading { double v[kReadings] = {}; double seconds = 0; bool ok = false; double over[kOverPoints] = {}; bool highs = false; };   // seconds: of music (quiet passages do not count). over: dB from Chris's line for highs (his RMS line), level-matched, see kOverAt; highs: they were measured

// What share of a song is above x dB from Chris's line (between the points a straight line on a log scale)
inline double overShare(const double* p, double x) {
    if (x >= p[kOverPoints - 1]) return 0;
    if (x <= p[0]) return kOverAt[0];
    int i = 0; while (x > p[i + 1]) ++i; const double a = std::log(kOverAt[i]), b = std::log(kOverAt[i + 1]); return std::exp(a + (b - a)*(x - p[i])/std::max(p[i + 1] - p[i], 1.0e-9));
}

// Fed one window at a time. window(): the real values of one 96 kHz window, as stored (not level-matched). scored(): Chris's black line for that window (level-matched), and his build so far.
class Live {
public:
    void reset() { *this = Live(); }
    void window(float dataPL, float dataPR, float dataSL, float dataSR, float dataZL, float dataZR, float rmsL = -1.0f, float rmsR = -1.0f) { // rms: Chris's RMS line for the window (BRMS); left out = no highs
        // = simulateHints with the default settings (LabHints.cpp), checked against it by --hit-test
        constexpr float moveRange = 44.0f, dynRange = 8.0f, toneRange = 12.0f, followRate = 0.02f, ceilRise = 0.04f, ceilFall = 0.01f, avgRate = 0.01f + 0.07f*0.10f; const float gateRatio = (float)std::pow(10.0, -18.0/40.0);
        const float loud = std::fmax(std::fmax(dataPL, dataPR), std::fmax(dataSL, dataSR));
        const float quiet = massCeil > 0.0f ? std::fmin(loud*8.0f*0.94f/std::fmax(std::fmin(massCeil/200.0f, 0.94f), 0.05f), 1.0f) : std::fmin(loud*8.0f, 1.0f);
        const float slew = std::fmax(std::sqrt(dataSL)*300.0f, std::sqrt(dataSR)*300.0f), top = std::fmax(dataPL*200.0f, dataPR*200.0f);
        auto height = [](float z) { const float m = std::fmin(std::sqrt(z)*6.0f - 6.0f, 192.0f); return std::fmin(std::sqrt(m)*16.2f - 20.0f, 199.0f); };
        if (top > 8.0f) {
            if (top > massCeil) massCeil += (top - massCeil)*ceilRise; else massCeil -= (massCeil - top)*ceilFall;
            if (top > gateRatio*massCeil) {
                const float level = std::fmin(top/std::fmax(massCeil, 1.0f), 1.0f), weight = level*level, bass = 0.5f*(height(dataZL) + height(dataZR));
                if (!moveInit) {moveMean = bass; moveInit = true;}
                const float stray = std::fabs(bass - moveMean);
                moveNum += (weight*std::fmin(stray, 1.5f*moveRange) - moveNum)*avgRate;
                moveDen += (weight - moveDen)*avgRate;
                moveMean += (bass - moveMean)*followRate*(stray > moveRange ? 3.0f : 1.0f);
                read[0] = std::fmin(moveNum/std::fmax(moveDen, 1.0e-6f)/moveRange, 1.0f);
                const float db = 40.0f*std::log10(std::fmax(top, 1.0f)/200.0f);
                if (!spreadInit) {spreadMean = db; spreadInit = true;}
                else {spreadAvg += (std::fabs(db - spreadMean) - spreadAvg)*avgRate; spreadMean += (db - spreadMean)*followRate;}
                read[1] = 1.0f - std::fmin(spreadAvg/dynRange, 1.0f);
                const float tone = std::fmin(std::fmax(40.0f*std::log10(std::fmax(slew, 0.01f)/(top*0.945433426957143f)), -40.0f), 40.0f);
                toneNum += (weight*tone - toneNum)*avgRate; toneDen += (weight - toneDen)*avgRate;
                read[2] = std::fmin(std::fmax(0.5f + 0.5f*(toneNum/std::fmax(toneDen, 1.0e-6f))/toneRange, 0.0f), 1.0f);
            }
        }
        if (quiet >= 0.5f) { audible += 1; for (int h = 0; h < 3; ++h) sum[h] += read[h]; }
        beat(std::fmax(dataPL, dataPR));
        blob(dataPL, dataSL, dataZL, dataPR, dataSR, dataZR);
        if (rmsL >= 0.0f && rmsR >= 0.0f) { // the highs against his line, as if the music were at full level. Under 40 dB below the loudest is not music
            const double lift = std::sqrt(gainNow); if (std::fmax(dataPL, dataPR)*lift < 0.1) return;
            const double high = 20.0*std::log10(std::max((double)std::fmax(dataSL, dataSR)*2.25, 1.0e-9)) - 40.0*std::log10(1.0/std::max(lift, 0.1) + 1.025*std::sqrt((double)std::fmax(rmsL, rmsR)));
            ++highs[(size_t)std::min(std::max((high + 60.0)*10.0, 0.0), kHighs - 1.0)]; highest = highsSeen < 1 ? high : std::max(highest, high); highsSeen += 1;
        }
    }
    void scored(double blackLine, double buildSoFar) {
        if (!std::isfinite(blackLine)) return;
        count += 1; const double d = blackLine - lineMean; lineMean += d/count; lineSq += d*(blackLine - lineMean); build = buildSoFar;
    }
    Reading get() const {
        Reading r; if (audible < 1 || count < 2 || lineMean <= 0) return r;
        for (int h = 0; h < 3; ++h) r.v[h] = sum[h]/audible;
        r.v[kSwing] = std::sqrt(lineSq/count)/lineMean; r.v[kBuild] = build; r.v[kBeat] = beatStrength(); r.v[kTop] = topHeight(); r.v[kBlob] = blobLike();
        r.seconds = audible*kWindowSeconds; r.ok = true;
        if (highsSeen >= 235) { r.highs = true; double up = 0; int i = kHighs - 1; r.over[kOverPoints - 1] = highest; for (int k = kOverPoints - 2; k >= 0; --k) { while (i > 0 && up + highs[(size_t)i] <= kOverAt[k]*highsSeen) up += highs[(size_t)i--]; r.over[k] = std::min((i + 0.5)/10.0 - 60.0, r.over[k + 1]); } } // (10 seconds)
        for (double x : r.v) r.ok = r.ok && std::isfinite(x);
        return r;
    }
private:
    // THE BEAT and THE TOP, from the peaks in dB, level-matched as in Chris's scoring. Silence before and after the music does not count: quiet windows wait until the music comes back.
    static constexpr int kLags = 116; static constexpr double kFloor = -72.0, kQuiet = -41.0, kStep = 0.05, kHush = 0.15; // kHush: jumps this small (dB) are no beat, however regular
    void beat(float peak) { // peak: as stored, the square root of the level
        const double amp = (double)peak*(double)peak, gain = match.next(amp); gainNow = gain; const double db = std::max(kFloor, 20.0*std::log10(std::max(amp*gain, 1.0e-18)));
        if (db < kQuiet || amp < 0.001) { if (played > 0) {waiting += 1; before = db;} return; }
        if (played < 1) {before = db; waiting = 0;}
        played += 1 + waiting; for (int k = 0; k < 128 && waiting >= 1; ++k, waiting -= 1) onset(0.0);
        n += waiting; waiting = 0; onset(std::min(12.0, std::max(0.0, db - before))); before = db;
        ++heights[(size_t)std::min((double)(kHeights - 1), (db - kFloor)/kStep)];
    }
    void onset(double x) { // how much louder than the window before; kept as sums, so the whole song counts and nothing has to be stored
        n += 1; one += x; two += x*x;
        if (x > 0) for (int l = 7; l <= kLags; ++l) lag[(size_t)l] += x*ring[(size_t)((at + 128 - l) & 127)];
        ring[(size_t)at] = x; at = (at + 1) & 127;
    }
    // How alike the jumps in level are one, two and four beats later: 0 = not at all, 1 = every beat lands exactly like the one before. The beat = the strongest repeat of 0.3 to 1.2 seconds.
    double beatStrength() const {
        if (n < 200) return 0;
        const double m = one/n, all = std::max(two - n*m*m, 0.0) + n*kHush*kHush; auto at_ = [&](int l) { return (lag[(size_t)l] - (n - l)*m*m)/all; };
        int best = 12; double r = 0; for (int l = 7; l <= 28; ++l) if (at_(l) > r) {r = at_(l); best = l;}
        double sum3 = r; for (int k : {2, 4}) { double near = 0; for (int l = best*k - k; l <= best*k + k; ++l) near = std::max(near, at_(l)); sum3 += near; } return sum3/3;
    }
    // The height one window in ten goes above, in dB (-1 = the level match's ceiling): close to it when the loudest moments keep coming back to the same height, lower when a few stick out.
    double topHeight() const { double left = played*0.1; for (int i = kHeights; i-- > 0;) { left -= heights[(size_t)i]; if (left <= 0) return kFloor + (i + 0.5)*kStep; } return kFloor; }
    static constexpr int kHeights = 1440; std::array<unsigned, kHeights> heights{}; std::array<double, kLags + 1> lag{}; std::array<double, 128> ring{};
    // THE BLOB: every moment is a dot for left and one for right, on the flat map: the Hz the foundation meter stands on, and how bright it is for its level (dB of slew over peak, 0 = the blue dot).
    static constexpr int kHz = 10, kTone = 12, kSide = 9; struct Stretch { int long_, windows, dots; float hz[750], tone[750]; double grid[kSide*kSide]; };
    static double octaves(double zero) { // the foundation meter's own Hz scale, as octaves (= cubeHz in the Analyser, checked by --hit-test)
        const double z = std::min(std::max(std::sqrt(std::max(0.0, zero))*6.0 - 6.0, 0.0), 192.0), pitch = 199.0 - std::min(std::max(std::sqrt(z)*16.2 - 20.0, 0.0), 199.0);
        static constexpr double at_[10] = {-2, 29.3, 48.8, 69, 96, 122, 142.5, 159, 177, 191}, hz[10] = {20, 40, 60, 100, 200, 500, 1000, 2000, 5000, 10000};
        int i = 0; while (i < 8 && pitch > at_[i + 1]) ++i; return std::log2(hz[i]) + std::log2(hz[i + 1]/hz[i])*(pitch - at_[i])/(at_[i + 1] - at_[i]);
    }
    static void put(double* grid, int rows, int cols, double y, double x, double w) { // shared out between the nearest cells, so a hair to one side is not another shape
        y = std::min(std::max(y, 0.0), rows - 1.0); x = std::min(std::max(x, 0.0), cols - 1.0); const int a = std::min((int)y, rows - 2), b = std::min((int)x, cols - 2); const double f = y - a, g = x - b;
        grid[a*cols + b] += w*(1 - f)*(1 - g); grid[a*cols + b + 1] += w*(1 - f)*g; grid[(a + 1)*cols + b] += w*f*(1 - g); grid[(a + 1)*cols + b + 1] += w*f*g;
    }
    void blob(float pl, float sl, float zl, float pr, float sr, float zr) {
        if (played < 1) return; //(the music has not started)
        const float p[2] = {pl, pr}, s[2] = {sl, sr}, z[2] = {zl, zr};
        for (int c = 0; c < 2; ++c) {
            const double slew = std::sqrt(std::max(0.0, (double)s[c]))*300.0; if (!std::isfinite(slew) || !std::isfinite(z[c]) || p[c]*std::sqrt(gainNow) < 0.0316 || p[c]*200.0 < 1.0 || slew < 0.5) continue;
            const double hz = octaves(z[c]), tone = 40.0*std::log10(slew/(p[c]*200.0*0.945433426957143)); put(whole, kHz, kTone, (hz - std::log2(20.0))/std::log2(250.0)*kHz - 0.5, (tone + 24)/4 - 0.5, 1); dots += 1;
            for (auto& t : stretch) if (t.dots < 750) {t.hz[t.dots] = (float)hz; t.tone[t.dots++] = (float)tone;}
        }
        for (auto& t : stretch) if (++t.windows >= t.long_) { // a stretch is full: its dots round their own middle
            if (t.dots >= 24) { double mh = 0, mt = 0; for (int i = 0; i < t.dots; ++i) {mh += t.hz[i]; mt += t.tone[i];} mh /= t.dots; mt /= t.dots; for (int i = 0; i < t.dots; ++i) put(t.grid, kSide, kSide, (t.hz[i] - mh)/0.5 + 4, (t.tone[i] - mt)/2.5 + 4, 1.0/t.dots); }
            t.windows = t.dots = 0;
        }
    }
    double blobLike() const { // 0 = like the middle of the hits, -1 = their lower edge
        if (dots < 300) return 0;
        auto like = [](const double* g, const float* w, int n) { double all = 0, sum = 0; for (int i = 0; i < n; ++i) all += g[i]; if (all <= 0) return 0.0; for (int i = 0; i < n; ++i) sum += w[i]*std::sqrt(g[i]/all); return sum; };
        return like(whole, kBlobWhole, kHz*kTone) + like(stretch[0].grid, kBlobForm4, kSide*kSide) + like(stretch[1].grid, kBlobForm16, kSide*kSide) - kBlobStart;
    }
    static constexpr int kHighs = 900; std::array<unsigned, kHighs> highs{}; double highest = 0, highsSeen = 0;   // in tenths of a dB from -60
    double whole[kHz*kTone] = {}, dots = 0, gainNow = 1; Stretch stretch[2] = {{94, 0, 0, {}, {}, {}}, {375, 0, 0, {}, {}, {}}};
    mddsp::LevelMatch match; double played = 0, waiting = 0, before = kFloor, n = 0, one = 0, two = 0; int at = 0;
    float moveMean = 0.0f, moveNum = 22.0f, moveDen = 1.0f, massCeil = 0.0f, spreadMean = 0.0f, spreadAvg = 4.0f, toneNum = 0.0f, toneDen = 0.0f, read[3] = {0.5f, 0.5f, 0.5f}; bool moveInit = false, spreadInit = false;
    double sum[3] = {}, audible = 0, count = 0, lineMean = 0, lineSq = 0, build = 0;
};

struct Song { int year = 0; std::string genre; Reading r; };                // one hit
struct Zone { double low = 0, middle = 0, high = 0;                         // where most of the hits are
              double at(double x) const { return x < middle ? (x - middle)/std::max(middle - low, 1.0e-9) : (x - middle)/std::max(high - middle, 1.0e-9); } };   // -1 / +1 = the edges
// The hits' own distances from the target, from the closest to the furthest: what turns a distance into "how many out of 100 hits are closer".
constexpr int kSteps = 22;
struct Ranks {
    double at[kSteps] = {};
    static double share(int i) { return i == 0 ? 0.0 : i == 1 ? 2.0 : i == kSteps - 1 ? 98.0 : 5.0*(i - 1); }   // 0, 2, 5, 10, 15 ... 95, 98
    double of(double x) const { // past nearly every hit it goes on in step with the distance, so far-off songs can still be told apart, and a mix that gets better shows it
        if (x >= at[kSteps - 1]) return 98.0*x/std::max(at[kSteps - 1], 1.0e-9);
        for (int i = 1; i < kSteps; ++i) if (x < at[i]) return x <= at[0] ? 0.0 : share(i - 1) + (share(i) - share(i - 1))*(x - at[i - 1])/std::max(at[i] - at[i - 1], 1.0e-12);
        return 98.0;
    }
};
struct Target {
    Zone zone[kReadings];                   // kSwing: of what is left once foundation and detail are taken off
    double swing0 = 0, swingF = 0, swingD = 0;   // the swing foundation and detail explain by themselves
    Ranks start, full;                      // the hits by balance alone (the first minute), and by everything
    double reach = 0, overLow = 0, overHigh = 0; bool overs = false;   // highs: where the brightest 1 in 100 moments of the typical hit sit (dB from Chris's line), and the share of a song past that point for the middle 70% of the hits
    int hits = 0, from = 0, to = 0;
    bool ok() const { return hits > 0; }
};
// All years, as measured on 30 and 31 Dec 2026 (foundation moved by what leaving out its low-end rule does, estimated from the half-second sketches of the same hits; punch and highs as above): what meterDARK uses until the Analyser has sent it the hits themselves.
inline Target builtIn();

struct Grade {
    int number = 0;                         // how many out of 100 hits are closer: 1 = the best, 50 = a typical hit, over 98 = further than practically any; 0 = none yet
    double off[3] = {};                     // foundation, punch, detail: -1 / +1 = the edge of the zone
    double beat = 0, top = 0;               // the two readings themselves, for the tables
    int furthest = -1;                      // what is furthest off: 0-2 = foundation, punch, detail; 3-5 = movement (beat, swing, top); 6 = the blob; 7 = highs past the line; -1 = on target
    double over = 0;                        // highs: how far past the hits' limit, in limits (0 = not)
    bool settled = false;
    std::string word() const { static const char* const w[3][2] = {{"steady", "wild"}, {"dynamic", "squashed"}, {"warm", "bright"}}; static const char* const m[5] = {"weak beat", "still", "spiky", "shape", "over"}; return number == 0 ? "" : furthest < 0 ? "on target" : furthest > 2 ? m[furthest - 3] : w[furthest][off[furthest] > 0 ? 1 : 0]; }
};

// How much a song moves, against the hits: about -1 = like the stillest of them, +1 = like the liveliest. The weights were chosen on one half of the chart songs.
constexpr double kBeatPart = 0.65, kSwingPart = 0.35, kTopPart = 0.70, kBuildPart = 0.20;
inline double ownSwing(const Target& t, const Reading& r) { return r.v[kSwing] - (t.swing0 + t.swingF*r.v[kFoundation] + t.swingD*r.v[kDetail]); }
inline double movement(const Target& t, const Reading& r, double* parts = nullptr)
{
    const double beat = t.zone[kBeat].at(r.v[kBeat]), swing = t.zone[kSwing].at(ownSwing(t, r)), top = std::min(t.zone[kTop].at(r.v[kTop]), 0.0); //(a limiter cannot earn points)
    if (parts != nullptr) {parts[0] = kBeatPart*beat; parts[1] = kSwingPart*swing; parts[2] = kTopPart*top;}
    return kBeatPart*beat + kSwingPart*swing + kTopPart*top - kBuildPart*t.zone[kBuild].at(r.v[kBuild]);
}
inline double faultOff(double worst) { const double past = std::min(std::max(worst - 1.0, 0.0), 4.0); return kFault*past*past; }
inline double balanceOff(const Target& t, const Reading& r, double* off = nullptr) { double s = 0, worst = 0; for (int h = 0; h < 3; ++h) {const double x = t.zone[h].at(r.v[h]); if (off != nullptr) off[h] = x; s += x*x; worst = std::max(worst, std::fabs(x));} return s + faultOff(worst); }
inline double overPast(const Target& t, const Reading& r) { return !t.overs || !r.highs || t.overHigh <= 0 ? 0.0 : std::min(std::max(overShare(r.over, t.reach)/t.overHigh - 1.0, 0.0), kOverMost); }
inline double overOff(const Target& t, const Reading& r) { const double past = overPast(t, r); return kOver*past*past; }
inline double lacking(double move) { return std::min(std::max(1.0 - move, 0.0), 4.0); }
constexpr double kBlobPart = 1.8;           // chosen with the weights: from 1 to 3.5 the result moves by a point
inline double blobShort(const Target& t, const Reading& r) { return std::min(std::max(-t.zone[kBlob].at(r.v[kBlob]), 0.0), 3.0); }   // how far short of the middle of the hits; past it nothing is earned
inline double wholeOff(double s, double lack, double blob) { return std::sqrt((s + 2.0*lack*lack)/3.0 + kBlobPart*blob*blob); }

inline Grade grade(const Target& t, const Reading& r)
{
    Grade g; if (!t.ok() || !r.ok) return g;
    g.over = overPast(t, r); const double harsh = overOff(t, r);
    double parts[3]; const double s = balanceOff(t, r, g.off) + harsh, lack = lacking(movement(t, r, parts)), blob = blobShort(t, r), share = std::min(std::max((r.seconds - kMoveFrom)/(kMoveFull - kMoveFrom), 0.0), 1.0);
    const double number = (1.0 - share)*t.start.of(std::sqrt(s)) + share*t.full.of(wholeOff(s, lack, blob));
    g.number = (int)std::min(std::max(std::floor(number + 0.5), 1.0), 999.0); g.settled = r.seconds >= kSettled; g.beat = r.v[kBeat]; g.top = r.v[kTop];
    double worst = 1.0; for (int h = 0; h < 3; ++h) if (std::fabs(g.off[h]) > worst) {worst = std::fabs(g.off[h]); g.furthest = h;}
    const double heavy = worst*worst + faultOff(worst);
    if (g.number > (int)kEdge && (g.furthest < 0 || share*2.0*lack*lack > heavy)) { g.furthest = 3; for (int k = 1; k < 3; ++k) if (parts[k] < parts[g.furthest - 3]) g.furthest = 3 + k; } //past the edge, and movement is the bigger half of it: what it lacks most
    if (g.number > (int)kEdge && share*3.0*kBlobPart*blob*blob > std::max(g.furthest < 0 ? 0.0 : heavy, share*2.0*lack*lack)) g.furthest = 6;
    const double other = std::max({g.furthest < 0 ? 0.0 : heavy, share*2.0*lack*lack, share*3.0*kBlobPart*blob*blob}); if (g.number > (int)kEdge && harsh > other) g.furthest = 7;
    return g;
}

inline double weighted(const std::vector<double>& x, const std::vector<double>& w, const std::vector<size_t>& o, double share) // o = the order of x; the value with this share of the weight below it
{ double c = 0, before = 0, last = x[o[0]]; for (size_t i : o) { const double here = c + 0.5*w[i]; if (here >= share) return i == o[0] ? x[i] : last + (x[i] - last)*(share - before)/std::max(here - before, 1.0e-12); c += w[i]; before = here; last = x[i]; } return last; }
inline std::vector<size_t> sorted(const std::vector<double>& x) { std::vector<size_t> o(x.size()); for (size_t i = 0; i < o.size(); ++i) o[i] = i; std::stable_sort(o.begin(), o.end(), [&](size_t p, size_t q) { return x[p] < x[q]; }); return o; }
inline void rank(Target& t, const std::vector<const Song*>& hits, const std::vector<double>& w) // once the zones are known
{
    std::vector<double> a, b; for (auto* s : hits) { const double off = balanceOff(t, s->r) + overOff(t, s->r); a.push_back(std::sqrt(off)); b.push_back(wholeOff(off, lacking(movement(t, s->r)), blobShort(t, s->r))); }
    const auto oa = sorted(a), ob = sorted(b); for (int i = 0; i < kSteps; ++i) { t.start.at[i] = weighted(a, w, oa, Ranks::share(i)/100.0); t.full.at[i] = weighted(b, w, ob, Ranks::share(i)/100.0); }
}

inline std::string lower(std::string s) { for (auto& c : s) if (c >= 'A' && c <= 'Z') c = (char)(c + 32); while (!s.empty() && s.back() == ' ') s.pop_back(); while (!s.empty() && s.front() == ' ') s.erase(s.begin()); return s; }
inline std::string genreGroup(const std::string& genre) { //"Hip hop, Pop" -> "hip hop"; soul and funk are one, as on Discogs
    const std::string g = lower(genre.substr(0, genre.find(','))); return g == "soul" || g == "funk" || g == "r&b" ? "funk / soul" : g == "hip-hop" || g == "rap" ? "hip hop" : g;
}

// The genres with enough hits to aim for by themselves, the biggest first, with how many there are. More songs in the library bring more of them.
inline std::vector<std::pair<std::string, int>> genresOf(const std::vector<Song>& songs)
{
    std::map<std::string, int> n; for (auto& s : songs) if (s.r.ok) ++n[genreGroup(s.genre)];
    std::vector<std::pair<std::string, int>> out; for (auto& g : n) if (!g.first.empty() && g.second >= kFewHits) out.push_back(g);
    std::stable_sort(out.begin(), out.end(), [](const std::pair<std::string, int>& a, const std::pair<std::string, int>& b) { return a.second > b.second; }); return out;
}
inline bool chosen(const Song& s, int from, int to, const std::string& genre) { return s.r.ok && (from <= 0 || s.year >= from) && (to <= 0 || s.year <= to) && (genre.empty() || genreGroup(s.genre) == genre); }

// from / to: 0 = open. genre: "" = all of them (as genreGroup() writes it). Every genre with enough hits weighs the same, so a library full of rock does not make everything else look wrong.
inline Target fit(const std::vector<Song>& songs, int from = 0, int to = 0, const std::string& genre = std::string())
{
    Target t; t.from = from; t.to = to; std::vector<const Song*> in; std::map<std::string, int> count;
    for (auto& s : songs) if (chosen(s, from, to, genre)) { in.push_back(&s); ++count[genreGroup(s.genre)]; }
    if (in.size() < 3) return t;
    std::vector<std::string> group; std::map<std::string, int> size; for (auto* s : in) { auto g = genreGroup(s->genre); if (g.empty() || count[g] < kGenreMin) g = "~"; group.push_back(g); ++size[g]; }
    std::vector<double> w; double all = 0; for (auto& g : group) {w.push_back(1.0/size[g]); all += w.back();} for (auto& x : w) x /= all;
    auto zone = [&](const std::vector<double>& x, double a, double b) { const auto o = sorted(x); return Zone{weighted(x, w, o, a), weighted(x, w, o, 0.5), weighted(x, w, o, b)}; };
    auto column = [&](int k) { std::vector<double> x; for (auto* s : in) x.push_back(s->r.v[k]); return x; };
    t.zone[kFoundation] = zone(column(kFoundation), 0.08, 0.92); //wider: this is the one that differs by genre
    for (int k : {(int)kPunch, (int)kDetail, (int)kBuild, (int)kBeat, (int)kTop, (int)kBlob}) t.zone[k] = zone(column(k), 0.15, 0.85);
    t.zone[kPunch].high = std::min(std::max(t.zone[kPunch].high + kFlatPast, kFlat), 0.98); //squashed = a flat line
    { //the highs: where the hits reach, and how much of a hit is past that
        std::vector<double> top, ww; std::vector<const Song*> with; double sum = 0; for (size_t i = 0; i < in.size(); ++i) if (in[i]->r.highs) { with.push_back(in[i]); ww.push_back(w[i]); sum += w[i]; top.push_back(in[i]->r.over[kOverPoints - 2]); }
        if (with.size() >= 3 && with.size()*10 >= in.size()*8) {
            for (auto& x : ww) x /= sum;
            t.reach = weighted(top, ww, sorted(top), 0.5); std::vector<double> past; for (auto* s : with) past.push_back(overShare(s->r.over, t.reach));
            const auto o = sorted(past); t.overLow = weighted(past, ww, o, 0.15); t.overHigh = std::max(weighted(past, ww, o, 0.85), kOverLeast); t.overs = true;
        }
    }
    //the swing explained by foundation and detail (weighted least squares), around the averages so that few songs cannot upset it
    double m[3] = {}, ff = 1.0e-9, dd = 1.0e-9, fd = 0, fs = 0, ds = 0; const int idx[3] = {kFoundation, kDetail, kSwing};
    for (size_t i = 0; i < in.size(); ++i) for (int k = 0; k < 3; ++k) m[k] += w[i]*in[i]->r.v[idx[k]];
    for (size_t i = 0; i < in.size(); ++i) { const double f = in[i]->r.v[kFoundation] - m[0], d = in[i]->r.v[kDetail] - m[1], s = in[i]->r.v[kSwing] - m[2]; ff += w[i]*f*f; dd += w[i]*d*d; fd += w[i]*f*d; fs += w[i]*f*s; ds += w[i]*d*s; }
    const double det = std::max(ff*dd - fd*fd, 1.0e-15); t.swingF = (fs*dd - ds*fd)/det; t.swingD = (ds*ff - fs*fd)/det; t.swing0 = m[2] - t.swingF*m[0] - t.swingD*m[1];
    std::vector<double> own; for (auto* s : in) own.push_back(s->r.v[kSwing] - (t.swing0 + t.swingF*s->r.v[kFoundation] + t.swingD*s->r.v[kDetail]));
    t.zone[kSwing] = zone(own, 0.15, 0.85); t.hits = (int)in.size();
    rank(t, in, w);
    return t;
}

inline Target builtIn()
{
    Target t; t.hits = 1067;
    t.zone[kFoundation] = {0.2070, 0.3010, 0.4790}; t.zone[kPunch] = {0.5656, 0.6805, 0.8892}; t.zone[kDetail] = {0.3729, 0.5181, 0.6366};
    t.zone[kSwing] = {-0.0813, -0.0088, 0.0731}; t.zone[kBuild] = {0.3081, 0.3684, 0.4174}; t.zone[kBeat] = {0.1874, 0.3074, 0.4476}; t.zone[kTop] = {-3.152, -1.505, -1.0}; t.zone[kBlob] = {kBlobZone[0], kBlobZone[1], kBlobZone[2]};
    t.reach = 0.25; t.overLow = 0.0002; t.overHigh = 0.071; t.overs = true;
    t.swing0 = 0.1387; t.swingF = 0.4987; t.swingD = 0.5867;
    t.start = {{0.072, 0.328, 0.469, 0.587, 0.674, 0.767, 0.841, 0.906, 0.968, 1.060, 1.130, 1.194, 1.279, 1.380, 1.483, 1.617, 1.789, 2.009, 2.218, 2.546, 3.161, 3.874}};
    t.full = {{0.111, 0.400, 0.544, 0.696, 0.827, 0.943, 1.036, 1.133, 1.223, 1.329, 1.429, 1.520, 1.613, 1.746, 1.936, 2.074, 2.230, 2.416, 2.633, 2.913, 3.582, 4.110}};
    return t;
}

} // namespace mdhit

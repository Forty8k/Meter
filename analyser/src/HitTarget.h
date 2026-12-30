// THE HIT TARGET: "this moves and balances like a finished hit record". One number, 1 = the middle of the hits, 33 = the edge of their zone, higher = further out.
// THE SAME FILE is in meterDARK (source/HitTarget.h) and in the Analyser (analyser/src/HitTarget.h): change both together, so both always give the same number.
// It does not touch Chris's grade. No JUCE in here.
//
// Three readings carry it: foundation (steady / wild), punch (dynamic / squashed), detail (warm / bright), read as the swing bars read them, always with the factory
// scales (so hintLAB settings never move the target). Movement only nudges it, once a minute has played: how much the meter's black line swings beyond what foundation
// and detail already explain, how little the song just keeps climbing, and how high the peaks score. Measured 29 Dec 2026 on 1060 hits and 445 songs that left the charts quickly
// (233 of them never seen before): movement picks the hit in 62% of pairs. That is a lean, not a verdict, so it can only cost a few points.
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace mdhit {

enum { kFoundation, kPunch, kDetail, kSwing, kBuild, kPeaks, kReadings };
constexpr double kWindowSeconds = 4096.0/96000.0;
constexpr double kEdge = 33.0;              // the grade at the edge of the zone
constexpr double kSettled = 90.0;           // seconds of music before the grade can be trusted (punch is the slow one)
constexpr double kMoveFrom = 60.0, kMoveFull = 180.0;   // movement joins in between these
constexpr int kFewHits = 50;                // fewer hits than this in the chosen years: say so
constexpr int kGenreMin = 25;               // a genre with at least this many hits counts as a group of its own; the rest are one group together. Every group weighs the same.

struct Reading { double v[kReadings] = {}; double seconds = 0; bool ok = false; };   // seconds: of music (quiet passages do not count)

// Fed one window at a time. window(): the real values of one 96 kHz window, as stored (not level-matched). scored(): what Chris's meter made of that window, level-matched.
class Live {
public:
    void reset() { *this = Live(); }
    void window(float dataPL, float dataPR, float dataSL, float dataSR, float dataZL, float dataZR) {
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
                moveLow += ((bass > 95.0f ? weight : 0.0f) - moveLow)*avgRate;
                moveMean += (bass - moveMean)*followRate*(stray > moveRange ? 3.0f : 1.0f);
                const float now = moveNum/std::fmax(moveDen, 1.0e-6f), present = std::fmin(4.0f*moveLow/std::fmax(moveDen, 1.0e-6f), 1.0f);
                read[0] = 0.5f + (std::fmin(now/moveRange, 1.0f) - 0.5f)*present;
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
    }
    void scored(double peakScore, double blackLine, double buildSoFar) {
        if (!std::isfinite(peakScore) || !std::isfinite(blackLine)) return;
        count += 1; peakSum += peakScore; const double d = blackLine - lineMean; lineMean += d/count; lineSq += d*(blackLine - lineMean); build = buildSoFar;
    }
    Reading get() const {
        Reading r; if (audible < 1 || count < 2 || lineMean <= 0) return r;
        for (int h = 0; h < 3; ++h) r.v[h] = sum[h]/audible;
        r.v[kSwing] = std::sqrt(lineSq/count)/lineMean; r.v[kBuild] = build; r.v[kPeaks] = peakSum/count;
        r.seconds = audible*kWindowSeconds; r.ok = true; for (double x : r.v) r.ok = r.ok && std::isfinite(x);
        return r;
    }
private:
    float moveMean = 0.0f, moveNum = 22.0f, moveDen = 1.0f, moveLow = 1.0f, massCeil = 0.0f, spreadMean = 0.0f, spreadAvg = 4.0f, toneNum = 0.0f, toneDen = 0.0f, read[3] = {0.5f, 0.5f, 0.5f}; bool moveInit = false, spreadInit = false;
    double sum[3] = {}, audible = 0, count = 0, peakSum = 0, lineMean = 0, lineSq = 0, build = 0;
};

struct Song { int year = 0; std::string genre; Reading r; };                // one hit
struct Zone { double low = 0, middle = 0, high = 0;                         // where most of the hits are
              double at(double x) const { return x < middle ? (x - middle)/std::max(middle - low, 1.0e-9) : (x - middle)/std::max(high - middle, 1.0e-9); } };   // -1 / +1 = the edges
struct Target {
    Zone zone[kReadings];                   // kSwing: of what is left once foundation and detail are taken off
    double swing0 = 0, swingF = 0, swingD = 0;   // the swing foundation and detail explain by themselves
    int hits = 0, from = 0, to = 0;
    bool ok() const { return hits > 0; }
};
// All years, as measured on 29 Dec 2026: what meterDARK uses until the Analyser has sent it the hits themselves.
inline Target builtIn();

struct Grade {
    int number = 0;                         // 1 = the middle of the hits; 0 = none yet
    double off[3] = {};                     // foundation, punch, detail: -1 / +1 = the edge of the zone
    double nudge = 0;                       // the points movement added
    int furthest = -1;                      // which reading is outside and furthest off; -1 = all three inside
    bool settled = false;
    std::string word() const { static const char* const w[3][2] = {{"steady", "wild"}, {"dynamic", "squashed"}, {"warm", "bright"}}; return number == 0 ? "" : furthest < 0 ? "inside" : w[furthest][off[furthest] > 0 ? 1 : 0]; }
};

inline Grade grade(const Target& t, const Reading& r)
{
    Grade g; if (!t.ok() || !r.ok) return g;
    double s = 0, worst = 1.0;
    for (int h = 0; h < 3; ++h) { g.off[h] = t.zone[h].at(r.v[h]); s += g.off[h]*g.off[h]; if (std::fabs(g.off[h]) > worst) {worst = std::fabs(g.off[h]); g.furthest = h;} }
    const double own = r.v[kSwing] - (t.swing0 + t.swingF*r.v[kFoundation] + t.swingD*r.v[kDetail]);
    const double move = 0.5*t.zone[kSwing].at(own) - 0.25*t.zone[kBuild].at(r.v[kBuild]) + 0.25*t.zone[kPeaks].at(r.v[kPeaks]);
    const double lack = std::min(std::max(-move, 0.0), 2.0), share = std::min(std::max((r.seconds - kMoveFrom)/(kMoveFull - kMoveFrom), 0.0), 1.0);
    const double plain = kEdge*std::sqrt(s/3.0), full = kEdge*std::sqrt((s + 0.75*share*lack*lack)/3.0);
    g.nudge = full - plain; g.number = (int)std::min(std::max(std::floor(full + 0.5), 1.0), 999.0); g.settled = r.seconds >= kSettled;
    return g;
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
    auto zone = [&](const std::vector<double>& x, double a, double b) {
        std::vector<size_t> o(x.size()); for (size_t i = 0; i < o.size(); ++i) o[i] = i;
        std::stable_sort(o.begin(), o.end(), [&](size_t p, size_t q) { return x[p] < x[q]; });
        auto at = [&](double share) { double c = 0, before = 0, last = x[o[0]]; for (size_t i : o) { const double here = c + 0.5*w[i]; if (here >= share) return i == o[0] ? x[i] : last + (x[i] - last)*(share - before)/std::max(here - before, 1.0e-12); c += w[i]; before = here; last = x[i]; } return last; };
        return Zone{at(a), at(0.5), at(b)};
    };
    auto column = [&](int k) { std::vector<double> x; for (auto* s : in) x.push_back(s->r.v[k]); return x; };
    t.zone[kFoundation] = zone(column(kFoundation), 0.08, 0.92); //wider: this is the one that differs by genre
    for (int k : {(int)kPunch, (int)kDetail, (int)kBuild, (int)kPeaks}) t.zone[k] = zone(column(k), 0.15, 0.85);
    //the swing explained by foundation and detail (weighted least squares), around the averages so that few songs cannot upset it
    double m[3] = {}, ff = 1.0e-9, dd = 1.0e-9, fd = 0, fs = 0, ds = 0; const int idx[3] = {kFoundation, kDetail, kSwing};
    for (size_t i = 0; i < in.size(); ++i) for (int k = 0; k < 3; ++k) m[k] += w[i]*in[i]->r.v[idx[k]];
    for (size_t i = 0; i < in.size(); ++i) { const double f = in[i]->r.v[kFoundation] - m[0], d = in[i]->r.v[kDetail] - m[1], s = in[i]->r.v[kSwing] - m[2]; ff += w[i]*f*f; dd += w[i]*d*d; fd += w[i]*f*d; fs += w[i]*f*s; ds += w[i]*d*s; }
    const double det = std::max(ff*dd - fd*fd, 1.0e-15); t.swingF = (fs*dd - ds*fd)/det; t.swingD = (ds*ff - fs*fd)/det; t.swing0 = m[2] - t.swingF*m[0] - t.swingD*m[1];
    std::vector<double> own; for (auto* s : in) own.push_back(s->r.v[kSwing] - (t.swing0 + t.swingF*s->r.v[kFoundation] + t.swingD*s->r.v[kDetail]));
    t.zone[kSwing] = zone(own, 0.15, 0.85); t.hits = (int)in.size();
    return t;
}

inline Target builtIn()
{
    Target t; t.hits = 1060;
    t.zone[kFoundation] = {0.2168, 0.3128, 0.4889}; t.zone[kPunch] = {0.5651, 0.6781, 0.7775}; t.zone[kDetail] = {0.3782, 0.5162, 0.6354};
    t.zone[kSwing] = {-0.0843, -0.0053, 0.0720}; t.zone[kBuild] = {0.3073, 0.3687, 0.4178}; t.zone[kPeaks] = {2.7336, 3.2387, 3.6929};
    t.swing0 = 0.1261; t.swingF = 0.4992; t.swingD = 0.6135;
    return t;
}

} // namespace mdhit

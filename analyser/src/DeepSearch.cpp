#include "CubeShape.h"
#include "DeepSearch.h"
#include "LevelMatch.h"
#include "HitTarget.h"
#include "LabHints.h"
#include "LabScore.h"
#include <atomic>
#include <array>
#include <cmath>
#include <map>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>

namespace mdark { namespace hits {

static constexpr int kBins = 14;
static constexpr double kPerSecond = 96000.0/4096.0;

template <typename F> static void spread(size_t n, F f)
{
    std::atomic<size_t> next{0}; std::vector<std::thread> t; const unsigned cores = std::max(1u, std::min(32u, std::max(2u, std::thread::hardware_concurrency()) - 1)); //one is left for the window
    auto body = [&] { for (size_t i; (i = next++) < n;) f(i); }; for (unsigned c = 1; c < cores; ++c) t.emplace_back(body); body(); for (auto& x : t) x.join();
}

//================================================================ Chris's scoring without the drawing
// The lines below are his (Meter 0.6.8, paint()), in his order and with his types: the results have to be equal, not close.
static unsigned char binOf(double x)
{
    unsigned long b = (unsigned long)x; b = (unsigned long)(kBins - (fabs((int)b - (int)kBins))); return b > 0 && b <= (unsigned long)kBins ? (unsigned char)b : (unsigned char)0; //0 = no bin
}
Prep prepare(const std::vector<std::string>& names, const std::vector<float>& values, const ScoreParams& s)
{
    static const char* const need[] = {"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT", "BRMS_LEFT", "BRMS_RIGHT", "BZER_LEFT", "BZER_RIGHT", "DSLW_LEFT", "DSLW_RIGHT", "DRMS_LEFT", "DRMS_RIGHT", "DZER_LEFT", "DZER_RIGHT"};
    Prep out; size_t at[16]; for (int i = 0; i < 16; ++i) { const auto f = std::find(names.begin(), names.end(), need[i]); if (f == names.end()) return out; at[i] = (size_t)(f - names.begin()); }
    const size_t k = names.size(), n = values.size()/k, width = (size_t)s.width; out.w.resize(n); double sustainedClip = 180.0, outputVol = 0.0; size_t pos = 0; const double blackLineSize = ScoreParams().blackLine;
    for (size_t i = 0; i < n; ++i) {
        const float* v = &values[i*k]; auto d = [&](int q) {return v[at[q]];}; Prep::W& w = out.w[i];
        const float peakL = d(0)*200.0f, peakR = d(1)*200.0f, slewL = sqrt(d(2))*300.0f, slewR = sqrt(d(3))*300.0f;
        float meterZeroL = (sqrt(d(4))*6.0f)-6.0f; if (meterZeroL > 192.0f) meterZeroL = 192.0f; const float bassL = fmin((sqrt(meterZeroL)*16.18033988749894f)-20.0f,199.0f);
        float meterZeroR = (sqrt(d(5))*6.0f)-6.0f; if (meterZeroR > 192.0f) meterZeroR = 192.0f; const float bassR = fmin((sqrt(meterZeroR)*16.18033988749894f)-20.0f,199.0f);
        float beamZ = (sqrt(fmax(d(8),d(9))*0.5f)*6.0f)-6.0f;
        float beamZero = fmax((sqrt(beamZ)*20.3f)-20.0f,0.618033988749894f);
        float departureZero = fmin(fmax(d(14),d(15)) * (float)(1.618f/sqrt(beamZero)),fmax(peakL,peakR)*0.05f);
        float departureRMS = sqrt(fabs(fmax(d(12),d(13)) * 16.18033988749894f))/(fabs(fmax(d(6),d(7)))+0.075f);
        float departureSlew = (0.001f/fmax(pow(fmax(d(10),d(11)),2.0f),0.0001f)) * (float)fmin(fmax(d(0)*d(0)*4.0,d(1)*d(1)*4.0),1.0f);
        if (peakL > (float)s.clipLevel) { sustainedClip *= (float)s.clipDecay; if (peakR > (float)s.clipLevel) sustainedClip *= (float)s.clipDecayBoth; } else sustainedClip = 180.0f;
        if (peakR > (float)s.clipLevel) { sustainedClip *= (float)s.clipDecay; if (peakL > (float)s.clipLevel) sustainedClip *= (float)s.clipDecayBoth; } else sustainedClip = 180.0f;
        w.pL = peakL; w.pR = peakR; w.clip = sustainedClip;
        w.dotPL = (d(0)*64.0f) / (fabs((peakL*0.945433426957143f)-slewL)+6.18033988749894f); w.dotPR = (d(1)*64.0f) / (fabs((peakR*0.945433426957143f)-slewR)+6.18033988749894f);
        w.dotSL = (sin(0.1618f/w.dotPL)*6.18f)+(sqrt(slewL)*0.1618f); w.dotSR = (sin(0.1618f/w.dotPR)*6.18f)+(sqrt(slewR)*0.1618f);
        w.dotBL = sqrt(meterZeroL*0.1f*d(0)); w.dotBR = sqrt(meterZeroR*0.1f*d(1));
        w.sL = binOf(slewL * (0.005f*(float)kBins)); w.sR = binOf(slewR * (0.005f*(float)kBins)); w.bL = binOf(bassL * (0.005f*(float)kBins)); w.bR = binOf(bassR * (0.005f*(float)kBins));
        if (++pos >= width) pos = 0; //the redraw at position 0 works nothing out
        w.scored = pos != 0; w.vol = w.line = 0.0f;
        if (w.scored) { outputVol = (sqrt(fmax(d(0),d(1)))+outputVol)*0.5; w.vol = (float)outputVol; const double blackLine = sqrt(departureZero * departureRMS * departureSlew)*(float)blackLineSize; w.line = (float)blackLine; }
    }
    return out;
}
void quickTrace(const Prep& song, const ScoreParams& s, Trace& out)
{
    float peakTrack[kBins + 2] = {}, slewTrack[kBins + 2] = {}, bassTrack[kBins + 2] = {}, weighPS[kBins], weighB[kBins]; const float dP = (float)s.decayPeak, dS = (float)s.decaySlew*(1.0f+0.0f), dB = (float)s.decayBass, cap = (float)s.binCap;
    for (int b = 0; b < kBins; ++b) { weighPS[b] = fmax(sin(((float)b/(float)kBins)*(float)s.curvePS),0.0f); weighB[b] = fmax(sin(((float)b/(float)kBins)*(float)s.curveBass),0.0f); }
    out.v.clear(); out.v.reserve(song.w.size()*5);
    for (auto& w : song.w) {
        const int pL = binOf((w.pL-((180.0f-w.clip)*(float)s.clipWeight)) * (0.005f*(float)kBins)), pR = binOf((w.pR-((180.0f-w.clip)*(float)s.clipWeight)) * (0.005f*(float)kBins));
        if (pL) peakTrack[pL] += w.dotPL; if (pR) peakTrack[pR] += w.dotPR;
        if (w.sL) slewTrack[w.sL] += w.dotSL; if (w.sR) slewTrack[w.sR] += w.dotSR;
        if (w.bL) bassTrack[w.bL] += w.dotBL; if (w.bR) bassTrack[w.bR] += w.dotBR;
        float peakScore = 0.0f, slewScore = 0.0f, bassScore = 0.0f;
        for (int b = 0; b < kBins; ++b) {
            peakTrack[b] = fmax(fmin(peakTrack[b]-dP, cap),0.0f); if (peakTrack[b] != 0.0f) peakScore += (float)sin(peakTrack[b]) * weighPS[b];
            slewTrack[b] = fmax(fmin(slewTrack[b]-dS, cap),0.0f); if (slewTrack[b] != 0.0f) slewScore += (float)sin(slewTrack[b]) * weighPS[b];
            bassTrack[b] = fmax(fmin(bassTrack[b]-dB, cap),0.0f); if (bassTrack[b] != 0.0f) bassScore += (float)sin(bassTrack[b]) * weighB[b];
        }
        if (w.scored) out.v.insert(out.v.end(), {peakScore, slewScore, bassScore, w.vol, w.line});
    }
}
void parallel(size_t n, const std::function<void(size_t)>& f) { spread(n, f); }
juce::String LiveSong::grade(const std::vector<std::string>& names, const std::vector<float>& values, bool matched, const ScoreParams& s)
{
    std::vector<double> now; for (auto& p : scoreParamInfo()) if (p.level == 1 && p.member != &ScoreParams::blackLine && p.member != &ScoreParams::numSize && p.member != &ScoreParams::numPower) now.push_back(s.*(p.member)); //what the meters hear with; the rest is worked out from the trace
    const bool other = from != values.data() || wasMatched != matched || prep.w.empty();
    if (other || now != heard) { //(the clip level is part of the preparation, so that slider does everything again: still only a few milliseconds)
        static const size_t clipAt = [] {size_t k = 0; for (auto& p : scoreParamInfo()) if (p.level == 1 && p.member != &ScoreParams::blackLine && p.member != &ScoreParams::numSize && p.member != &ScoreParams::numPower) {if (p.member == &ScoreParams::clipLevel) return k; ++k;} return k;}();
        if (other || clipAt >= now.size() || clipAt >= heard.size() || now[clipAt] < heard[clipAt] || now[clipAt] > heard[clipAt]) prep = matched ? prepare(names, levelMatched(names, values), s) : prepare(names, values, s);
        quickTrace(prep, s, trace); heard = now; from = values.data(); wasMatched = matched; line = ScoreParams().blackLine; //(prepare() always uses the line's own size, see there)
    }
    if (trace.windows() == 0) return {};
    const double number = fastScore(trace, s, line).number; return number < 1000.0 ? juce::String((int)std::max(1.45, number)) : juce::String();
}
struct Dial { const char* name; double ScoreParams::*m; double lo, hi; bool log; };
static const std::vector<Dial>& dials()
{
    static const std::vector<Dial> d = {{"memory_peak", &ScoreParams::decayPeak, 0.008, 0.8, true}, {"memory_slew", &ScoreParams::decaySlew, 0.008, 0.8, true}, {"memory_bass", &ScoreParams::decayBass, 0.008, 0.8, true},
        {"cloud_full", &ScoreParams::binCap, 0.5, 3.1, false}, {"curve_peak_slew", &ScoreParams::curvePS, 0.6, 3.14159, false}, {"curve_bass", &ScoreParams::curveBass, 0.6, 4.5, false}, {"clip_weight", &ScoreParams::clipWeight, 0.0, 4.0, false}};
    return d;
}
const std::vector<double ScoreParams::*>& listening() { static const std::vector<double ScoreParams::*> v = [] {std::vector<double ScoreParams::*> o; for (auto& d : dials()) o.push_back(d.m); return o;}(); return v; }

//what is read from every song at every try
static const char* const kRead[] = {"grade", "energy", "match", "build", "spread", "peak_mean", "slew_mean", "bass_mean", "peak_swing", "slew_swing", "bass_swing", "peak_moves", "slew_moves", "bass_moves", "balance_mean", "balance_swing", "balance_moves", "spread_of_three"};
static constexpr int kReads = 18;
static void readTrace(const Trace& t, double* o)
{
    for (int i = 0; i < kReads; ++i) o[i] = std::nan(""); const size_t n = t.windows(); if (n < 200) return;
    const ScoreParams s; const Parts p = fastScore(t, s); o[0] = -p.number; o[1] = p.energy; o[2] = p.match; o[3] = p.build; o[4] = p.spread;
    double m[5] = {}, q[5] = {}, mv[5] = {}, last[5] = {}, block[5] = {}; size_t blocks = 0; int in = 0; const float gp = (float)s.gainPeak, gb = (float)s.gainBass, ge = (float)s.gradeExp;
    for (size_t w = 0; w < n; ++w) {
        const float* v = &t.v[5*w]; const float P = std::pow(v[0], ge)*gp, S = std::pow(v[1], ge)*(float)(s.gainSlew - v[3]), Z = std::pow(v[2], ge)*gb;
        double x[5] = {v[0], v[1], v[2], v[4]*0.618033988749894/std::sqrt((std::fabs(P - S) + 1.0)*(std::fabs(Z - S) + 1.0)*(std::fabs(P - Z) + 1.0)), std::max({P, S, Z}) - std::min({P, S, Z})};
        for (int i = 0; i < 5; ++i) {if (!std::isfinite(x[i])) x[i] = 0; m[i] += x[i]; q[i] += x[i]*x[i]; block[i] += x[i];}
        if (++in == 23) { for (int i = 0; i < 5; ++i) {block[i] /= 23; if (blocks) mv[i] += std::fabs(block[i] - last[i]); last[i] = block[i]; block[i] = 0;} ++blocks; in = 0; } //about a second
    }
    double cv[5], mo[5]; for (int i = 0; i < 5; ++i) {m[i] /= (double)n; const double u = std::max(m[i], 1.0e-9); cv[i] = std::sqrt(std::max(0.0, q[i]/(double)n - m[i]*m[i]))/u; mo[i] = blocks > 1 ? mv[i]/(double)(blocks - 1)/u : 0;}
    for (int i = 0; i < 3; ++i) {o[5+i] = m[i]; o[8+i] = cv[i]; o[11+i] = mo[i];} o[14] = m[3]; o[15] = cv[3]; o[16] = mo[3]; o[17] = m[4];
}
static double swingOf(const Trace& t) { double m = 0, q = 0; const double n = (double)t.windows(); if (n < 200) return std::nan(""); for (size_t w = 0; w < t.windows(); ++w) {const double x = t.v[5*w+4]; m += x; q += x*x;} m /= n; return m > 0 ? std::sqrt(std::max(0.0, q/n - m*m))/m : std::nan(""); }

//================================================================ a few hundred measurements of a song
namespace {
struct Series { const char* name; std::vector<double> x; };
const char* const kSeries[] = {"peak", "sides", "slew", "rms", "crest", "bright", "low", "low_sides", "low_avg", "slew_avg", "dep_low", "dep_rms", "dep_slew", "punch_score", "detail_score", "foundation_score", "energy_line", "balance_line"};
const char* const kStats[] = {"mean", "sd", "p10", "p50", "p90", "move_02s", "move_05s", "move_2s", "move_8s", "move_30s", "rises_05s", "rises_8s", "sections", "start", "end", "top_at", "trend", "holds"};
const char* const kPairs[] = {"peak~low", "peak~bright", "rms~crest", "punch~detail", "punch~foundation", "detail~foundation", "peak~balance", "low~bright", "peak~energy"};
const char* const kOther[] = {"beat_strength", "beat_s", "beat_x2", "beat_x4", "beat_detail", "hits_per_s", "hit_evenness", "quiet_12", "quiet_24", "fade_s", "intro_s", "top_8s", "changes_per_min", "comes_back", "early_top", "music_s"};
constexpr int kSeriesN = 18, kStatsN = 18, kPairsN = 9, kOtherN = 16;
double meanOf(const std::vector<double>& v, size_t a, size_t b) { b = std::min(b, v.size()); if (a >= b) return std::nan(""); double s = 0; for (size_t i = a; i < b; ++i) s += v[i]; return s/(double)(b - a); }
double corr(const std::vector<double>& a, const std::vector<double>& b) { const size_t n = std::min(a.size(), b.size()); double ma = meanOf(a, 0, n), mb = meanOf(b, 0, n), ab = 0, aa = 0, bb = 0; for (size_t i = 0; i < n; ++i) {const double x = a[i] - ma, y = b[i] - mb; ab += x*y; aa += x*x; bb += y*y;} return aa > 0 && bb > 0 ? ab/std::sqrt(aa*bb) : 0; }
std::vector<double> blocks(const std::vector<double>& v, size_t k) { std::vector<double> o; for (size_t i = 0; i + k <= v.size(); i += k) o.push_back(meanOf(v, i, i + k)); return o; }
}
const std::vector<std::string>& songFeatureNames()
{
    static const std::vector<std::string> n = [] { std::vector<std::string> o; for (auto* s : kSeries) for (auto* t : kStats) o.push_back(std::string(s) + "_" + t); for (auto* p : kPairs) o.push_back(p); for (auto* p : kOther) o.push_back(p); return o; }();
    return n;
}
std::vector<double> songFeatures(const std::vector<std::string>& names, const std::vector<float>& values, const Trace& chris)
{
    std::vector<double> out(songFeatureNames().size(), std::nan("")); const size_t k = names.size(); if (k == 0) return out;
    auto col = [&](const char* n) { const auto f = std::find(names.begin(), names.end(), n); return f == names.end() ? (size_t)9999 : (size_t)(f - names.begin()); };
    const size_t c[] = {col("PEAK_LEFT"), col("PEAK_RIGHT"), col("SLEW_LEFT"), col("SLEW_RIGHT"), col("ZERO_LEFT"), col("ZERO_RIGHT"), col("BRMS_LEFT"), col("BRMS_RIGHT"), col("BZER_LEFT"), col("BZER_RIGHT"), col("BSLW_LEFT"), col("BSLW_RIGHT"), col("DZER_LEFT"), col("DZER_RIGHT"), col("DRMS_LEFT"), col("DRMS_RIGHT"), col("DSLW_LEFT"), col("DSLW_RIGHT")};
    for (size_t x : c) if (x == 9999) return out;
    std::vector<Series> s; for (auto* n : kSeries) s.push_back({n, {}});
    const size_t n = values.size()/k; auto dB = [](double v, double mul, double floor) {return std::max(floor, mul*std::log10(std::max(v, 1.0e-9)));}; auto lg = [](double v) {return std::log10(std::max(std::fabs(v), 1.0e-7));};
    std::vector<double> pk(n); for (size_t i = 0; i < n; ++i) pk[i] = dB(std::max(values[i*k + c[0]], values[i*k + c[1]]), 40, -72);
    std::vector<double> sorted = pk; std::sort(sorted.begin(), sorted.end()); if (n < 700) return out; const double loud = sorted[n*95/100]; if (loud < -60) return out;
    size_t a = 0, b = n; while (a < n && pk[a] < loud - 40) ++a; while (b > a && pk[b-1] < loud - 40) --b; if (b - a < 700) return out; //(silence before and after does not count; half a minute of music at least)
    const ScoreParams sp; const float gp = (float)sp.gainPeak, gb = (float)sp.gainBass, ge = (float)sp.gradeExp; const size_t width = (size_t)sp.width; const size_t tn = chris.windows();
    for (size_t i = a; i < b; ++i) {
        const float* v = &values[i*k]; const double PL = v[c[0]], PR = v[c[1]], S = std::max(v[c[2]], v[c[3]]), ZL = std::max(1.0f, v[c[4]]), ZR = std::max(1.0f, v[c[5]]), R = std::max(v[c[6]], v[c[7]]);
        const double sl = dB(S, 20, -80), rm = dB(R, 20, -72); double x[kSeriesN] = {pk[i], std::min(40.0, std::fabs(dB(PL, 40, -72) - dB(PR, 40, -72))), sl, rm, pk[i] - rm, sl - pk[i], 0.5*(std::log2(ZL) + std::log2(ZR)), std::fabs(std::log2(ZL) - std::log2(ZR)),
            std::log2(std::max(1.0f, std::max(v[c[8]], v[c[9]]))), dB(std::max(v[c[10]], v[c[11]]), 20, -80), lg(std::max(v[c[12]], v[c[13]])), lg(std::max(v[c[14]], v[c[15]])), lg(std::max(v[c[16]], v[c[17]]))};
        const size_t w = std::min(i - (i + 1)/width, tn > 0 ? tn - 1 : 0); //the trace has no entry for the window at the edge of the screen
        if (tn > 0) { const float* t = &chris.v[5*w]; const float P = std::pow(t[0], ge)*gp, Q = std::pow(t[1], ge)*(float)(sp.gainSlew - t[3]), Z = std::pow(t[2], ge)*gb; x[13] = t[0]; x[14] = t[1]; x[15] = t[2]; x[16] = t[4]; x[17] = t[4]*0.618033988749894/std::sqrt((std::fabs(P - Q) + 1.0)*(std::fabs(Z - Q) + 1.0)*(std::fabs(P - Z) + 1.0)); }
        for (int q = 0; q < kSeriesN; ++q) s[(size_t)q].x.push_back(std::isfinite(x[q]) ? x[q] : 0.0);
    }
    size_t o = 0; const size_t m = b - a;
    for (auto& q : s) {
        const auto& x = q.x; auto srt = x; std::sort(srt.begin(), srt.end()); const double mean = meanOf(x, 0, m); double var = 0; for (double v : x) var += (v - mean)*(v - mean);
        out[o++] = mean; out[o++] = std::sqrt(var/(double)m); out[o++] = srt[m/10]; out[o++] = srt[m/2]; out[o++] = srt[m*9/10];
        double risesFast = 0, risesSlow = 0; std::vector<double> eight, half;
        for (size_t len : {4, 12, 47, 188, 703}) { const auto y = blocks(x, len); double mv = 0, up = 0; for (size_t i = 1; i < y.size(); ++i) {mv += std::fabs(y[i] - y[i-1]); up += y[i] > y[i-1];} const double g = (double)std::max<size_t>(1, y.size() - 1); out[o++] = y.size() > 1 ? mv/g : std::nan(""); if (len == 12) {risesFast = up/g; half = y;} if (len == 188) {risesSlow = up/g; eight = y;} }
        out[o++] = risesFast; out[o++] = risesSlow; double es = 0; const double em = meanOf(eight, 0, eight.size()); for (double v : eight) es += (v - em)*(v - em); out[o++] = std::sqrt(es/(double)std::max<size_t>(1, eight.size()));
        out[o++] = meanOf(x, 0, (size_t)(15*kPerSecond)) - mean; out[o++] = meanOf(x, m - std::min(m, (size_t)(20*kPerSecond)), m) - mean;
        out[o++] = eight.empty() ? std::nan("") : (double)(std::max_element(eight.begin(), eight.end()) - eight.begin())/(double)std::max<size_t>(1, eight.size() - 1);
        double sxy = 0, sxx = 0; for (size_t i = 0; i < half.size(); ++i) {const double t = (double)i/(double)half.size() - 0.5; sxy += t*(half[i] - mean); sxx += t*t;} out[o++] = sxx > 0 ? sxy/sxx : 0;
        { std::vector<double> u(half.begin(), half.end() - 1), v(half.begin() + 1, half.end()); out[o++] = corr(u, v); }
    }
    const int pairs[kPairsN][2] = {{0,6}, {0,5}, {3,4}, {13,14}, {13,15}, {14,15}, {0,17}, {6,5}, {0,16}}; for (auto& p : pairs) out[o++] = corr(s[(size_t)p[0]].x, s[(size_t)p[1]].x);
    //the beat: how alike the jumps in level are one beat later
    auto beat = [&](const std::vector<double>& x, std::vector<double>& on, double& strength, size_t& lag) {
        on.assign(m, 0); for (size_t i = 1; i < m; ++i) on[i] = std::min(12.0, std::max(0.0, x[i] - x[i-1])); const double mean = meanOf(on, 0, m); for (double& v : on) v -= mean;
        double zero = 1.0e-9; for (double v : on) zero += v*v; strength = 0; lag = 12; auto at = [&](size_t l) {double r = 0; for (size_t i = l; i < m; ++i) r += on[i]*on[i-l]; return r/zero;};
        for (size_t l = 7; l <= 28; ++l) {const double r = at(l); if (r > strength) {strength = r; lag = l;}} };
    std::vector<double> on, on2; double st = 0, st2 = 0; size_t lag = 12, lag2 = 12; beat(s[0].x, on, st, lag); beat(s[2].x, on2, st2, lag2);
    double zero = 1.0e-9; for (double v : on) zero += v*v; auto near = [&](size_t mul) {double best = 0; for (size_t l = lag*mul - mul; l <= lag*mul + mul; ++l) {double r = 0; for (size_t i = l; i < m; ++i) r += on[i]*on[i-l]; best = std::max(best, r/zero);} return best;};
    out[o++] = st; out[o++] = (double)lag/kPerSecond; out[o++] = near(2); out[o++] = near(4); out[o++] = st2;
    { std::vector<double> gaps; size_t lastHit = 0; int hitsN = 0; for (size_t i = 1; i < m; ++i) if (s[0].x[i] - s[0].x[i-1] > 3.0) {if (hitsN++ > 0) gaps.push_back((double)(i - lastHit)); lastHit = i;} const double secs = (double)m/kPerSecond; out[o++] = hitsN/secs; const double gm = gaps.empty() ? 1 : meanOf(gaps, 0, gaps.size()); double gv = 0; for (double g : gaps) gv += (g - gm)*(g - gm); out[o++] = gaps.size() > 5 ? std::sqrt(gv/(double)gaps.size())/gm : std::nan(""); }
    { auto srt = s[0].x; std::sort(srt.begin(), srt.end()); const double p90 = srt[m*9/10], mid = srt[m/2]; double q12 = 0, q24 = 0; for (double v : s[0].x) {q12 += v < p90 - 12; q24 += v < p90 - 24;} out[o++] = q12/(double)m; out[o++] = q24/(double)m;
      const auto two = blocks(s[0].x, 47); size_t last = two.size(), first = 0; while (last > 0 && two[last-1] < mid - 6) --last; while (first < two.size() && two[first] < mid - 3) ++first; out[o++] = 2.0*(double)(two.size() - last); out[o++] = 2.0*(double)first; }
    { const auto e = blocks(s[3].x, 188), br = blocks(s[5].x, 188), lo = blocks(s[6].x, 188); auto srt = e; std::sort(srt.begin(), srt.end()); out[o++] = srt.back() - srt[srt.size()/2]; double ch = 0; for (size_t i = 1; i < e.size(); ++i) ch += std::fabs(e[i] - e[i-1]) > 1.5; out[o++] = ch/((double)m/kPerSecond/60.0);
      //comes back: how close each 8 seconds is to an earlier part that is not next to it, against how different two parts usually are
      auto dist = [&](size_t i, size_t j) {const double x = (e[i] - e[j])/3.0, y = (br[i] - br[j])/3.0, z = (lo[i] - lo[j])/0.5; return std::sqrt(x*x + y*y + z*z);}; double back = 0, all = 0; int nb = 0, na = 0;
      for (size_t i = 3; i < e.size(); ++i) {double best = 1.0e9; for (size_t j = 0; j + 2 < i; ++j) {const double d = dist(i, j); best = std::min(best, d); all += d; ++na;} back += best; ++nb;} out[o++] = nb > 2 && all > 0 ? (back/nb)/(all/na) : std::nan("");
      const auto top = std::max_element(e.begin(), e.end()) - e.begin(); double firstLoud = (double)top; for (size_t i = 0; i < e.size(); ++i) if (e[i] > srt.back() - 1.0) {firstLoud = (double)i; break;} out[o++] = firstLoud*8.0; }
    out[o++] = (double)m/kPerSecond;
    return out;
}

//================================================================ the search
bool deepKeptAside(const juce::String& artist)
{
    auto a = artist.toLowerCase(); for (auto* cut : {" feat", " & ", ",", " and ", " with ", " ft"}) if (a.indexOf(cut) > 0) a = a.upToFirstOccurrenceOf(cut, false, false);
    juce::uint64 h = 1469598103934665603ull; for (auto c : a.trim().toStdString()) {h ^= (unsigned char)c; h *= 1099511628211ull;} h ^= h >> 33; h *= 0xff51afd7ed558ccdull; h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ull; h ^= h >> 33; return (h & 1) != 0;
}
//rank inside the five years, 0-1
static std::vector<double> ranked(const std::vector<int>& block, const std::vector<double>& v)
{
    std::map<int, std::vector<size_t>> g; for (size_t i = 0; i < v.size(); ++i) if (std::isfinite(v[i])) g[block[i]].push_back(i);
    std::vector<double> o(v.size(), std::nan("")); for (auto& [b, ix] : g) { std::sort(ix.begin(), ix.end(), [&](size_t x, size_t y) {return v[x] < v[y];}); for (size_t i = 0; i < ix.size();) { size_t j = i; while (j < ix.size() && v[ix[j]] == v[ix[i]]) ++j; for (size_t q = i; q < j; ++q) o[ix[q]] = (0.5*(double)(i + j - 1) + 0.5)/(double)ix.size(); i = j; } }
    return o;
}
DeepResult deepSearch(const std::vector<DeepSong>& songs, const juce::StringArray& infoNames, const juce::File& folder, int tries, std::function<void(double, const juce::String&)> progress, std::function<int()> shouldStop)
{
    DeepResult r; const size_t n = songs.size(); std::vector<Prep> prep(n); std::vector<double> swing(n, std::nan("")); std::vector<std::vector<double>> wide(n); std::atomic<size_t> done{0}; std::mutex lock; const ScoreParams chris;
    auto matched = [&](size_t i) {return levelMatched(*songs[i].names, songs[i].values());};
    //1. every song once: the wide measurements, and what the search needs
    spread(n, [&](size_t i) {
        if (!shouldStop()) try { const auto v = matched(i); auto p = prepare(*songs[i].names, v); Trace t; quickTrace(p, chris, t); wide[i] = songFeatures(*songs[i].names, v, t); for (double x : cubeMeasures(*songs[i].names, songs[i].values())) wide[i].push_back(x); /*(the cube, from the real levels: CubeShape.h)*/ if (songs[i].side >= 0) {swing[i] = swingOf(t); prep[i] = std::move(p);} } catch (...) {} //one damaged track must never take the app down
        const size_t d = ++done; if (d % 16 == 0) {const std::lock_guard<std::mutex> g(lock); progress(0.2*(double)d/(double)n, "Measuring every song: " + juce::String((int)d) + " of " + juce::String((int)n));}
    });
    if (shouldStop()) {r.stopped = true; r.problem = "Stopped while it was still measuring. Nothing was saved."; return r;}
    std::vector<size_t> seen, kept; for (size_t i = 0; i < n; ++i) if (songs[i].side >= 0 && prep[i].w.size() > 200) (deepKeptAside(songs[i].artist.trim().isEmpty() ? songs[i].id : songs[i].artist) ? kept : seen).push_back(i);
    r.searched = (int)seen.size(); r.kept = (int)kept.size();

    using Reads = std::vector<std::array<double, kReads>>;
    auto readAll = [&](const std::vector<size_t>& in, const ScoreParams& s) { Reads o(in.size()); spread(in.size(), [&](size_t q) {thread_local Trace t; quickTrace(prep[in[q]], s, t); readTrace(t, o[q].data());}); return o; };
    auto split = [&](const std::vector<size_t>& in, const std::vector<double>& v) { std::vector<Sample> x; for (size_t q = 0; q < in.size(); ++q) x.push_back({blockOf(songs[in[q]].year), songs[in[q]].side, v[q]}); return compare(x); };
    auto column = [&](const Reads& a, int k) {std::vector<double> v(a.size()); for (size_t q = 0; q < a.size(); ++q) v[q] = a[q][(size_t)k]; return v;};
    auto move = [&](const std::vector<size_t>& in, const Reads& a) { //swing, less climbing, plus punch: what told the hits apart so far. The swing itself does not depend on how the meters listen
        std::vector<int> b(in.size()); std::vector<double> sw(in.size()); for (size_t q = 0; q < in.size(); ++q) {b[q] = blockOf(songs[in[q]].year); sw[q] = swing[in[q]];}
        const auto x = ranked(b, sw), y = ranked(b, column(a, 3)), z = ranked(b, column(a, 5)); std::vector<double> o(in.size()); for (size_t q = 0; q < o.size(); ++q) o[q] = x[q] - y[q] + z[q]; return split(in, o); };

    Table log; log.header = juce::StringArray{"try", "aim"}; for (auto& d : dials()) log.header.add(d.name); log.header.add("recipe"); for (auto* k : kRead) log.header.add(k);
    auto note = [&](const juce::String& name, const juce::String& aim, const ScoreParams& s, const Split& mv, const std::vector<Split>& each) { juce::StringArray c{name, aim}; for (auto& d : dials()) c.add(juce::String(s.*(d.m), 5)); c.add(juce::String(mv.share, 4)); for (auto& e : each) c.add(juce::String(e.share, 4)); log.rows.push_back(c); };
    auto eachOf = [&](const std::vector<size_t>& in, const Reads& a) {std::vector<Split> o; for (int k = 0; k < kReads; ++k) o.push_back(split(in, column(a, k))); return o;};

    int big = 0, small = 0; for (size_t i : seen) (songs[i].side == 1 ? big : small)++; const bool enough = big >= 20 && small >= 20 && kept.size() >= 40;
    if (!enough) r.problem = "Too few chart songs in use for the search (it needs about a hundred). The measurements of every song are saved.";
    else {
        struct Best { ScoreParams s; double share = -1; }; Best g, m; std::mt19937 rng(20261230); std::uniform_real_distribution<double> u(0, 1); std::normal_distribution<double> nd(0, 1);
        for (int t = 0; t <= tries && !shouldStop(); ++t) {
            ScoreParams s; juce::String aim = "chris";
            if (t > 0 && t <= tries*2/5) { aim = "random"; for (auto& d : dials()) s.*(d.m) = d.log ? d.lo*std::pow(d.hi/d.lo, u(rng)) : d.lo + (d.hi - d.lo)*u(rng); }
            else if (t > 0) { const bool forGrade = t % 3 == 0; aim = forGrade ? "grade" : "recipe"; s = forGrade ? g.s : m.s; const double size = 0.25*std::pow(0.2, (double)(t - tries*2/5)/std::max(1.0, tries*0.6)); //smaller and smaller steps from the best so far, a few settings at a time
                for (auto& d : dials()) if (u(rng) < 0.5) { const double v = d.log ? std::log((s.*(d.m))/d.lo)/std::log(d.hi/d.lo) : (s.*(d.m) - d.lo)/(d.hi - d.lo), x = juce::jlimit(0.0, 1.0, v + size*nd(rng)); s.*(d.m) = d.log ? d.lo*std::pow(d.hi/d.lo, x) : d.lo + (d.hi - d.lo)*x; } }
            const auto a = readAll(seen, s); const auto each = eachOf(seen, a); const auto mv = move(seen, a); note(juce::String(t), aim, s, mv, each); r.tries = t;
            if (each[0].share > g.share) g = {s, each[0].share}; if (mv.share > m.share) m = {s, mv.share};
            progress(0.2 + 0.78*(double)t/(double)tries, "Trying other ways to listen: " + juce::String(t) + " of " + juce::String(tries) + ", best so far " + juce::String(100*m.share, 1) + "%");
        }
        r.stopped = shouldStop() != 0; if (shouldStop() == 2) {r.problem = "Stopped."; return r;}
        if (m.share >= 0) { //the one look at the songs kept aside
            progress(0.98, "Testing the best on the songs kept aside"); r.bestGrade = g.s; r.bestMove = m.s; r.gradeSeen = g.share; r.moveSeen = m.share; const auto a = readAll(kept, chris), b = readAll(kept, g.s), c = readAll(kept, m.s);
            const auto ea = eachOf(kept, a), eb = eachOf(kept, b), ec = eachOf(kept, c); r.gradeChris = ea[0]; r.gradeBest = eb[0]; r.moveChris = move(kept, a); r.moveBest = move(kept, c); note("kept aside", "chris", chris, r.moveChris, ea); note("kept aside", "best grade", g.s, move(kept, b), eb); note("kept aside", "best recipe", m.s, r.moveBest, ec);
            const auto w1 = readAll(seen, g.s), w2 = readAll(seen, m.s); auto put = [&](const std::vector<size_t>& in, const Reads& x, const Reads& y) {for (size_t q = 0; q < in.size(); ++q) {auto& w = wide[in[q]]; if (w.empty()) continue; for (double v : x[q]) w.push_back(v); for (double v : y[q]) w.push_back(v);}}; put(seen, w1, w2); put(kept, b, c);
            //are the quick scores still Chris's, with these settings?
            std::vector<double> off(8, 0.0); const auto ver = tunableVersionId(); spread(off.size(), [&](size_t q) { if (shouldStop() == 2) return; const size_t i = kept[(q*37) % kept.size()]; const auto v = matched(i); for (const ScoreParams* s : {&chris, (const ScoreParams*)&m.s}) { const Trace real = traceOf(ver, 96000, *songs[i].names, v, *s); Trace fast; quickTrace(prep[i], *s, fast); double x[kReads], y[kReads]; readTrace(real, x); readTrace(fast, y); for (int k = 1; k < 8; ++k) if (std::isfinite(x[k])) off[q] = std::max(off[q], std::fabs(x[k] - y[k])/std::max(1.0e-6, std::fabs(x[k]))); if (real.windows() != fast.windows()) off[q] = 1.0; } });
            r.fastError = *std::max_element(off.begin(), off.end());
        }
    }
    if (shouldStop() == 2) {r.problem = "Stopped."; return r;}
    progress(0.99, "Saving the files");
    if (folder != juce::File()) {
        Table t; t.header = juce::StringArray{"id"}; t.header.addArray(infoNames); for (auto* x : {"side", "kept_aside"}) t.header.add(x); for (auto* names : {&songFeatureNames(), &cubeNames()}) for (auto& x : *names) t.header.add(x); for (auto* w : {"g_", "r_"}) for (auto* k : kRead) t.header.add(juce::String(w) + k);
        auto num = [](double v) {if (!std::isfinite(v)) return juce::String(); char b[32]; std::snprintf(b, sizeof b, "%.4g", v); return juce::String(b);};
        for (size_t i = 0; i < n; ++i) { if (wide[i].empty()) continue; juce::StringArray c{songs[i].id}; c.addArray(songs[i].info); c.add(juce::String(songs[i].side)); c.add(deepKeptAside(songs[i].artist.trim().isEmpty() ? songs[i].id : songs[i].artist) ? "1" : "0"); for (double v : wide[i]) c.add(num(v)); while (c.size() < t.header.size()) c.add({}); t.rows.push_back(std::move(c)); }
        r.saved = t.save(folder.getChildFile("deep-songs.csv")); if (!log.rows.empty()) r.saved = log.save(folder.getChildFile("deep-tries.csv")) && r.saved;
        juce::String x; auto pct = [](const Split& s) {return juce::String(100*s.share, 1) + "% (+-" + juce::String(200*s.error, 1) + ")";};
        x << "Deep search, " << juce::Time::getCurrentTime().toString(true, true) << "\r\n" << (int)n << " songs measured, " << r.searched << " searched, " << r.kept << " kept aside, " << r.tries << " tries" << (r.stopped ? " (stopped early)" : "") << "\r\n";
        if (r.problem.isNotEmpty()) x << r.problem << "\r\n"; else { x << "On the songs kept aside, the bigger hit has the better value in\r\n  swing, build and punch:  Chris's listening " << pct(r.moveChris) << ",  best found " << pct(r.moveBest) << "   (while searching " << juce::String(100*r.moveSeen, 1) << "%)\r\n  Chris's grade:           Chris's listening " << pct(r.gradeChris) << ",  best found " << pct(r.gradeBest) << "   (while searching " << juce::String(100*r.gradeSeen, 1) << "%)\r\nQuick scores against Chris's real ones: largest difference " << juce::String(100*r.fastError, 4) << "%\r\n"; }
        folder.getChildFile("deep-result.txt").replaceWithText(x);
    }
    return r;
}

int deepSearchTest()
{
    int bad = 0; auto check = [&](bool ok, const juce::String& what) { if (!ok) {++bad; std::cout << "FAIL: " << what << "\n";} };
    const std::vector<std::string> names{"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT", "BSLW_LEFT", "BSLW_RIGHT", "BZER_LEFT", "BZER_RIGHT", "BRMS_LEFT", "BRMS_RIGHT", "DSLW_LEFT", "DSLW_RIGHT", "DZER_LEFT", "DZER_RIGHT", "DRMS_LEFT", "DRMS_RIGHT"};
    auto song = [&](unsigned seed, int n, double loud, double lift) { //a beat, sections, quiet gaps, clipping when loud; lift: how much the second half is brighter and busier
        std::mt19937 rng(seed); std::uniform_real_distribution<float> u(0, 1); std::vector<float> v; const int beatLen = 9 + (int)(seed % 7);
        for (int w = 0; w < n; ++w) { const bool gap = w % 900 < 25; const double part = (w/330) % 2 ? 1.0 : 0.7, late = 1.0 + lift*(double)w/n; const float hit = w % beatLen < 2 ? 1.0f : 0.55f + 0.25f*u(rng), e = gap ? 0.0f : (float)std::min(1.02, loud*part*hit);
            for (int side = 0; side < 1; ++side) { const float s = e*e*(float)(0.05 + 0.4*late*u(rng)), z = gap ? 0.0f : 40.0f + 1500.0f*u(rng)*u(rng), f = 0.9f + 0.1f*u(rng);
                v.insert(v.end(), {std::sqrt(e), std::sqrt(e*f), s, s*f, z, z*f, 0.03f*e, 0.03f*e*f, 70.0f + 90.0f*u(rng), 70.0f + 90.0f*u(rng), 0.25f*e, 0.25f*e*f, 0.05f*(u(rng) - 0.5f)*e, 0.05f*(u(rng) - 0.5f)*e, 60.0f*u(rng), 60.0f*u(rng), 0.2f*e*(u(rng) - 0.3f), 0.2f*e*(u(rng) - 0.3f)}); } }
        return v; };
    { //1. the quick scores are Chris's, with his listening and with others
        double worst = 0; std::mt19937 rng(5); std::uniform_real_distribution<double> u(0, 1); const auto ver = tunableVersionId(); double real = 0, quick = 0;
        for (int k = 0; k < 6; ++k) { const auto v = song((unsigned)k + 1, k < 2 ? 700 : 2700, 0.25 + 0.17*k, 0.5); const auto p = prepare(names, v);
            LiveSong live; for (int t = 0; t < 4; ++t) { ScoreParams s; if (t) for (auto& d : dials()) s.*(d.m) = d.log ? d.lo*std::pow(d.hi/d.lo, 0.25 + 0.7*u(rng)) : d.lo + (d.hi - d.lo)*u(rng); if (t == 3) {s.clipLevel = 184 + 3*k; s.gainSlew = 2.1; s.buildPower = -2; s.numPower = 0.7;} const auto t0 = juce::Time::getMillisecondCounterHiRes(); const Trace a = traceOf(ver, 96000, names, v, s); const auto t1 = juce::Time::getMillisecondCounterHiRes(); Trace b; quickTrace(t == 3 ? prepare(names, v, s) : p, s, b); real += t1 - t0; quick += juce::Time::getMillisecondCounterHiRes() - t1;
                { ScoreParams& P = scoreParams(); const ScoreParams keep = P; P = s; auto run = createTunableRun(ver, 96000, 1); const auto m = levelMatched(names, v); for (size_t w = 0; w + names.size() <= m.size(); w += names.size()) run->feedWindow(names, &m[w]); P = keep; const juce::String chris(run->result().grade), mine = live.grade(names, v, true, s); check(chris == mine, "live grade \"" + mine + "\" = Chris's \"" + chris + "\" (song " + juce::String(k) + ", settings " + juce::String(t) + ")"); }
                check(a.windows() == b.windows() && a.windows() > 600, "the same windows are scored"); double off = 0; for (size_t i = 0; i < std::min(a.v.size(), b.v.size()); ++i) {const double x = a.v[i], y = b.v[i]; if (std::isfinite(x) != std::isfinite(y)) off = 1; else if (std::isfinite(x)) off = std::max(off, std::fabs(x - y)/std::max(1.0, std::fabs(x)));}
                worst = std::max(worst, t == 0 ? off : 0.0); check(off < (t == 0 ? 1.0e-5 : 0.2), "quick scores = Chris's (song " + juce::String(k) + ", listening " + juce::String(t) + ", off by " + juce::String(off, 6) + ")"); double x[kReads], y[kReads]; readTrace(a, x); readTrace(b, y); for (int q = 1; q < kReads; ++q) check(!(std::fabs(x[q] - y[q]) > 0.01*std::max(0.05, std::fabs(x[q]))), juce::String("quick ") + kRead[q] + " " + juce::String(y[q], 5) + " = " + juce::String(x[q], 5) + " (listening " + juce::String(t) + ")"); } }
        { const auto v = song(9, 4700, 0.9, 0.5); LiveSong live; ScoreParams s; live.grade(names, v, true, s); double t[3]; double ScoreParams::* const move[3] = {&ScoreParams::gainPeak, &ScoreParams::decayPeak, &ScoreParams::clipLevel}; for (int q = 0; q < 3; ++q) {const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int k = 0; k < 10; ++k) {s.*move[q] -= 0.01; live.grade(names, v, true, s);} t[q] = (juce::Time::getMillisecondCounterHiRes() - t0)/10;}
          std::cout << "Live grade of a 200 s song: " << juce::String(t[0], 2) << " ms for a weight, " << juce::String(t[1], 2) << " ms for ADVANCED, " << juce::String(t[2], 2) << " ms for the clip level\n"; }
        std::cout << "Quick scores: largest difference from Chris's " << worst << ", " << (int)(real/std::max(0.001, quick)) << " times quicker\n";
    }
    { //2. the measurements: all there, and the level does not matter for the movement
        const auto v = song(3, 2700, 0.6, 0.5); Trace t; quickTrace(prepare(names, v), ScoreParams(), t); const auto f = songFeatures(names, v, t); int none = 0; for (double x : f) none += !std::isfinite(x); check(f.size() == songFeatureNames().size() && none == 0, "every measurement of a normal song has a value (" + juce::String(none) + " without)");
        const auto at = [&](const char* n) {return f[(size_t)(std::find(songFeatureNames().begin(), songFeatureNames().end(), n) - songFeatureNames().begin())];}; check(std::fabs(at("beat_s") - (9 + 3)/kPerSecond) < 0.03, "the beat is found (" + juce::String(at("beat_s"), 3) + " s)"); check(std::fabs(at("music_s") - 2700/kPerSecond) < 3, "the length of the music");
        for (unsigned k = 0; k < 6; ++k) { //the hit target's beat and steady peaks, worked out window by window, are the ones that were found here
            const auto one = song(20 + k, 2300 + 200*(int)k, 0.5 + 0.07*k, 0.4); const auto m = levelMatched(names, one); Trace tr; quickTrace(prepare(names, m), ScoreParams(), tr); const auto g = songFeatures(names, m, tr); auto val = [&](const char* n) {return g[(size_t)(std::find(songFeatureNames().begin(), songFeatureNames().end(), n) - songFeatureNames().begin())];};
            mdhit::Live live; for (size_t w = 0; w + 18 <= one.size(); w += 18) live.window(one[w], one[w+1], one[w+2], one[w+3], one[w+4], one[w+5]); live.scored(0.3, 0.4); live.scored(0.2, 0.4); const auto r = live.get(); const double beat = (val("beat_strength") + val("beat_x2") + val("beat_x4"))/3;
            check(std::fabs(r.v[mdhit::kBeat] - beat) < 0.03 && std::fabs(r.v[mdhit::kTop] - val("peak_p90")) < 0.12, "live beat " + juce::String(r.v[mdhit::kBeat], 3) + " = " + juce::String(beat, 3) + ", live top " + juce::String(r.v[mdhit::kTop], 2) + " = " + juce::String(val("peak_p90"), 2)); }
        const auto none2 = songFeatures(names, std::vector<float>(names.size()*2000, 0.0f), Trace()); check(!std::isfinite(none2[0]), "silence has no measurements"); check(!std::isfinite(songFeatures(names, song(4, 300, 0.6, 0), Trace())[0]), "a jingle neither"); }
    //3. the search claims nothing in random songs, and finds a real difference on the songs kept aside
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("mdark-deep-test"); folder.deleteRecursively(); folder.createDirectory();
    auto run = [&](double lift) { auto data = std::make_shared<std::vector<std::vector<float>>>(); std::vector<DeepSong> s; auto nm = std::make_shared<const std::vector<std::string>>(names);
        for (int i = 0; i < 260; ++i) { DeepSong d; d.id = "s" + juce::String(i); d.artist = "Artist " + juce::String(i); d.year = 1960 + (i/2)*5 % 50; d.side = i % 2; data->push_back(song(100u + (unsigned)i, 900 + i % 200, 0.5 + 0.0015*(i % 97), i % 2 ? lift : 0.0)); d.names = nm; const size_t at = data->size() - 1; d.values = [data, at]() -> const std::vector<float>& {return (*data)[at];}; d.info = {juce::String(d.year)}; s.push_back(d); }
        return deepSearch(s, {"year"}, folder, 40, [](double, const juce::String&) {}, [] {return 0;}); };
    const auto luck = run(0.0), real = run(1.5); check(luck.problem.isEmpty() && std::fabs(luck.moveBest.share - 0.5) < 3.2*luck.moveBest.error && !luck.proven(), "nothing found in random songs (" + juce::String(luck.moveBest.share, 3) + ")"); check(luck.kept > 90 && luck.searched > 90, "about half are kept aside (" + juce::String(luck.kept) + " of 260)"); check(luck.fastError < 0.001 && real.fastError < 0.001, "the quick scores hold for what was found (" + juce::String(luck.fastError, 6) + ")");
    check(real.gradeBest.share > 0.7 || real.gradeBest.share < 0.3 || real.moveBest.share > 0.7 || real.moveBest.share < 0.3, "a real difference is seen on the songs kept aside (" + juce::String(real.gradeBest.share, 3) + ", " + juce::String(real.moveBest.share, 3) + ")");
    { Table t; check(t.load(folder.getChildFile("deep-songs.csv")) && t.rows.size() == 260 && t.header.size() == 4 + (int)songFeatureNames().size() + (int)cubeNames().size() + 2*kReads, "deep-songs.csv is complete"); check(t.load(folder.getChildFile("deep-tries.csv")) && t.rows.size() == 44, "deep-tries.csv has every try"); check(folder.getChildFile("deep-result.txt").loadFileAsString().contains("kept aside"), "deep-result.txt"); }
    std::cout << "Deep search: random songs " << luck.moveSeen << " while searching, " << luck.moveBest.share << " kept aside; planted " << real.moveBest.share << " / " << real.gradeBest.share << "\n"; folder.deleteRecursively();
    return bad;
}

}} // namespace

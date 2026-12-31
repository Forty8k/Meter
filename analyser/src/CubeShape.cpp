#include "CubeShape.h"
#include "LabHints.h"
#include <cmath>
#include <iostream>
#include <random>

namespace mdark { namespace hits {

const int cubeLengths[kCubeLengths] = {47, 94, 188, 375, 750};
namespace {
const char* const kLengthName[kCubeLengths] = {"_2s", "_4s", "_8s", "_16s", "_32s"};
const char* const kEach[] = {"volume", "volume_range", "hz_size", "db_size", "tone_size", "tilt_hz_db", "tilt_hz_tone", "tilt_db_tone", "step", "apart", "size_change", "form_change", "tilt_change"};
const char* const kWhole[] = {"hz", "db_under_top", "tone", "hz_size", "db_size", "tone_size", "volume", "tilt_hz_db", "tilt_hz_tone", "tilt_db_tone", "line_40", "line_80", "line_160", "line_400", "line_1k", "thick_40", "thick_80", "thick_160", "thick_400", "thick_1k", "line_slope", "red_hz", "red_hz_size", "red_under_100", "red_100_300", "red_300_1k", "red_over_1k"};
constexpr int kEachN = 13, kWholeN = 27, kCube = kEachN*kCubeLengths + kWholeN;
double middle(std::vector<double> v, double q = 0.5) { if (v.empty()) return std::nan(""); const size_t i = (size_t)std::min((double)(v.size() - 1), std::floor(q*(double)v.size())); std::nth_element(v.begin(), v.begin() + (long)i, v.end()); return v[i]; }
}

const std::vector<std::string>& cubeNames()
{
    static const std::vector<std::string> n = [] { std::vector<std::string> o; for (auto* w : kWhole) o.push_back(std::string("cube_") + w); for (auto* l : kLengthName) for (auto* e : kEach) o.push_back(std::string("cube_") + e + l); return o; }();
    jassert((int)n.size() == kCube); return n;
}

juce::String cubeSay(const CubeFind& f)
{
    if (f.name == "together") return "The best few together"; juce::String n = juce::String(f.name).fromFirstOccurrenceOf("cube_", false, false), len; for (int i = 0; i < kCubeLengths; ++i) if (n.endsWith(kLengthName[i])) {n = n.dropLastCharacters((int)juce::String(kLengthName[i]).length()); len = juce::String(kLengthName[i]).substring(1).replace("s", " s");}
    static const std::map<juce::String, juce::String> words{{"volume", "box volume"}, {"volume_range", "change of box volume, smallest to largest"}, {"hz_size", "Hz spread"}, {"db_size", "dB spread"}, {"tone_size", "tone spread"}, {"tilt_hz_db", "higher notes louder"}, {"tilt_hz_tone", "higher notes brighter"}, {"tilt_db_tone", "loud moments brighter"}, {"step", "movement from one part to the next"}, {"apart", "distance between parts"}, {"size_change", "difference in volume between parts"},
        {"form_change", "difference in shape between parts, volume apart"}, {"tilt_change", "difference in tilt between parts"}, {"hz", "average foundation Hz"}, {"db_under_top", "average level near the top"}, {"tone", "average tone"}, {"line_slope", "tone line rising with Hz"}, {"red_hz", "Hz of the red moments"}, {"red_hz_size", "red moments spread over the Hz"}, {"red_under_100", "red moments under 100 Hz"}, {"red_100_300", "red moments at 100 to 300 Hz"}, {"red_300_1k", "red moments at 300 Hz to 1 kHz"}, {"red_over_1k", "red moments over 1 kHz"}};
    const auto w = words.find(n); juce::String s = w != words.end() ? w->second : n.startsWith("line_") ? "tone from " + n.substring(5) + " Hz up" : n.startsWith("thick_") ? "tone varies from " + n.substring(6) + " Hz up" : n; return (f.sign > 0 ? "More: " : "Less: ") + s + (len.isNotEmpty() ? " (" + len + ")" : juce::String());
}

double cubeHz(double zero)
{
    const double z = std::min(std::max(std::sqrt(std::max(0.0, zero))*6.0 - 6.0, 0.0), 192.0), pitch = 199.0 - std::min(std::max(std::sqrt(z)*16.2 - 20.0, 0.0), 199.0);
    static constexpr double at[10] = {-2, 29.3, 48.8, 69, 96, 122, 142.5, 159, 177, 191}, hz[10] = {20, 40, 60, 100, 200, 500, 1000, 2000, 5000, 10000};
    int i = 0; while (i < 8 && pitch > at[i + 1]) ++i; return hz[i]*std::pow(hz[i + 1]/hz[i], (pitch - at[i])/(at[i + 1] - at[i]));
}

CubeForm CubeSong::at(int from, int to) const
{
    CubeForm f; if (from < 0 || to > windows() || to <= from) return f; double s[10]; for (int i = 0; i < 10; ++i) s[i] = sum[(size_t)to][(size_t)i] - sum[(size_t)from][(size_t)i];
    f.n = (int)std::lround(s[0]); if (f.n < 1) return f; f.hz = s[1]/s[0]; f.dB = s[2]/s[0]; f.tone = s[3]/s[0]; auto sd = [&](double sq, double m) {return std::sqrt(std::max(0.0, sq/s[0] - m*m));};
    f.sdHz = sd(s[4], f.hz); f.sdDb = sd(s[5], f.dB); f.sdTone = sd(s[6], f.tone); f.volume = f.sdHz*f.sdDb*f.sdTone; auto go = [&](double xy, double mx, double my, double a, double b) {return a > 1.0e-6 && b > 1.0e-6 ? std::min(1.0, std::max(-1.0, (xy/s[0] - mx*my)/(a*b))) : 0.0;};
    f.tiltHzDb = go(s[7], f.hz, f.dB, f.sdHz, f.sdDb); f.tiltHzTone = go(s[8], f.hz, f.tone, f.sdHz, f.sdTone); f.tiltDbTone = go(s[9], f.dB, f.tone, f.sdDb, f.sdTone); return f;
}

//Every dot of the music: silence before and after taken off, dots under -60 dB (level-matched) left out, left and right each a dot
template <typename F> static bool eachDot(const std::vector<std::string>& names, const std::vector<float>& values, F&& dot, size_t& length)
{
    const size_t k = names.size(); length = 0; if (k == 0) return false; static const char* const need[] = {"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT"}; size_t c[6];
    for (int i = 0; i < 6; ++i) {const auto f = std::find(names.begin(), names.end(), need[i]); if (f == names.end()) return false; c[i] = (size_t)(f - names.begin());}
    const size_t n = values.size()/k; if (n < 700) return false; std::vector<double> p(n); for (size_t i = 0; i < n; ++i) p[i] = 40.0*std::log10(std::max((double)std::max(values[i*k + c[0]], values[i*k + c[1]]), 1.0e-4));
    const double loud = middle(p, 0.95); if (loud < -60) return false; size_t a = 0, b = n; while (a < n && p[a] < loud - 40) ++a; while (b > a && p[b-1] < loud - 40) --b; if (b - a < 700) return false; length = b - a;
    const auto level = levelMatched(names, values);
    for (size_t i = a; i < b; ++i) for (size_t ch = 0; ch < 2; ++ch) {
        const double peak = values[i*k + c[ch]], slew = std::sqrt(std::max(0.0, (double)values[i*k + c[ch + 2]]))*300.0; if (level[i*k + c[ch]] < 0.0316f || peak*200.0 < 1.0 || slew < 0.5) continue;
        dot(i - a, std::log2(cubeHz(values[i*k + c[ch + 4]])), 40.0*std::log10(peak) - loud, 40.0*std::log10(slew/(peak*200.0*0.945433426957143)), std::sqrt(std::max(0.0, (double)level[i*k + c[ch + 2]]))*300.0 > 200.0);
    }
    return true;
}

int cubeDots(const std::vector<std::string>& names, const std::vector<float>& values, const std::function<void(size_t, double, double, double, bool)>& dot) { size_t length = 0; return eachDot(names, values, dot, length) ? (int)length : 0; }

static CubeSong gather(const std::vector<std::string>& names, const std::vector<float>& values, std::vector<std::array<double, 2>>* line, std::vector<double>* red)
{
    CubeSong s; size_t length = 0; std::vector<std::array<double, 10>> one; if (!eachDot(names, values, [&](size_t i, double h, double d, double t, bool over) {
        if (one.size() <= i) one.resize(i + 1, std::array<double, 10>{}); auto& o = one[i]; const double v[10] = {1, h, d, t, h*h, d*d, t*t, h*d, h*t, d*t}; for (size_t q = 0; q < 10; ++q) o[q] += v[q]; if (line != nullptr) line->push_back({h, t}); if (red != nullptr && over) red->push_back(h); }, length)) return s;
    one.resize(length, std::array<double, 10>{}); s.sum.resize(length + 1, std::array<double, 10>{}); for (size_t i = 0; i < length; ++i) for (size_t q = 0; q < 10; ++q) s.sum[i + 1][q] = s.sum[i][q] + one[i][q]; return s;
}
CubeSong cubeSong(const std::vector<std::string>& names, const std::vector<float>& values) { return gather(names, values, nullptr, nullptr); }

std::vector<double> cubeMeasures(const std::vector<std::string>& names, const std::vector<float>& values)
{
    std::vector<double> o((size_t)kCube, std::nan("")); std::vector<std::array<double, 2>> dots; std::vector<double> red; const CubeSong s = gather(names, values, &dots, &red); const int n = s.windows(); if (n == 0) return o; const CubeForm all = s.at(0, n); if (all.n < 300) return o;
    size_t at = 0; for (double v : {std::exp2(all.hz), all.dB, all.tone, all.sdHz, all.sdDb, all.sdTone, all.volume, all.tiltHzDb, all.tiltHzTone, all.tiltDbTone}) o[at++] = v;
    { //THE TONE LINE: how bright the moments are that sit at each part of the Hz scale, and how much that varies there
        const double edge[6] = {0, std::log2(80.0), std::log2(160.0), std::log2(400.0), std::log2(1000.0), 99}; double w[5] = {}, m[5] = {}, q[5] = {}; for (auto& d : dots) {int b = 0; while (b < 4 && d[0] >= edge[b + 1]) ++b; w[b] += 1; m[b] += d[1]; q[b] += d[1]*d[1];}
        for (int b = 0; b < 5; ++b) if (w[b] >= std::max(24.0, 0.004*(double)dots.size())) {m[b] /= w[b]; o[at + (size_t)b] = m[b]; o[at + 5 + (size_t)b] = std::sqrt(std::max(0.0, q[b]/w[b] - m[b]*m[b]));}
        o[at + 10] = all.sdHz > 0.05 ? all.tiltHzTone*all.sdTone/all.sdHz : std::nan(""); at += 11; //dB brighter for every octave up
    }
    if (red.size() >= 24) { //THE RED AREA: which foundation notes the moments past full scale sit on
        double m = 0, q = 0, part[4] = {}; for (double h : red) {m += h; q += h*h; const double hz = std::exp2(h); part[hz < 100 ? 0 : hz < 300 ? 1 : hz < 1000 ? 2 : 3] += 1;} const double r = (double)red.size(); m /= r; o[at] = std::exp2(m); o[at + 1] = std::sqrt(std::max(0.0, q/r - m*m)); for (size_t b = 0; b < 4; ++b) o[at + 2 + b] = part[b]/r;
    }
    at += 6;
    for (int len : cubeLengths) { //stretch by stretch
        std::vector<CubeForm> f; std::vector<bool> next; int last = -1; for (int i = 0, k = 0; i + len <= n; i += len, ++k) {const auto c = s.at(i, i + len); if (c.n < 24 || c.n < len/2) continue; f.push_back(c); next.push_back(last == k - 1); last = k;}
        if (f.size() >= 4) {
            auto lg = [](double v, double least) {return std::log2(std::max(v, least));}; std::vector<double> v[8]; for (auto& c : f) {const double x[8] = {lg(c.volume, 0.01), c.volume, c.sdHz, c.sdDb, c.sdTone, c.tiltHzDb, c.tiltHzTone, c.tiltDbTone}; for (int q = 0; q < 8; ++q) v[q].push_back(x[q]);}
            o[at] = middle(v[1]); o[at + 1] = middle(v[0], 0.9) - middle(v[0], 0.1); for (size_t q = 2; q < 8; ++q) o[at + q] = middle(v[q]);
            auto away = [](const CubeForm& a, const CubeForm& b) {const double x = (a.hz - b.hz)/0.35, y = (a.dB - b.dB)/2.0, z = (a.tone - b.tone)/2.0; return std::sqrt(x*x + y*y + z*z);}; //in steps you can see
            double step = 0, apart = 0, size = 0, form = 0, tilt = 0, pairs = 0; int steps = 0; for (size_t i = 1; i < f.size(); ++i) if (next[i]) {step += away(f[i], f[i-1]); ++steps;}
            for (size_t i = 0; i < f.size(); ++i) for (size_t j = 0; j < i; ++j) {
                const auto &a = f[i], &b = f[j]; apart += away(a, b); const double x = lg(a.sdHz, 0.05) - lg(b.sdHz, 0.05), y = lg(a.sdDb, 0.1) - lg(b.sdDb, 0.1), z = lg(a.sdTone, 0.1) - lg(b.sdTone, 0.1), m = (x + y + z)/3; size += std::fabs(x + y + z); //in volume
                form += std::sqrt((x - m)*(x - m) + (y - m)*(y - m) + (z - m)*(z - m)); tilt += std::fabs(a.tiltHzDb - b.tiltHzDb) + std::fabs(a.tiltHzTone - b.tiltHzTone) + std::fabs(a.tiltDbTone - b.tiltDbTone); pairs += 1; } //form: what is left of the difference once the volume is taken out
            o[at + 8] = steps > 0 ? step/steps : std::nan(""); o[at + 9] = apart/pairs; o[at + 10] = size/pairs; o[at + 11] = form/pairs; o[at + 12] = tilt/pairs/3;
        }
        at += (size_t)kEachN;
    }
    return o;
}

//the place among the songs of the same five years, 0-1
static std::vector<double> places(const std::vector<DeepSong>& songs, const std::vector<std::vector<double>>& all, size_t f)
{
    std::map<int, std::vector<size_t>> g; for (size_t i = 0; i < all.size(); ++i) if (songs[i].side >= 0 && all[i].size() > f && std::isfinite(all[i][f])) g[blockOf(songs[i].year)].push_back(i); std::vector<double> o(all.size(), 0.5); //(not measured in this song: the middle)
    for (auto& [b, ix] : g) {std::sort(ix.begin(), ix.end(), [&](size_t x, size_t y) {return all[x][f] < all[y][f];}); for (size_t i = 0; i < ix.size();) {size_t j = i; while (j < ix.size() && all[ix[j]][f] <= all[ix[i]][f]) ++j; for (size_t q = i; q < j; ++q) o[ix[q]] = 0.5*(double)(i + j)/(double)ix.size(); i = j;}} return o;
}

CubeResult cubeSearch(const std::vector<DeepSong>& songs, const std::vector<std::vector<double>>& measured)
{
    CubeResult r; const size_t n = songs.size(); std::map<juce::String, int> who; std::vector<int> artist(n, -1); std::vector<char> aside(n, 0); for (size_t i = 0; i < n; ++i) {const auto a = songs[i].artist.trim().toLowerCase(); if (a.isNotEmpty()) artist[i] = who.emplace(a, (int)who.size()).first->second; aside[i] = deepKeptAside(a.isEmpty() ? songs[i].id : songs[i].artist);}
    auto split = [&](const std::vector<double>& v, double sign, int kind, bool kept) { std::vector<Sample> x; for (size_t i = 0; i < n; ++i) {const int s = songs[i].side, side = kind == 0 ? (s == 0 || s == 1 ? s : -1) : (s == 1 || s == 2 ? 1 : s == 3 ? 0 : -1); if (side < 0 || (aside[i] != 0) != kept || !std::isfinite(v[i]) || (kind == 2 && artist[i] < 0)) continue; x.push_back({kind == 2 ? artist[i] : blockOf(songs[i].year), side, sign*v[i]});} return compare(x); };
    std::vector<std::vector<double>> v((size_t)kCube, std::vector<double>(n, std::nan(""))), place((size_t)kCube); for (size_t f = 0; f < (size_t)kCube; ++f) for (size_t i = 0; i < n; ++i) if (measured[i].size() == (size_t)kCube) v[f][i] = measured[i][f];
    std::vector<Split> seen((size_t)kCube); std::vector<size_t> order; for (size_t f = 0; f < (size_t)kCube; ++f) {seen[f] = split(v[f], 1, 1, false); if (seen[f].enough() && std::isfinite(seen[f].share)) order.push_back(f);} r.tried = (int)order.size(); if (order.empty()) return r;
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {return std::fabs(seen[a].share - 0.5) > std::fabs(seen[b].share - 0.5);}); auto full = [&](const std::string& name, const std::vector<double>& x, double sign) {CubeFind q; q.name = name; q.sign = sign; q.seen = split(x, sign, 1, false); q.charted = split(x, sign, 1, true); q.chart = split(x, sign, 0, true); q.artist = split(x, sign, 2, true); return q;};
    for (size_t i = 0; i < order.size() && r.best.size() < 10; ++i) r.best.push_back(full(cubeNames()[order[i]], v[order[i]], seen[order[i]].share < 0.5 ? -1 : 1));
    std::vector<double> sum(n, 0); double best = 0.5; for (int round = 0; round < 5; ++round) { //add whichever helps most, while it helps
        size_t pick = (size_t)kCube; double sign = 1; for (size_t q = 0; q < std::min<size_t>(order.size(), 40); ++q) {const size_t f = order[q]; if (place[f].empty()) place[f] = places(songs, measured, f); const double sg = seen[f].share < 0.5 ? -1 : 1; std::vector<double> t(n); for (size_t i = 0; i < n; ++i) t[i] = measured[i].size() == (size_t)kCube ? sum[i] + sg*place[f][i] : std::nan(""); const double s = split(t, 1, 1, false).share; if (s > best + 0.004) {best = s; pick = f; sign = sg;}}
        if (pick == (size_t)kCube) break; for (size_t i = 0; i < n; ++i) sum[i] += sign*place[pick][i]; r.used.push_back((sign > 0 ? "more " : "less ") + cubeNames()[pick]); }
    if (!r.used.empty()) {for (size_t i = 0; i < n; ++i) if (measured[i].size() != (size_t)kCube) sum[i] = std::nan(""); r.together = full("together", sum, 1);} return r;
}

juce::String cubeReport(const CubeResult& r)
{
    auto pct = [](const Split& s) {return s.enough() ? juce::String(100*s.share, 1) + "% (+-" + juce::String(200*s.error, 1) + ")" : juce::String("too few songs");}; juce::String x; x << "\r\nTHE CUBE (Hz, level and tone as one shape): " << r.tried << " measurements tried on half of the artists. The best ten, and what they did on the other half, which played no part in the choice (50% = no difference):\r\n";
    auto say = [&](const juce::String& name, const CubeFind& q) {x << name << "\r\n    where it was chosen " << pct(q.seen) << ";  KEPT ASIDE: hits against never charted, same years " << pct(q.charted) << ";  high against low Chart score " << pct(q.chart) << ";  against the same artist's other songs " << pct(q.artist) << "\r\n";};
    for (auto& q : r.best) say(cubeSay(q) + "  [" + juce::String(q.name) + "]", q); if (!r.used.empty()) {juce::StringArray u; for (auto& s : r.used) u.add(juce::String(s).replace("cube_", "")); say("TOGETHER (" + u.joinIntoString(", ") + ")", r.together);} return x;
}

int cubeSelfTest()
{
    int bad = 0; auto check = [&](bool ok, const juce::String& what) { if (!ok) {++bad; std::cout << "FAIL: " << what << "\n";} }; const std::vector<std::string> names{"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT"};
    check(std::fabs(cubeHz(450) - 50) < 3 && std::fabs(cubeHz(22.5) - 1000) < 60 && cubeHz(1.0e6) < 21, "Hz as foundation shows them (" + juce::String(cubeHz(450), 1) + ", " + juce::String(cubeHz(22.5), 0) + ")");
    //a part of a song: middle and spread of each direction, and how far tone follows the level
    struct Part { double hz, oct, dB, sdDb, tone, sdTone, follow; }; auto song = [&](unsigned seed, std::vector<Part> parts, double gain) { std::mt19937 rng(seed); std::normal_distribution<double> g; std::vector<float> v;
        for (int w = 0; w < 3760; ++w) {const Part& p = parts[(size_t)(w/376) % parts.size()]; const bool top = w % 40 == 0; const double a = top ? 0 : g(rng), d = top ? -1.0 : std::min(-1.0, p.dB + p.sdDb*a), t = p.tone + p.sdTone*(p.follow*a + std::sqrt(1 - p.follow*p.follow)*g(rng)), hz = p.hz*std::exp2(p.oct*g(rng)); const double peak = std::pow(10.0, (d + gain)/40.0), h = 200*0.945433426957143*peak*std::pow(10.0, t/40.0); const float s = (float)(h*h/90000), z = (float)(22500.0/hz); v.insert(v.end(), {(float)peak, (float)peak, s, s, z, z});} return v; };
    const Part verse{120, 0.7, -12, 3, -4, 4, 0}, twin{120, 1.4, -12, 1.5, -4, 4, 0}, chorus{250, 0.7, -4, 0.6, 2, 1.5, 0.9}; const auto idx = [](const char* n) {return (size_t)(std::find(cubeNames().begin(), cubeNames().end(), std::string("cube_") + n) - cubeNames().begin());};
    const auto a = cubeMeasures(names, song(1, {verse}, 0)), quiet = cubeMeasures(names, song(1, {verse}, -6)), b = cubeMeasures(names, song(2, {verse, twin}, 0)), c = cubeMeasures(names, song(3, {verse, chorus}, 0)), d = cubeMeasures(names, song(4, {chorus}, 0)); int none = 0; for (size_t i = 0; i < a.size(); ++i) none += !std::isfinite(a[i]); 
    check((int)a.size() == kCube && none < 12, "a value for nearly every measurement (" + juce::String(none) + " without)"); check(std::fabs(a[idx("hz_size")] - 0.7) < 0.1 && std::fabs(a[idx("db_size")] - 3.2) < 0.5 && std::fabs(a[idx("tone_size")] - 4) < 0.3 && std::fabs(a[idx("tone")] + 4) < 0.3, "the spread in each direction (" + juce::String(a[idx("hz_size")], 2) + ", " + juce::String(a[idx("db_size")], 2) + ", " + juce::String(a[idx("tone_size")], 2) + ")");
    double most = 0; for (size_t i = 0; i < a.size(); ++i) if (std::isfinite(a[i]) && std::isfinite(quiet[i]) && cubeNames()[i].find("red") == std::string::npos) most = std::max(most, std::fabs(a[i] - quiet[i])/(1 + std::fabs(a[i]))); check(most < 0.02, "turning a song down changes nothing (" + juce::String(most, 4) + ")");
    check(b[idx("form_change_16s")] > 3*a[idx("form_change_16s")] && b[idx("size_change_16s")] < 0.25*c[idx("size_change_16s")], "the same volume in another shape is seen (" + juce::String(a[idx("form_change_16s")], 2) + " to " + juce::String(b[idx("form_change_16s")], 2) + ", in volume " + juce::String(b[idx("size_change_16s")], 2) + " against " + juce::String(c[idx("size_change_16s")], 2) + ")");
    check(c[idx("apart_16s")] > 4*a[idx("apart_16s")] && c[idx("volume_range_16s")] > 2 && d[idx("tilt_db_tone_8s")] > 0.6 && std::fabs(a[idx("tilt_db_tone_8s")]) < 0.25, "verse against chorus, and the tilt (" + juce::String(d[idx("tilt_db_tone_8s")], 2) + ")"); check(!std::isfinite(cubeMeasures(names, std::vector<float>(6*2000, 0.0f))[0]), "silence has no shape");
    std::vector<DeepSong> s; std::vector<std::vector<double>> m; std::mt19937 rng(9); for (int i = 0; i < 600; ++i) {DeepSong q; q.id = "s" + juce::String(i); q.artist = "Artist " + juce::String(i/3); q.year = 1960 + (i/60)*5; q.side = i % 3 == 2 ? 3 : i % 3; s.push_back(q); std::vector<double> x((size_t)kCube); for (double& v : x) v = (double)(rng() % 1000)/1000; if (q.side == 1) x[idx("form_change_8s")] += 0.5; m.push_back(x);}
    const auto r = cubeSearch(s, m); check(!r.best.empty() && r.best[0].name == "cube_form_change_8s" && r.best[0].charted.share > 0.75 && r.best[0].artist.share > 0.75, "a planted difference is found and holds on the artists kept aside"); check(r.best.size() > 1 && std::fabs(r.best[1].charted.share - 0.5) < 0.13, "luck does not"); check(cubeReport(r).length() > 500, "the report");
    std::cout << "The cube: " << (bad == 0 ? "all right" : "PROBLEMS") << "\n"; return bad;
}

}} // namespace

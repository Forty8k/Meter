#include "ShapeTest.h"
#include <atomic>
#include <cmath>
#include <iostream>
#include <mutex>
#include <random>

namespace mdark { namespace hits {

const int shapeWindows[kShapeWindows] = {2, 4, 8, 16, 31, 62, 125};
static const char* const kWindowName[kShapeWindows] = {"1s", "2s", "4s", "8s", "16s", "32s", "64s"};
static const char* const kMeterName[kShapeMeters] = {"foundation", "level", "detail", "all"};
static constexpr double kStep[6] = {18.0, 6.0, 4.0, 1.2, 5.0, 2.0};         // one step you can see, for each of the six values

ShapeSong shapeSong(const std::vector<std::string>& names, const std::vector<float>& values)
{
    ShapeSong out; static const char* const need[6] = {"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT"}; size_t at[6]; const size_t k = names.size(); if (k == 0) return out;
    for (int i = 0; i < 6; ++i) { const auto f = std::find(names.begin(), names.end(), need[i]); if (f == names.end()) return out; at[i] = (size_t)(f - names.begin()); }
    const size_t n = values.size()/k; if (n < 700) return out;
    std::vector<double> p(n); for (size_t i = 0; i < n; ++i) p[i] = 40.0*std::log10(std::max((double)std::max(values[i*k + at[0]], values[i*k + at[1]]), 1.0e-4));
    auto sorted = p; std::nth_element(sorted.begin(), sorted.begin() + (long)(n*95/100), sorted.end()); const double loud = sorted[n*95/100]; if (loud < -60) return out;
    size_t a = 0, b = n; while (a < n && p[a] < loud - 40) ++a; while (b > a && p[b-1] < loud - 40) --b; if (b - a < 700) return out;
    auto dot = [](float z) { const double m = std::min(std::max(std::sqrt((double)std::max(z, 0.0f))*6.0 - 6.0, 0.0), 192.0); return std::min(std::max(std::sqrt(m)*16.2 - 20.0, 0.0), 199.0); }; //as the plugin's map
    std::array<double, 8> t{}; out.sum.push_back(t);
    for (size_t i = a, in = 0; i < b; ++i) {
        const float* v = &values[i*k]; const double db = std::max(p[i], loud - 40), w = std::pow(10.0, std::min(db - loud, 0.0)/20.0), pitch = 199.0 - 0.5*(dot(v[at[4]]) + dot(v[at[5]])); //(loud windows count for more, as in the swing bars)
        const double slew = std::sqrt((double)std::max({v[at[2]], v[at[3]], 0.0f}))*300.0, peak = std::max((double)std::max(v[at[0]], v[at[1]])*200.0, 0.02), tone = std::min(std::max(40.0*std::log10(std::max(slew, 0.01)/(peak*0.945433426957143)), -40.0), 40.0);
        t[0] += w; t[1] += w*pitch; t[2] += w*pitch*pitch; t[3] += db; t[4] += db*db; t[5] += w*tone; t[6] += w*tone*tone; t[7] += 1;
        if (++in == (size_t)kShapeBlock) {out.sum.push_back(t); in = 0;}
    }
    return out;
}
static Shape fromSums(const std::array<double, 8>& d)
{
    Shape s; const double w = std::max(d[0], 1.0e-9), n = std::max(d[7], 1.0); auto spread = [](double q, double m) { return std::sqrt(std::max(0.0, q - m*m)); };
    s.pitch = d[1]/w; s.width = spread(d[2]/w, s.pitch); s.level = d[3]/n; s.height = spread(d[4]/n, s.level); s.tone = d[5]/w; s.toneWidth = spread(d[6]/w, s.tone); return s;
}
Shape ShapeSong::at(int from, int length) const
{
    const int n = blocks(); from = std::max(0, std::min(from, n - 1)); const int to = std::min(n, from + std::max(1, length)); std::array<double, 8> d; for (size_t i = 0; i < 8; ++i) d[i] = sum[(size_t)to][i] - sum[(size_t)from][i]; return fromSums(d);
}
static std::array<double, 6> six(const Shape& s) { return {s.pitch, s.width, s.level, s.height, s.tone, s.toneWidth}; }

std::vector<Shape> shapeLine(const ShapeSong& s, int length)
{
    const int n = s.blocks(); std::vector<Shape> out; out.reserve((size_t)n); length = std::max(1, std::min(length, n));
    for (int i = 0; i < n; ++i) {
        Shape best; double calm = 1.0e18;
        for (int cut = 1; cut <= 4; cut *= 2) { const int len = length/cut; if (len < 2 && cut > 1) break; //(a half or a quarter of the window only where it is far calmer: a short intro, the moment before a change)
            for (int k = 0; k <= 4; ++k) { const int from = i - (len - 1)*k/4; if (from < 0 || from + len > n) continue; const Shape x = s.at(from, len); const double v = (0.3 + std::pow(x.width/kStep[0], 2) + std::pow(x.height/kStep[2], 2) + std::pow(x.toneWidth/kStep[4], 2))*cut*cut; if (v < calm) {calm = v; best = x;} } }
        if (calm > 1.0e17) best = s.at(std::max(0, std::min(i - length/2, n - length)), length);
        out.push_back(best);
    }
    return out;
}

ShapeSong shuffled(const ShapeSong& s, unsigned seed)
{
    const int n = s.blocks(); std::vector<int> o((size_t)n); for (int i = 0; i < n; ++i) o[(size_t)i] = i; std::mt19937 rng(seed); for (int i = n - 1; i > 0; --i) std::swap(o[(size_t)i], o[(size_t)(rng() % (unsigned)(i + 1))]); //(std::shuffle differs between compilers)
    ShapeSong r; r.sum.resize(s.sum.size()); r.sum[0].fill(0); for (int i = 0; i < n; ++i) for (size_t k = 0; k < 8; ++k) r.sum[(size_t)i + 1][k] = r.sum[(size_t)i][k] + s.sum[(size_t)o[(size_t)i] + 1][k] - s.sum[(size_t)o[(size_t)i]][k];
    return r;
}
static void differs(const ShapeSong& s, int length, double* out)
{
    double m[6] = {}, q[6] = {}; int c = 0; for (int i = 0; i + length <= s.blocks(); i += std::max(1, length/2)) { const auto x = six(s.at(i, length)); ++c; for (int k = 0; k < 6; ++k) {const double d = x[(size_t)k] - m[k]; m[k] += d/c; q[k] += d*(x[(size_t)k] - m[k]);} }
    for (int k = 0; k < 6; ++k) out[k] += c > 1 ? q[k]/c : 0;
}
ShapeStats shapeStats(const ShapeSong& s)
{
    ShapeStats r; const int n = s.blocks(); constexpr int kTimes = 8; std::vector<ShapeSong> mixed; for (int t = 0; t < kTimes; ++t) mixed.push_back(n > 0 ? shuffled(s, 100u + (unsigned)t) : s);
    for (int w = 0; w < kShapeWindows; ++w) { if (n < 4*shapeWindows[w]) continue; r.has[w] = true; differs(s, shapeWindows[w], r.real[w]); for (auto& m : mixed) differs(m, shapeWindows[w], r.chance[w]); for (double& x : r.chance[w]) x /= kTimes; }
    //does it come back? How alike the song is to itself a while later, above what it was in between
    if (n > 40) for (int m = 0; m < kShapeMeters; ++m) {
        std::vector<std::vector<double>> v; for (int k = 0; k < 6; ++k) if (m == kShapeAll || k/2 == m) { std::vector<double> x((size_t)n); double mean = 0; for (int i = 0; i < n; ++i) mean += (x[(size_t)i] = six(s.at(i, 1))[(size_t)k]/kStep[k]); mean /= n; for (double& y : x) y -= mean; v.push_back(std::move(x)); }
        const int last = std::min(80, n/3); std::vector<double> ac((size_t)last + 2, 0); for (int l = 0; l <= last + 1; ++l) { for (auto& x : v) for (int i = l; i < n; ++i) ac[(size_t)l] += x[(size_t)i]*x[(size_t)(i - l)]; ac[(size_t)l] /= n - l; }
        struct Peak { int l; double high; }; std::vector<Peak> peaks; double low = 1.0e9, top = 0; if (ac[0] > 1.0e-12) for (int l = 2; l <= last; ++l) { const double x = ac[(size_t)l]/ac[0]; if (x > ac[(size_t)l - 1]/ac[0] && x >= ac[(size_t)l + 1]/ac[0] && x > 0.05 && x > low) {peaks.push_back({l, x - low}); top = std::max(top, x - low);} low = std::min(low, x); }
        for (auto& p : peaks) if (p.high >= 0.8*top) { //the shortest of the strong ones (6 seconds also comes back after 12 and 18). Between two steps: a parabola through the three points
            const double y0 = ac[(size_t)p.l - 1], y1 = ac[(size_t)p.l], y2 = ac[(size_t)p.l + 1], c = y0 - 2*y1 + y2; r.repeats[m] = p.high; r.repeat[m] = (p.l + (c < 0 ? 0.5*(y0 - y2)/c : 0))*kShapeSeconds; break; }
        r.repeats[m] = std::min(1.0, r.repeats[m]);
    }
    return r;
}
double ShapeStats::contrast(int w, int meter) const
{
    if (w < 0 || w >= kShapeWindows || !has[w]) return std::nan(""); double x = 0; for (int k = 0; k < 6; ++k) if (meter == kShapeAll || k/2 == meter) x += (real[w][k] - chance[w][k])/(kStep[k]*kStep[k]); return std::sqrt(std::max(0.0, x));
}
int ShapeStats::clearest(int meter) const
{
    int best = -1; double most = 0; for (int w = 0; w < kShapeWindows; ++w) { if (!has[w]) continue; double r = 0, c = 0; for (int k = 0; k < 6; ++k) if (meter == kShapeAll || k/2 == meter) {r += real[w][k]/(kStep[k]*kStep[k]); c += chance[w][k]/(kStep[k]*kStep[k]);} const double x = contrast(w, meter); if (x > most && r > 1.15*c) {most = x; best = w;} } return best;
}
ShapeCount countShapes(const std::vector<Shape>& line, int length, bool detail, double stepX, double stepDb, std::vector<int>* which)
{
    ShapeCount r; if (stepX <= 0) stepX = detail ? kStep[4] : kStep[0]; if (stepDb <= 0) stepDb = kStep[2]; 
    using V = std::array<double, 4>; struct Kind { V v; double held; }; std::vector<Kind> kinds; std::vector<V> all_; std::vector<int> is(line.size(), 0); int changes = 0; if (line.empty()) return r;
    auto gap = [](const V& p, const V& q) { double d = 0; for (size_t c = 0; c < 4; ++c) d += (p[c] - q[c])*(p[c] - q[c]); return std::sqrt(d); }; constexpr double kSame = 1.6;
    for (auto& x : line) { //a first look: every shape that is far enough from the ones so far is a new one
        const V v{(detail ? x.tone : x.pitch)/stepX, (detail ? x.toneWidth*2.5 : x.width*3.0)/stepX, x.level/stepDb, x.height/(0.3*stepDb)}; all_.push_back(v); int k = -1; double near = kSame; for (size_t j = 0; j < kinds.size(); ++j) {const double d = gap(v, kinds[j].v); if (d <= near) {near = d; k = (int)j;}} if (k < 0) kinds.push_back({v, 1});
    }
    for (int round = 0; round < 6; ++round) { //then every moment goes to the shape it is nearest to, the shapes move to the middle of their moments, and two that end up alike become one
        std::vector<Kind> sum(kinds.size(), {V{}, 0}); int now = -1; for (size_t i = 0; i < all_.size(); ++i) { double near = 1.0e18; int k = 0; for (size_t j = 0; j < kinds.size(); ++j) {const double d = gap(all_[i], kinds[j].v)*((int)j == now ? 0.75 : 1.0); if (d < near) {near = d; k = (int)j;}} now = is[i] = k; sum[(size_t)k].held += 1; for (size_t c = 0; c < 4; ++c) sum[(size_t)k].v[c] += all_[i][c]; } //(the shape it is in holds on a little, so it does not flicker between two)
        for (size_t j = 0; j < kinds.size(); ++j) {kinds[j].held = sum[j].held; if (sum[j].held > 0) for (size_t c = 0; c < 4; ++c) kinds[j].v[c] = sum[j].v[c]/sum[j].held;}
        if (round == 5) break;
        std::vector<Kind> next; for (auto& g : kinds) if (g.held > 0) next.push_back(g); std::sort(next.begin(), next.end(), [](const Kind& p, const Kind& q) {return p.held > q.held;});
        for (size_t p = 0; p < next.size(); ++p) for (size_t q = p + 1; q < next.size();) if (gap(next[p].v, next[q].v) < kSame) {const double t = next[p].held + next[q].held; for (size_t c = 0; c < 4; ++c) next[p].v[c] = (next[p].v[c]*next[p].held + next[q].v[c]*next[q].held)/t; next[p].held = t; next.erase(next.begin() + (long)q);} else ++q;
        kinds = std::move(next);
    }
    const size_t hold = (size_t)std::max(2, length/2); for (size_t i = 0; i < is.size();) { size_t j = i; while (j < is.size() && is[j] == is[i]) ++j; if (j - i < hold && (i > 0 || j < is.size())) {const int with = i > 0 ? is[i - 1] : is[j]; for (size_t q = i; q < j; ++q) is[q] = with;} i = j; } //a moment between two shapes is no shape
    std::vector<double> held(kinds.size(), 0); for (size_t i = 0; i < is.size(); ++i) {held[(size_t)is[i]] += 1; changes += i > 0 && is[i] != is[i - 1];}
    const double all = (double)is.size(); r.biggest = 0; for (double h : held) {r.biggest = std::max(r.biggest, h/all); r.shapes += h/all > 1.0/12.0;} r.changes = changes/(all*kShapeSeconds/60.0); if (which != nullptr) *which = std::move(is); return r;
}

ShapeResult shapeTest(const std::vector<DeepSong>& songs, const juce::StringArray& infoNames, const juce::File& folder, std::function<void(double, const juce::String&)> progress, std::function<int()> shouldStop)
{
    ShapeResult r; const size_t n = songs.size(); static constexpr double hz[3] = {9, 18, 36}, tone[3] = {2.5, 5, 10}, db[3] = {2, 4, 8}; static const char* const vals[6] = {"pitch", "width", "level", "height", "tone", "tonewidth"};
    struct One { ShapeStats s; std::vector<float> counts; bool ok = false; int blocks = 0; }; std::vector<One> all(n); std::atomic<size_t> done{0}; std::mutex lock;
    parallel(n, [&](size_t i) {
        if (shouldStop() == 0) try { const auto s = shapeSong(*songs[i].names, songs[i].values()); auto& o = all[i];
            if (s.blocks() > 0) { o.s = shapeStats(s); o.blocks = s.blocks(); o.ok = true;
                const auto mixed = shuffled(s, 7); std::vector<Shape> line[6], chance[6]; for (int w = 0; w < 6; ++w) if (s.blocks() >= 4*shapeWindows[w]) {line[w] = shapeLine(s, shapeWindows[w]); chance[w] = shapeLine(mixed, shapeWindows[w]);}
                for (int map = 0; map < 2; ++map) for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) for (int w = 0; w < 6; ++w) { const bool fits = !line[w].empty(); const double x = map ? tone[a] : hz[a]; const auto c = countShapes(line[w], shapeWindows[w], map == 1, x, db[b]), m = countShapes(chance[w], shapeWindows[w], map == 1, x, db[b]); const float none = std::nanf(""); o.counts.insert(o.counts.end(), {fits ? (float)c.biggest : none, fits ? (float)c.changes : none, fits ? (float)m.changes : none}); } }
        } catch (...) {} //one damaged track must never take the app down
        const size_t d = ++done; if (d % 16 == 0) {const std::lock_guard<std::mutex> g(lock); progress(0.95*(double)d/(double)n, "Looking at the shapes of every song: " + juce::String((int)d) + " of " + juce::String((int)n));}
    });
    if (shouldStop() != 0) {r.stopped = true; r.problem = "Stopped. Nothing was saved."; return r;}
    for (auto& o : all) r.songs += o.ok; if (r.songs == 0) {r.problem = "No track has enough music in it for this."; return r;}
    for (int m = 0; m < kShapeMeters; ++m) { std::vector<int> best; for (auto& o : all) if (o.ok) {const int w = o.s.clearest(m); if (w >= 0) best.push_back(w);} std::sort(best.begin(), best.end()); r.typical[m] = best.empty() ? -1 : best[best.size()/2]; }
    for (size_t i = 0; i < n; ++i) if (all[i].ok) r.clearest[songs[i].id] = all[i].s.clearest();
    //does more contrast go with the bigger hit? The window is chosen on one half of the artists and looked at once on the other half
    auto aside = [&](size_t i) {return deepKeptAside(songs[i].artist.trim().isEmpty() ? songs[i].id : songs[i].artist);};
    auto split = [&](int m, int w, bool kept, bool charted) { std::vector<Sample> x; for (size_t i = 0; i < n; ++i) { const int s = songs[i].side, side = charted ? (s == 1 || s == 2 ? 1 : s == 3 ? 0 : -1) : (s == 0 || s == 1 ? s : -1); if (side < 0 || !all[i].ok || aside(i) != kept) continue; x.push_back({blockOf(songs[i].year), side, all[i].s.contrast(w, m)}); } return compare(x); };
    for (int m = 0; m < kShapeMeters; ++m) for (int c = 0; c < 2; ++c) { int best = 3; double far = -1; for (int w = 0; w < 6; ++w) {const auto s = split(m, w, false, c == 1); if (s.enough() && std::fabs(s.z()) > far) {far = std::fabs(s.z()); best = w;}} (c ? r.charted : r.chart)[m] = split(m, best, true, c == 1); if (c == 0) r.window[m] = best; }
    progress(0.97, "Saving the files");
    if (folder != juce::File()) {
        auto num = [](double v) {if (!std::isfinite(v)) return juce::String(); char b[32]; std::snprintf(b, sizeof b, "%.4g", v); return juce::String(b);};
        Table t; t.header = juce::StringArray{"id"}; t.header.addArray(infoNames); for (auto* x : {"side", "kept_aside", "music_s"}) t.header.add(x);
        for (int m = 0; m < kShapeMeters; ++m) for (auto* x : {"clearest_", "repeat_s_", "repeat_strength_"}) t.header.add(juce::String(x) + kMeterName[m]);
        for (int w = 0; w < kShapeWindows; ++w) for (auto* v : vals) for (auto* x : {"", "_chance"}) t.header.add(juce::String(v) + x + "_" + kWindowName[w]);
        for (int map = 0; map < 2; ++map) for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) for (int w = 0; w < 6; ++w) for (auto* x : {"most", "changes", "changeschance"}) t.header.add((map ? "det" + juce::String(tone[a]) : "hz" + juce::String(hz[a], 0)) + "_db" + juce::String(db[b], 0) + "_" + kWindowName[w] + "_" + x);
        Table best; best.header = juce::StringArray{"id", "clearest", "repeat_s", "repeat_strength"};
        for (size_t i = 0; i < n; ++i) { const auto& o = all[i]; if (!o.ok) continue; juce::StringArray c{songs[i].id}; c.addArray(songs[i].info); c.add(juce::String(songs[i].side)); c.add(aside(i) ? "1" : "0"); c.add(num(o.blocks*kShapeSeconds));
            for (int m = 0; m < kShapeMeters; ++m) {const int w = o.s.clearest(m); c.add(w < 0 ? juce::String() : juce::String(kWindowName[w])); c.add(o.s.repeats[m] > 0 ? num(o.s.repeat[m]) : juce::String()); c.add(num(o.s.repeats[m]));}
            for (int w = 0; w < kShapeWindows; ++w) for (int k = 0; k < 6; ++k) {c.add(o.s.has[w] ? num(o.s.real[w][k]) : juce::String()); c.add(o.s.has[w] ? num(o.s.chance[w][k]) : juce::String());}
            for (float v : o.counts) c.add(num(v)); t.rows.push_back(std::move(c));
            const int w = o.s.clearest(); best.rows.push_back({songs[i].id, juce::String(w), num(o.s.repeat[kShapeAll]), num(o.s.repeats[kShapeAll])}); }
        r.saved = t.save(folder.getChildFile("shape-songs.csv")); r.saved = best.save(folder.getChildFile("shape-best.csv")) && r.saved;
        juce::String x; auto pct = [](const Split& s) {return juce::String(100*s.share, 1) + "% (+-" + juce::String(200*s.error, 1) + ")";}; x << "Shape test, " << juce::Time::getCurrentTime().toString(true, true) << "\r\n" << r.songs << " songs measured\r\n";
        for (int m = 0; m < kShapeMeters; ++m) { int c[kShapeWindows + 1] = {}; for (auto& o : all) if (o.ok) ++c[o.s.clearest(m) + 1]; x << kMeterName[m] << ": clearest at"; for (int w = 0; w < kShapeWindows; ++w) x << "  " << kWindowName[w] << " " << juce::roundToInt(100.0*c[w+1]/r.songs) << "%"; x << "  nothing above chance " << juce::roundToInt(100.0*c[0]/r.songs) << "%\r\n    more contrast in the higher Chart score: " << pct(r.chart[m]) << " at " << kWindowName[r.window[m]] << ";  in charted songs against never charted: " << pct(r.charted[m]) << "   (songs kept aside)\r\n"; }
        folder.getChildFile("shape-result.txt").replaceWithText(x);
    }
    return r;
}

int shapeSelfTest()
{
    int bad = 0; auto check = [&](bool ok, const juce::String& what) { if (!ok) {++bad; std::cout << "FAIL: " << what << "\n";} };
    const std::vector<std::string> names{"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT"};
    auto song = [&](unsigned seed, double secs, double part) { //two shapes taking turns, each held for `part` seconds: open and deep against flat, higher and brighter. 0 = one shape
        std::mt19937 rng(seed); auto u = [&] {return (float)(rng() % 10000)/10000.0f;}; std::vector<float> v; const double win = 4096.0/96000.0; for (int w = 0; w*win < secs; ++w) { const bool b = part > 0 && (int)(w*win/part) % 2 == 1;
            const float db = b ? -1.0f - 1.0f*u() : -3.0f - 12.0f*u(), p = std::pow(10.0f, db/40.0f), z = b ? 60.0f + 60.0f*u() : 200.0f + 700.0f*u(), s = std::pow(p*(b ? 1.2f : 0.7f)*(0.9f + 0.2f*u())*200.0f/300.0f, 2.0f); v.insert(v.end(), {p, p, s, s, z, z}); } return v; };
    const auto slow = shapeSong(names, song(1, 200, 20)), fast = shapeSong(names, song(2, 200, 3)), one = shapeSong(names, song(3, 200, 0)); const auto a = shapeStats(slow), b = shapeStats(fast), c = shapeStats(one);
    check(slow.blocks() > 380 && a.clearest() >= 2 && a.clearest() <= 4, "20-second parts are clearest at 4 to 16 seconds (" + juce::String(a.clearest()) + ")"); check(b.clearest() <= 1, "3-second parts are clearest at 1 or 2 seconds (" + juce::String(b.clearest()) + ")");
    check(c.contrast(3, kShapeAll) < 0.25*a.contrast(3, kShapeAll), "one shape has next to no contrast (" + juce::String(c.contrast(3, kShapeAll), 2) + " against " + juce::String(a.contrast(3, kShapeAll), 2) + ")"); check(b.contrast(5, kShapeAll) < 0.3*b.contrast(1, kShapeAll), "a long window blurs quick changes away");
    check(std::fabs(b.repeat[kShapeAll] - 6) < 0.4 && b.repeats[kShapeAll] > 0.5, "3 + 3 seconds comes back every 6 (" + juce::String(b.repeat[kShapeAll], 2) + ")"); check(c.repeats[kShapeAll] < 0.3, "one shape does not repeat");
    const auto n1 = countShapes(shapeLine(slow, 8), 8), n2 = countShapes(shapeLine(fast, 3), 3), n3 = countShapes(shapeLine(one, 8), 8), n4 = countShapes(shapeLine(fast, 31), 31); check(n1.shapes == 2 && n1.changes > 2 && n1.changes < 4 && n3.shapes == 1 && n3.changes < 0.1 && n2.shapes >= 2 && n2.changes > 12 && n2.changes < 28 && n4.biggest > 0.9, "shapes are counted (" + juce::String(n1.shapes) + ", " + juce::String(n1.changes, 1) + " a minute; " + juce::String(n2.shapes) + ", " + juce::String(n2.changes, 1) + "; " + juce::String(n4.biggest, 2) + ")");
    { const auto line = shapeLine(slow, 8); int blurred = 0; for (auto& s : line) blurred += s.height > 1.0 && s.height < 2.2; double most = 0; for (auto& s : line) most = std::max(most, s.width); check((int)line.size() == slow.blocks() && blurred < 22, "changes stay clean edges in the 3D view (" + juce::String(blurred) + " blurred of " + juce::String((int)line.size()) + ")"); }
    check(shapeSong(names, std::vector<float>(6*2000, 0.0f)).blocks() == 0 && shapeSong({"X"}, {1.0f}).blocks() == 0, "silence has no shape");
    //the whole test: the songs with a planted difference are found, the files are complete
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("mdark-shape-test"); folder.deleteRecursively(); folder.createDirectory(); auto data = std::make_shared<std::vector<std::vector<float>>>(); std::vector<DeepSong> s; auto nm = std::make_shared<const std::vector<std::string>>(names);
    for (int i = 0; i < 240; ++i) { DeepSong d; d.id = "s" + juce::String(i); d.artist = "Artist " + juce::String(i); d.year = 1960 + (i/3)*5 % 50; d.side = i % 3 == 2 ? 3 : i % 3; data->push_back(song(500u + (unsigned)i, 60, i % 3 == 1 ? 8 : 0)); d.names = nm; const size_t at = (size_t)i; d.values = [data, at]() -> const std::vector<float>& {return (*data)[at];}; d.info = {juce::String(d.year)}; s.push_back(d); }
    const auto r = shapeTest(s, {"year"}, folder, [](double, const juce::String&) {}, [] {return 0;}); check(r.songs == 240 && r.chart[kShapeAll].share > 0.9 && r.charted[kShapeAll].share > 0.9, "a planted difference is found (" + juce::String(r.chart[kShapeAll].share, 2) + ")");
    { Table t; check(t.load(folder.getChildFile("shape-songs.csv")) && t.rows.size() == 240 && t.header.size() == 1 + 1 + 3 + 12 + 84 + 324 && t.rows[5].size() == t.header.size(), "shape-songs.csv is complete (" + juce::String(t.header.size()) + " columns)"); Table q; check(q.load(folder.getChildFile("shape-best.csv")) && q.rows.size() == 240, "shape-best.csv"); }
    folder.deleteRecursively(); std::cout << "Shapes: clearest windows found, " << (bad == 0 ? "all right" : "PROBLEMS") << "\n"; return bad;
}

}} // namespace

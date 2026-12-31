#include "BlobShape.h"
#include "LabHints.h"
#include "HitTarget.h"
#include <cmath>
#include <iostream>
#include <random>

namespace mdark { namespace hits {

const int formLengths[kFormLengths] = {94, 375};
namespace { constexpr double kDbEdge[kBlobDb + 1] = {-40, -24, -18, -12, -9, -6, -3, 0, 6}; }

const std::vector<std::string>& blobNames()
{
    static const std::vector<std::string> n = [] {std::vector<std::string> o; for (auto* l : {"_2s", "_4s", "_8s", "_16s", "_32s"}) for (auto* e : {"fill", "next", "any"}) o.push_back(std::string("blob_") + e + l); return o;}(); return n;
}
double blobShare(const std::vector<float>& a, const std::vector<float>& b) { if (a.size() != b.size()) return 0; double s = 0; for (size_t i = 0; i < a.size(); ++i) s += std::sqrt((double)a[i]*b[i]); return s; }

juce::String packBlob(const std::vector<float>& g)
{
    if (g.empty()) return {}; const float most = std::sqrt(*std::max_element(g.begin(), g.end())); std::vector<juce::uint8> q(g.size()); for (size_t i = 0; i < g.size(); ++i) q[i] = most > 0 ? (juce::uint8)juce::roundToInt(255.0f*std::sqrt(g[i])/most) : 0;
    juce::MemoryBlock b; {juce::MemoryOutputStream o(b, false); juce::GZIPCompressorOutputStream z(o, 9); z.write(q.data(), q.size()); z.flush();} return juce::Base64::toBase64(b.getData(), b.getSize());
}
std::vector<float> unpackBlob(const juce::String& s, int cells)
{
    juce::MemoryOutputStream o; if (s.isEmpty() || !juce::Base64::convertFromBase64(o, s)) return {}; juce::MemoryInputStream in(o.getData(), o.getDataSize(), false); juce::GZIPDecompressorInputStream z(in); std::vector<juce::uint8> q((size_t)cells); if (z.read(q.data(), cells) != cells) return {};
    std::vector<float> g((size_t)cells); double all = 0; for (size_t i = 0; i < g.size(); ++i) all += g[i] = (float)q[i]*(float)q[i]; if (all <= 0) return {}; for (float& v : g) v = (float)(v/all); return g;
}

//A dot is shared out between the two nearest cells in each direction, so a song that sits a hair to one side is not suddenly another shape
static void put(std::vector<float>& g, const int (&size)[3], const double (&at)[3], float weight)
{
    int lo[3]; float f[3]; for (int k = 0; k < 3; ++k) {const double x = std::min(std::max(at[k], 0.0), (double)size[k] - 1.0); lo[k] = std::min((int)x, size[k] - 2); f[k] = (float)(x - lo[k]);}
    for (int c = 0; c < 8; ++c) {float w = weight; size_t i = 0; for (int k = 0; k < 3; ++k) {const int up = c >> k & 1; w *= up ? f[k] : 1 - f[k]; i = i*(size_t)size[k] + (size_t)(lo[k] + up);} g[i] += w;}
}

Blob songBlob(const std::vector<std::string>& names, const std::vector<float>& values)
{
    Blob out; struct Dot {int at; float hz, dB, tone;}; std::vector<Dot> dots; const int n = cubeDots(names, values, [&](size_t i, double h, double d, double t, bool) {dots.push_back({(int)i, (float)h, (float)d, (float)t});}); if (n == 0 || dots.size() < 300) return out;
    constexpr int whole[3] = {kBlobHz, kBlobDb, kBlobTone}, form[3] = {kFormSide, kFormSide, kFormSide}; std::vector<std::array<double, 3>> place(dots.size());
    for (size_t i = 0; i < dots.size(); ++i) { //Hz: 20 to 5000 in even steps (about 0.8 octaves); level: where it lies between the middles of the cells
        const double d = dots[i].dB; double y = 0; for (int k = 0; k + 1 < kBlobDb; ++k) {const double a = 0.5*(kDbEdge[k] + kDbEdge[k + 1]), b = 0.5*(kDbEdge[k + 1] + kDbEdge[k + 2]); if (d >= a) y = k + std::min(1.0, (d - a)/(b - a));}
        place[i] = {((double)dots[i].hz - std::log2(20.0))/std::log2(250.0)*kBlobHz - 0.5, y, ((double)dots[i].tone + 24)/4 - 0.5};
    }
    auto done = [](std::vector<float>& g) {double s = 0; for (float v : g) s += v; if (s > 0) for (float& v : g) v = (float)(v/s);};
    out.whole.assign((size_t)kBlobCells, 0); for (auto& p : place) put(out.whole, whole, {p[0], p[1], p[2]}, 1); done(out.whole); out.numbers.assign(blobNames().size(), std::nan(""));
    std::vector<size_t> first((size_t)n + 1, 0); {size_t k = 0; for (int i = 0; i <= n; ++i) {while (k < dots.size() && dots[k].at < i) ++k; first[(size_t)i] = k;}}
    for (int l = 0; l < kCubeLengths; ++l) { //stretch by stretch
        const int len = cubeLengths[l]; std::vector<std::vector<float>> parts; std::vector<char> next; int last = -9, k = 0; double fill = 0;
        for (int i = 0; i + len <= n; i += len, ++k) {
            const size_t a = first[(size_t)i], b = first[(size_t)(i + len)]; if (b - a < 24 || (int)(b - a) < len/2) continue; std::vector<float> g((size_t)kBlobCells, 0); for (size_t q = a; q < b; ++q) put(g, whole, {place[q][0], place[q][1], place[q][2]}, 1); done(g);
            double h = 0; for (float v : g) if (v > 0) h -= v*std::log(v); fill += std::exp(h); parts.push_back(std::move(g)); next.push_back(last == k - 1); last = k;
        }
        if (parts.size() >= 4) {
            double near = 0, any = 0; int nn = 0, na = 0; for (size_t i = 1; i < parts.size(); ++i) if (next[i]) {near += blobShare(parts[i], parts[i-1]); ++nn;} const size_t step = std::max<size_t>(1, parts.size()/40); for (size_t i = 0; i < parts.size(); i += step) for (size_t j = 0; j < i; j += step) {any += blobShare(parts[i], parts[j]); ++na;}
            out.numbers[(size_t)l*3] = fill/(double)parts.size(); if (nn > 0) out.numbers[(size_t)l*3 + 1] = near/nn; if (na > 0) out.numbers[(size_t)l*3 + 2] = any/na;
        }
    }
    for (int l = 0; l < kFormLengths; ++l) { //the shape of a stretch wherever it sits, over all of them
        auto& g = out.form[l]; g.assign((size_t)kFormCells, 0); for (int i = 0; i + formLengths[l] <= n; i += formLengths[l]) {const size_t a = first[(size_t)i], b = first[(size_t)(i + formLengths[l])]; if (b - a < 24) continue; double m[3] = {}; for (size_t q = a; q < b; ++q) {m[0] += dots[q].hz; m[1] += dots[q].dB; m[2] += dots[q].tone;} for (double& v : m) v /= (double)(b - a);
            for (size_t q = a; q < b; ++q) put(g, form, {(dots[q].hz - m[0])/0.5 + 4, (dots[q].dB - m[1])/2.5 + 4, (dots[q].tone - m[2])/2.5 + 4}, 1.0f/(float)(b - a));} done(g);
    }
    return out;
}

BlobResult blobSearch(const std::vector<DeepSong>& songs, const std::vector<Blob>& blobs)
{
    BlobResult r; const size_t n = songs.size(); r.like.assign(n, std::nan("")); std::map<juce::String, int> who; std::vector<int> artist(n, -1); std::vector<char> aside(n, 0); for (size_t i = 0; i < n; ++i) {const auto a = songs[i].artist.trim().toLowerCase(); if (a.isNotEmpty()) artist[i] = who.emplace(a, (int)who.size()).first->second; aside[i] = deepKeptAside(a.isEmpty() ? songs[i].id : songs[i].artist);}
    auto hit = [&](size_t i) {const int s = songs[i].side; return s == 1 || s == 2 ? 1 : s == 3 ? 0 : -1;}; constexpr size_t total = (size_t)(kBlobCells + kFormLengths*kFormCells);
    auto root = [&](size_t i, std::vector<double>& v) {v.clear(); for (float x : blobs[i].whole) v.push_back(std::sqrt((double)x)); for (auto& f : blobs[i].form) for (float x : f) v.push_back(0.5*std::sqrt((double)x));};
    struct Sum {std::vector<double> s[2]; double count[2] = {};}; std::map<int, Sum> years; std::vector<double> v; for (size_t i = 0; i < n; ++i) {if (aside[i] || hit(i) < 0 || !blobs[i].ok()) continue; auto& y = years[blockOf(songs[i].year)]; const int k = hit(i); if (y.s[0].empty()) for (auto& q : y.s) q.assign(total, 0); root(i, v); for (size_t q = 0; q < total; ++q) y.s[k][q] += v[q]; y.count[k] += 1; ++r.learnt;}
    std::vector<double> way(total, 0); double all = 0; for (auto& [b, y] : years) if (y.count[0] >= 3 && y.count[1] >= 3) {const double w = y.count[0]*y.count[1]/(y.count[0] + y.count[1]); all += w; for (size_t q = 0; q < total; ++q) way[q] += w*(y.s[1][q]/y.count[1] - y.s[0][q]/y.count[0]);} if (all <= 0) return r;
    for (size_t i = 0; i < n; ++i) if (blobs[i].ok()) {root(i, v); double s = 0; for (size_t q = 0; q < total; ++q) s += way[q]/all*v[q]; r.like[i] = s;}
    auto split = [&](int kind, bool kept) {std::vector<Sample> x; for (size_t i = 0; i < n; ++i) {const int s = songs[i].side, side = kind == 0 ? (s == 0 || s == 1 ? s : -1) : hit(i); if (side < 0 || (aside[i] != 0) != kept || !std::isfinite(r.like[i]) || (kind == 2 && artist[i] < 0)) continue; x.push_back({kind == 2 ? artist[i] : blockOf(songs[i].year), side, r.like[i]});} return compare(x);};
    r.seen = split(1, false); r.charted = split(1, true); r.chart = split(0, true); r.artist = split(2, true); return r;
}

juce::String blobReport(const BlobResult& r)
{
    auto pct = [](const Split& s) {return s.enough() ? juce::String(100*s.share, 1) + "% (+-" + juce::String(200*s.error, 1) + ")" : juce::String("too few songs");}; juce::String x;
    x << "\r\nTHE BLOB (the space the dots fill, as it is): how much more a song's blob is like the hits' than like the never charted songs', learnt from " << r.learnt << " songs on half of the artists\r\n    where it was learnt " << pct(r.seen) << ";  KEPT ASIDE: hits against never charted, same years " << pct(r.charted) << ";  high against low Chart score " << pct(r.chart) << ";  against the same artist's other songs " << pct(r.artist) << "\r\n    Every song's blob is in blob-songs.csv.\r\n"; return x;
}

int blobSelfTest()
{
    int bad = 0; auto check = [&](bool ok, const juce::String& what) { if (!ok) {++bad; std::cout << "FAIL: " << what << "\n";} }; const std::vector<std::string> names{"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT"};
    //clumps: the dots sit in two places instead of one, with the same average and nearly the same spread
    auto song = [&](unsigned seed, bool clumps, double gain, double tone, bool parts) {std::mt19937 rng(seed); std::normal_distribution<double> g; std::vector<float> v; for (int w = 0; w < 3760; ++w) {const bool top = w % 40 == 0, late = parts && w/750 % 2 == 1; const double side = clumps ? (rng() % 2 ? 0.95 : -0.95) + 0.3*g(rng) : g(rng), dB = top ? -1 : std::min(-1.0, -9 + 3*side), t = tone + (late ? 8 : 0) + 4*(clumps ? side : g(rng)), hz = 200*std::exp2(0.6*g(rng)), peak = std::pow(10.0, (dB + gain)/40), h = 200*0.945433426957143*peak*std::pow(10.0, t/40); const float s = (float)(h*h/90000), z = (float)(22500/hz); v.insert(v.end(), {(float)peak, (float)peak, s, s, z, z});} return v;};
    const auto a = songBlob(names, song(1, false, 0, 0, false)), same = songBlob(names, song(2, false, 0, 0, false)), quiet = songBlob(names, song(1, false, -6, 0, false)), two = songBlob(names, song(3, true, 0, 0, false)), change = songBlob(names, song(4, false, 0, -4, true)); auto sum = [](const std::vector<float>& g) {double s = 0; for (float v : g) s += v; return s;};
    check(a.ok() && std::fabs(sum(a.whole) - 1) < 1e-4 && std::fabs(sum(a.form[0]) - 1) < 1e-4, "a blob adds up to 1"); check(blobShare(a.whole, same.whole) > 0.97 && blobShare(a.whole, quiet.whole) > 0.999, "the same music gives the same blob, at any level (" + juce::String(blobShare(a.whole, same.whole), 3) + ", " + juce::String(blobShare(a.whole, quiet.whole), 4) + ")");
    check(blobShare(a.form[1], two.form[1]) < blobShare(a.form[1], same.form[1]) - 0.05, "two clumps are another shape than one (" + juce::String(blobShare(a.form[1], two.form[1]), 3) + " against " + juce::String(blobShare(a.form[1], same.form[1]), 3) + ")"); check(change.numbers[10] < a.numbers[10] - 0.1 && change.numbers[0] > 1, "verse and chorus share less space (" + juce::String(change.numbers[10], 2) + " against " + juce::String(a.numbers[10], 2) + ")");
    double least = 99, most = -99; for (unsigned seed : {1u, 3u, 4u}) { //the hit target reads the same blob window by window, on the flat map (the level added up)
        const auto v = song(seed, seed == 3, -3.0*seed, 0.5*seed, seed == 4); const auto s = songBlob(names, v); mdhit::Live live; for (size_t w = 0; w + 6 <= v.size(); w += 6) live.window(v[w], v[w+1], v[w+2], v[w+3], v[w+4], v[w+5]); live.scored(0.3, 0.4); live.scored(0.2, 0.4);
        auto like = [](const std::vector<float>& g, int hz, int dB, int tone, const float* k) {double o = 0; for (int i = 0; i < hz; ++i) for (int t = 0; t < tone; ++t) {double q = 0; for (int d = 0; d < dB; ++d) q += g[(size_t)((i*dB + d)*tone + t)]; o += k[i*tone + t]*std::sqrt(q);} return o;};
        const double slow = like(s.whole, kBlobHz, kBlobDb, kBlobTone, mdhit::kBlobWhole) + like(s.form[0], 9, 9, 9, mdhit::kBlobForm4) + like(s.form[1], 9, 9, 9, mdhit::kBlobForm16) - mdhit::kBlobStart, now = live.get().v[mdhit::kBlob]; least = std::min(least, now); most = std::max(most, now); check(std::fabs(slow - now) < 0.01, "the hit target's blob is this one (" + juce::String(now, 3) + " = " + juce::String(slow, 3) + ")");
    }
    check(most - least > 0.2, "different songs read differently in it (" + juce::String(least, 2) + " to " + juce::String(most, 2) + ")");
    {const auto b = unpackBlob(packBlob(a.whole), kBlobCells); check(b.size() == a.whole.size() && blobShare(a.whole, b) > 0.999, "a blob survives the file");} check(!songBlob(names, std::vector<float>(6*2000, 0.0f)).ok(), "silence has no blob");
    std::vector<DeepSong> s; std::vector<Blob> m; for (int i = 0; i < 240; ++i) {DeepSong q; q.id = "s" + juce::String(i); q.artist = "Artist " + juce::String(i/3); q.year = 1960 + (i/60)*5; q.side = i % 3 == 2 ? 3 : i % 3; s.push_back(q); m.push_back(songBlob(names, song(50u + (unsigned)i, q.side != 3 && i % 5 != 0, 0, 0.1*(i % 7), false)));}
    const auto r = blobSearch(s, m); check(r.charted.share > 0.75 && r.learnt > 60, "a planted difference in shape is found on the artists kept aside (" + juce::String(r.charted.share, 2) + ")"); for (int i = 0; i < 240; ++i) s[(size_t)i].side = (i*7919 % 13) % 2 ? 3 : 1; const auto luck = blobSearch(s, m); check(std::fabs(luck.charted.share - 0.5) < 0.17, "luck is not (" + juce::String(luck.charted.share, 2) + ")");
    std::cout << "The blob: " << (bad == 0 ? "all right" : "PROBLEMS") << "\n"; return bad;
}

}} // namespace

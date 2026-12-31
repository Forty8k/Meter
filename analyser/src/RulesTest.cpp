#include "RulesTest.h"
#include "LabHints.h"
#include <atomic>
#include <cmath>
#include <iostream>
#include <mutex>
#include <random>

namespace mdark { namespace hits {

namespace {
enum R { kPast, kPastFull, kUnder, kBand, kM50, kM90, kM95, kM99, kMost, kFull99, kLimit, kPastLevel, kM99Level, kEvenPeak, kEvenSlew, kEvenZero, kAreaPeak, kAreaSlew, kAreaZero, kCloudF, kCloudD, kAboveLine, kNearLine, kRed, kRedGap, kRedEven, kBlue, kBlueSize, kBlueSpread,
    kCentre, kCentreRange, kCentreHome, kCentreHigh, kSlewLine, kSlewLine90, kSlewOver, kClip, kClipLong, kEven,
    kRedArea, kRed2, kRed8, kRedMissing, kRedSwing, kPast2, kPastLong, kLean, kTone0, kTone4, kTone8, kTone14, kRules };
constexpr double kSec = 4096.0/96000.0;
double at(std::vector<double>& v, double q) { if (v.empty()) return std::nan(""); const size_t i = (size_t)std::min((double)(v.size() - 1), std::floor(q*(double)v.size())); std::nth_element(v.begin(), v.begin() + (long)i, v.end()); return v[i]; }
double mean(const std::vector<double>& v) { if (v.empty()) return std::nan(""); double s = 0; for (double x : v) s += x; return s/(double)v.size(); }
//how evenly values fill the range they cover (its outer twentieths left out): 1 = the same number everywhere, near 0 = all in one place
double evenness(std::vector<double>& v, double& area)
{
    const double lo = at(v, 0.05), hi = at(v, 0.95); area = hi - lo; if (v.size() < 40 || area < 1.0e-6) return std::nan(""); constexpr int n = 10; double c[n] = {}, all = 0, h = 0;
    for (double x : v) if (x >= lo && x <= hi) {c[std::min(n - 1, (int)((x - lo)/area*n))] += 1; all += 1;} for (double x : c) if (x > 0) h -= x/all*std::log(x/all); return h/std::log((double)n);
}
}
const std::vector<std::string>& ruleNames()
{
    static const std::vector<std::string> n{"past_limit", "past_full", "under_share", "in_band", "margin_p50", "margin_p90", "margin_p95", "margin_p99", "margin_max", "over_full_p99", "limit_db", "past_limit_matched", "margin_p99_matched", "even_peak", "even_slew", "even_zero", "area_peak", "area_slew", "area_zero", "cloud_foundation", "cloud_detail",
        "above_slew_line", "near_slew_line", "red_share", "red_gap_s", "red_even", "blue_share", "blue_size", "blue_spread", "centre_hz", "centre_range_oct", "centre_home", "centre_over_1k", "slew_line", "slew_line_p90", "slew_line_over", "clip_share", "clip_longest_s", "even_all",
        "red_area", "red_2s", "red_8s", "red_missing_s", "red_swing", "past_2s", "past_longest_s", "tone_lean", "tone_top", "tone_4", "tone_8", "tone_14"};
    jassert((int)n.size() == kRules); return n;
}
const std::vector<Rule>& chrisRules()
{
    static const std::vector<Rule> r{{"Highs stay under the RMS line", "fewer moments past his limit", kPast, -1}, {"Clouds evenly spread", "dots spread more evenly in all three sections", kEven, 1}, {"Dots cover a broad area", "taller cloud in punch", kAreaPeak, 1}, {"Tonal centre moves about", "the foundation line covers more octaves", kCentreRange, 1}, {"Big blue dots", "more moments that sound loud", kBlue, 1}, {"No long clipping", "shorter time spent clipping", kClip, -1},
        {"Red area keeps coming back", "his idea, the key: more of the 2 second stretches reach the red area of tone", kRed2, 1}, {"Never long past the limit", "his idea, the clamp: the longest stretch of highs past the limit is shorter", kPastLong, -1}};
    return r;
}

std::vector<double> songRules(const std::vector<std::string>& names, const std::vector<float>& values)
{
    std::vector<double> o((size_t)kRules, std::nan("")); const size_t k = names.size(); if (k == 0) return o; static const char* const need[] = {"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT", "BRMS_LEFT", "BRMS_RIGHT", "BSLW_LEFT", "BSLW_RIGHT", "BZER_LEFT", "BZER_RIGHT"};
    size_t c[12]; for (int i = 0; i < 12; ++i) {const auto f = std::find(names.begin(), names.end(), need[i]); if (f == names.end()) return o; c[i] = (size_t)(f - names.begin());}
    const size_t n = values.size()/k; if (n < 700) return o; std::vector<double> p(n); for (size_t i = 0; i < n; ++i) p[i] = 40.0*std::log10(std::max((double)std::max(values[i*k + c[0]], values[i*k + c[1]]), 1.0e-4));
    auto sorted = p; const double loud = at(sorted, 0.95); if (loud < -60) return o; size_t a = 0, b = n; while (a < n && p[a] < loud - 40) ++a; while (b > a && p[b-1] < loud - 40) --b; if (b - a < 700) return o;
    const auto level = levelMatched(names, values); const double m = (double)(b - a);
    //1. HIGHS against the RMS line. A slew dot stands at sqrt(slew)*300, the RMS line at sqrt(rms)*205 in the section above (200 = the edge between them)
    std::vector<double> margin, marginLevel, full, limits, peaks, slewLine, centre; double past = 0, over = 0, pastLevel = 0, red = 0, blue = 0, blueSize = 0, clipped = 0, run = 0, longest = 0, above = 0, near = 0, home = 0, high = 0, lineOver = 0, lastRed = -1; std::vector<double> gaps, reds((size_t)std::ceil(m/94.0), 0), blueAt;
    auto height = [&](const float* v, double& lim) { lim = 200.0 + 205.0*std::sqrt((double)std::max({0.0f, v[c[6]], v[c[7]]})); return std::sqrt((double)std::max({0.0f, v[c[2]], v[c[3]]}))*300.0; };
    std::vector<double> yP, yS, yZ, evenP, evenS, evenZ, areaP, areaS, areaZ, cloudF, cloudD; double cellF[144] = {}, cellD[144] = {}, cellN = 0;
    auto block = [&] { //every 8 seconds: how evenly each cloud is spread, and how much of each map it covers
        if (yP.size() < 200) {yP.clear(); yS.clear(); yZ.clear(); std::fill(std::begin(cellF), std::end(cellF), 0.0); std::fill(std::begin(cellD), std::end(cellD), 0.0); cellN = 0; return;}
        auto put = [](std::vector<double>& v, std::vector<double>& e, std::vector<double>& s) {double area = 0; const double x = evenness(v, area); if (std::isfinite(x)) e.push_back(x); s.push_back(area); v.clear();}; put(yP, evenP, areaP); put(yS, evenS, areaS); put(yZ, evenZ, areaZ);
        auto cover = [&](double* q, std::vector<double>& out) {double h = 0; for (int i = 0; i < 144; ++i) {if (q[i] > 0) h -= q[i]/cellN*std::log(q[i]/cellN); q[i] = 0;} out.push_back(std::exp(h));}; cover(cellF, cloudF); cover(cellD, cloudD); cellN = 0;
    };
    for (size_t i = a, in = 0; i < b; ++i) {
        const float* v = &values[i*k]; double lim, limL; const double h = height(v, lim), hl = height(&level[i*k], limL), peak = std::pow(10.0, p[i]/40.0)*200.0; const bool sounds = p[i] > loud - 40;
        margin.push_back(40.0*std::log10(std::max(h, 0.5)/lim)); marginLevel.push_back(40.0*std::log10(std::max(hl, 0.5)/limL)); full.push_back(40.0*std::log10(std::max(h, 0.5)/200.0)); limits.push_back(40.0*std::log10(lim/200.0)); past += h > lim; over += h > 200.0; pastLevel += hl > limL;
        const double line = std::sqrt((double)std::max({0.0f, v[c[8]], v[c[9]]}))*825.0; slewLine.push_back(line); lineOver += line > 200.0; if (sounds) {above += h > line; near += h > line*0.8 && h < line*1.25;}
        const double dot = peak*0.32/(std::fabs(peak*0.945433426957143 - h) + 6.18033988749894); if (dot > 1.0) {blue += 1; blueSize += dot; blueAt.push_back(peak);} else if (h > peak && sounds) {red += 1; const double t = (double)(i - a)*kSec; if (lastRed >= 0) gaps.push_back(t - lastRed); lastRed = t; reds[(i - a)/94] += 1;}
        if (peak > 196.0) {clipped += 1; run += kSec; longest = std::max(longest, run);} else run = 0;
        const double bz = 0.5*(double)std::max({2.0f, v[c[10]], v[c[11]]}), hz = 22500.0/bz; centre.push_back(std::log2(hz)); home += hz >= 400 && hz <= 1000; high += hz > 1000;
        for (int s = 0; s < 2; ++s) { const double q = v[c[(size_t)s]]*200.0, z = std::min(std::max(std::sqrt((double)std::max(0.0f, v[c[(size_t)s + 4]]))*6.0 - 6.0, 0.0), 192.0), bass = std::min(std::max(std::sqrt(z)*16.2 - 20.0, 0.0), 199.0), sh = std::sqrt((double)std::max(0.0f, v[c[(size_t)s + 2]]))*300.0; if (q < 2) continue;
            yP.push_back(q); yS.push_back(sh); yZ.push_back(bass); const int row = std::min(11, (int)(q/200.0*12)), x1 = std::min(11, (int)((199.0 - bass)/200.0*12)), x2 = std::min(11, std::max(0, (int)((40.0*std::log10(std::max(sh, 0.5)/(q*0.945433426957143)) + 24.0)/4.0))); cellF[row*12 + x1] += 1; cellD[row*12 + x2] += 1; cellN += 1; }
        if (++in == 188) {block(); in = 0;}
    }
    o[kPast] = past/m; o[kPastFull] = over/m; o[kUnder] = over >= 20 ? 1.0 - past/over : std::nan(""); o[kBand] = (over - past)/m; o[kPastLevel] = pastLevel/m; o[kM50] = at(margin, 0.5); o[kM90] = at(margin, 0.9); o[kM95] = at(margin, 0.95); o[kM99] = at(margin, 0.99); o[kMost] = *std::max_element(margin.begin(), margin.end()); o[kFull99] = at(full, 0.99); o[kLimit] = mean(limits); o[kM99Level] = at(marginLevel, 0.99);
    //2. EVENNESS and size of the clouds
    o[kEvenPeak] = mean(evenP); o[kEvenSlew] = mean(evenS); o[kEvenZero] = mean(evenZ); o[kAreaPeak] = mean(areaP); o[kAreaSlew] = mean(areaS); o[kAreaZero] = mean(areaZ); o[kCloudF] = mean(cloudF); o[kCloudD] = mean(cloudD); o[kEven] = (o[kEvenPeak] + o[kEvenSlew] + o[kEvenZero])/3;
    //3. the split at the slew line, the red and the blue dots
    o[kAboveLine] = above/m; o[kNearLine] = near/m; o[kRed] = red/m; o[kRedGap] = gaps.empty() ? m*kSec : mean(gaps); { const double r = mean(reds); double q = 0; for (double x : reds) q += (x - r)*(x - r); o[kRedEven] = red >= 10 ? -std::sqrt(q/(double)reds.size())/r : std::nan(""); }
    o[kBlue] = blue/m; o[kBlueSize] = blue > 0 ? blueSize/blue : 0; o[kBlueSpread] = blueAt.size() >= 20 ? at(blueAt, 0.9) - at(blueAt, 0.1) : 0;
    //4. the tonal centre (over 2 seconds), the slew line, clipping
    { std::vector<double> two; for (size_t i = 0; i + 47 <= centre.size(); i += 47) {double s = 0; for (size_t j = 0; j < 47; ++j) s += centre[i + j]; two.push_back(s/47);} o[kCentre] = std::pow(2.0, mean(centre)); o[kCentreRange] = at(two, 0.9) - at(two, 0.1); o[kCentreHome] = home/m; o[kCentreHigh] = high/m; }
    //5. THE RED AREA over time (a key in a lock: does the song get there, and does it keep coming back), and long stretches past the limit (a clamp). Level-matched, so headroom in the file plays no part.
    //6. does the tone lean with level: are the quieter moments of a song brighter or warmer than its loud ones (should warm / balanced / bright on the map lean like the line for highs)
    {
        const size_t len = b - a, two = 47, eight = 188; std::vector<char> in(len), out(len); std::vector<double> tones[4], x, y; double all = 0;
        for (size_t i = 0; i < len; ++i) {
            const float* v = &level[(a + i)*k]; double limL; const double h = height(v, limL), dB = 40.0*std::log10(std::max((double)std::max(v[c[0]], v[c[1]]), 1.0e-4)); in[i] = h > 200.0; out[i] = h > limL; all += in[i];
            if (dB < -24 || h < 0.5) continue; const double tone = std::min(std::max(40.0*std::log10(h/(std::pow(10.0, dB/40.0)*200.0*0.945433426957143)), -24.0), 24.0); //(the scale of the detail map)
            x.push_back(dB); y.push_back(tone); tones[dB > -4 ? 0 : dB > -8 ? 1 : dB > -14 ? 2 : 3].push_back(tone);
        }
        auto stretches = [&](const std::vector<char>& w, size_t size, double least, double* longest) {double n = 0, hit = 0, run = 0, most = 0; for (size_t i = 0; i + size <= len; i += size) {double q = 0; for (size_t j = 0; j < size; ++j) q += w[i + j]; ++n; if (q >= least) {++hit; run += (double)size*kSec; most = std::max(most, run);} else run = 0;} if (longest != nullptr) *longest = most; return hit/n;};
        o[kRedArea] = all/m; o[kRed2] = stretches(in, two, 1, nullptr); o[kRed8] = stretches(in, eight, 1, nullptr); double gap = 0, most = 0; for (char q : in) {gap = q ? 0 : gap + 1; most = std::max(most, gap);} o[kRedMissing] = most*kSec;
        std::vector<double> part; for (size_t i = 0; i + eight <= len; i += eight) {double q = 0; for (size_t j = 0; j < eight; ++j) q += in[i + j]; part.push_back(q/(double)eight);} const double avg = mean(part); double sq = 0; for (double q : part) sq += (q - avg)*(q - avg); o[kRedSwing] = std::sqrt(sq/(double)part.size());
        o[kPast2] = stretches(out, two, 4.7, &o[kPastLong]); //a stretch counts when a tenth of its moments are past
        if (x.size() >= 300) {const double mx = mean(x), my = mean(y); double xx = 0, xy = 0; for (size_t i = 0; i < x.size(); ++i) {xx += (x[i] - mx)*(x[i] - mx); xy += (x[i] - mx)*(y[i] - my);} if (xx > (double)x.size()) o[kLean] = -10.0*xy/xx;} //dB brighter for every 10 dB quieter
        const int band[4] = {kTone0, kTone4, kTone8, kTone14}; for (int i = 0; i < 4; ++i) if (tones[i].size() >= 40) o[(size_t)band[i]] = at(tones[i], 0.5);
    }
    o[kSlewLine] = mean(slewLine); o[kSlewLine90] = at(slewLine, 0.9); o[kSlewOver] = lineOver/m; o[kClip] = clipped/m; o[kClipLong] = longest; return o;
}

RulesResult rulesTest(const std::vector<DeepSong>& songs, const juce::StringArray& infoNames, const juce::File& folder, std::function<void(double, const juce::String&)> progress, std::function<int()> shouldStop)
{
    RulesResult r; const size_t n = songs.size(); std::vector<std::vector<double>> all(n), cube(n); std::vector<Blob> blob(n); std::atomic<size_t> done{0}; std::mutex lock;
    parallel(n, [&](size_t i) {
        if (shouldStop() == 0) try { all[i] = songRules(*songs[i].names, songs[i].values()); cube[i] = cubeMeasures(*songs[i].names, songs[i].values()); blob[i] = songBlob(*songs[i].names, songs[i].values()); } catch (...) {} //one damaged track must never take the app down
        const size_t d = ++done; if (d % 16 == 0) {const std::lock_guard<std::mutex> g(lock); progress(0.97*(double)d/(double)n, "Measuring Chris's rules: " + juce::String((int)d) + " of " + juce::String((int)n));}
    });
    if (shouldStop() != 0) {r.stopped = true; r.problem = "Stopped. Nothing was saved."; return r;}
    auto ok = [&](size_t i) {return all[i].size() == (size_t)kRules && std::isfinite(all[i][kPast]);}; for (size_t i = 0; i < n; ++i) r.songs += ok(i); if (r.songs == 0) {r.problem = "No track has enough music in it for this."; return r;}
    std::map<juce::String, int> who; std::vector<int> artist(n, -1); for (size_t i = 0; i < n; ++i) { const auto a = songs[i].artist.trim().toLowerCase(); if (a.isNotEmpty()) artist[i] = who.emplace(a, (int)who.size()).first->second; }
    for (auto& rule : chrisRules()) for (int kind = 0; kind < 3; ++kind) { //the rules are his and nothing is chosen here, so every song counts
        std::vector<Sample> x; for (size_t i = 0; i < n; ++i) { const int s = songs[i].side, side = kind == 0 ? (s == 0 || s == 1 ? s : -1) : (s == 1 || s == 2 ? 1 : s == 3 ? 0 : -1); if (side < 0 || !ok(i) || (kind == 2 && artist[i] < 0)) continue; x.push_back({kind == 2 ? artist[i] : blockOf(songs[i].year), side, rule.sign*all[i][(size_t)rule.at]}); }
        (kind == 0 ? r.chart : kind == 1 ? r.charted : r.artist).push_back(compare(x)); }
    { double u[2] = {}, t[2] = {}; for (size_t i = 0; i < n; ++i) { const int s = songs[i].side; if (!ok(i) || s < 1) continue; const int g = s == 3; t[g] += 1; u[g] += all[i][kPast] < 0.01; } r.under = t[0] > 0 ? u[0]/t[0] : 0; r.underNever = t[1] > 0 ? u[1]/t[1] : 0; }
    progress(0.975, "Looking for patterns in the cube"); r.cube = cubeSearch(songs, cube); r.blob = blobSearch(songs, blob); if (shouldStop() == 2) {r.stopped = true; r.problem = "Stopped. Nothing was saved."; return r;}
    progress(0.985, "Saving the files");
    if (folder != juce::File()) {
        auto num = [](double v) {if (!std::isfinite(v)) return juce::String(); char b[32]; std::snprintf(b, sizeof b, "%.5g", v); return juce::String(b);};
        Table t; t.header = juce::StringArray{"id"}; t.header.addArray(infoNames); t.header.add("side"); t.header.add("kept_aside"); for (auto* names : {&ruleNames(), &cubeNames()}) for (auto& x : *names) t.header.add(juce::String(x));
        for (size_t i = 0; i < n; ++i) { if (!ok(i)) continue; juce::StringArray c{songs[i].id}; c.addArray(songs[i].info); c.add(juce::String(songs[i].side)); c.add(deepKeptAside(songs[i].artist.trim().isEmpty() ? songs[i].id : songs[i].artist) ? "1" : "0"); for (double v : all[i]) c.add(num(v)); for (size_t q = 0; q < cubeNames().size(); ++q) c.add(q < cube[i].size() ? num(cube[i][q]) : juce::String()); t.rows.push_back(std::move(c)); }
        r.saved = t.save(folder.getChildFile("rules-songs.csv")); juce::String x; auto pct = [](const Split& s) {return s.enough() ? juce::String(100*s.share, 1) + "% (+-" + juce::String(200*s.error, 1) + ")" : juce::String("too few songs");};
        x << "Chris's rules, " << juce::Time::getCurrentTime().toString(true, true) << "\r\n" << r.songs << " songs measured. How often the first of a pair follows the rule more than the second (50% = no difference)\r\n"; const auto& rules = chrisRules();
        for (size_t i = 0; i < rules.size(); ++i) x << rules[i].name << " (" << rules[i].say << ")\r\n    high against low Chart score " << pct(r.chart[i]) << ";  hits against never charted, same years " << pct(r.charted[i]) << ";  same artist " << pct(r.artist[i]) << "\r\n";
        x << "Under 1 in 100 moments past his limit for highs: " << juce::roundToInt(100*r.under) << "% of the hits, " << juce::roundToInt(100*r.underNever) << "% of the never charted songs\r\n";
        { std::vector<double> v[2]; for (size_t i = 0; i < n; ++i) if (ok(i) && songs[i].side >= 1 && std::isfinite(all[i][kLean])) v[songs[i].side == 3].push_back(all[i][kLean]); auto say = [&](std::vector<double>& q) {return q.empty() ? juce::String("-") : juce::String(at(q, 0.5), 1) + " dB (" + juce::String(at(q, 0.15), 1) + " to " + juce::String(at(q, 0.85), 1) + ")";}; x << "Tone against level: for every 10 dB quieter the music is this much brighter (+) or warmer (-): hits " << say(v[0]) << ", never charted " << say(v[1]) << "\r\n"; }
        { //the blobs in a file of their own
            Table b; b.header = juce::StringArray{"id", "year", "side", "kept_aside", "blob_like_hits"}; for (auto& q : blobNames()) b.header.add(juce::String(q)); b.header.add("whole"); b.header.add("form_4s"); b.header.add("form_16s");
            for (size_t i = 0; i < n; ++i) {if (!ok(i) || !blob[i].ok()) continue; juce::StringArray c{songs[i].id, juce::String(songs[i].year), juce::String(songs[i].side), deepKeptAside(songs[i].artist.trim().isEmpty() ? songs[i].id : songs[i].artist) ? "1" : "0", num(i < r.blob.like.size() ? r.blob.like[i] : std::nan(""))}; for (double v : blob[i].numbers) c.add(num(v)); c.add(packBlob(blob[i].whole)); for (auto& f : blob[i].form) c.add(packBlob(f)); b.rows.push_back(std::move(c));}
            r.saved = b.save(folder.getChildFile("blob-songs.csv")) && r.saved;
        }
        x << cubeReport(r.cube) << blobReport(r.blob); r.saved = folder.getChildFile("rules-result.txt").replaceWithText(x) && r.saved;
    }
    return r;
}

int rulesSelfTest()
{
    int bad = 0; auto check = [&](bool ok, const juce::String& what) { if (!ok) {++bad; std::cout << "FAIL: " << what << "\n";} };
    const std::vector<std::string> names{"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT", "BSLW_LEFT", "BSLW_RIGHT", "BZER_LEFT", "BZER_RIGHT", "BRMS_LEFT", "BRMS_RIGHT"};
    //bright: how high the brightest dots stand against the limit (1 = just at it); flat: every peak alike; wander: octaves the tonal centre moves over
    auto song = [&](unsigned seed, double bright, bool flat, double wander) { std::mt19937 rng(seed); auto u = [&] {return (float)(rng() % 10000)/10000.0f;}; std::vector<float> v; const float rms = 0.2f; const double lim = 200 + 205*std::sqrt(0.2);
        for (int w = 0; w < 3000; ++w) { const float p = flat ? 0.9f + 0.001f*u() : 0.3f + 0.65f*u(), h = (float)(w % 20 == 0 ? lim*bright : 40 + 100*u()), s = (h/300)*(h/300), z = 100 + 400*u(), bz = (float)(45000.0/(500.0*std::pow(2.0, wander*std::sin(w/300.0)))); v.insert(v.end(), {p, p, s, s, z, z, 0.01f, 0.01f, bz, bz, rms, rms}); } return v; };
    const auto a = songRules(names, song(1, 0.97, false, 0.5)), b = songRules(names, song(2, 1.03, false, 0.0)), c = songRules(names, song(3, 0.5, true, 0.0)); int none = 0; for (double x : a) none += !std::isfinite(x);
    check(none == 0 && a.size() == ruleNames().size(), "every rule of a normal song has a value (" + juce::String(none) + " without)"); check(a[kPast] == 0 && std::fabs(b[kPast] - 0.05) < 0.002 && std::fabs(a[kPastFull] - 0.05) < 0.002 && a[kUnder] == 1 && b[kUnder] == 0, "highs just under and just over the RMS line are told apart");
    check(std::fabs(a[kLimit] - 40*std::log10((200 + 205*std::sqrt(0.2))/200)) < 1.0e-3 && std::fabs(b[kM99] - 40*std::log10(1.03)) < 0.01, "the limit in dB (" + juce::String(a[kLimit], 2) + ")"); check(a[kAreaPeak] > 100 && c[kAreaPeak] < 1 && a[kEvenPeak] > 0.97, "even and broad against flat (" + juce::String(a[kAreaPeak], 0) + ", " + juce::String(c[kAreaPeak], 1) + ")");
    check(std::fabs(a[kCentre] - 500) < 50 && std::fabs(a[kCentreRange] - 0.95) < 0.08 && b[kCentreRange] < 0.001 && a[kCentreHome] > 0.6, "the tonal centre (" + juce::String(a[kCentre], 0) + " Hz, " + juce::String(a[kCentreRange], 2) + " octaves)"); check(!std::isfinite(songRules(names, std::vector<float>(12*2000, 0.0f))[0]) && !std::isfinite(songRules({"X"}, {1.0f})[0]), "silence has no rules");
    { //the red area over time and the lean of the tone, on songs built to order (peaks at the level match's ceiling once a second, so its gain stays 1)
        auto built = [&](int from, int to, double height, double lean) {std::vector<float> v; std::mt19937 rng(5); for (int w = 0; w < 3760; ++w) {const double dB = w % 23 == 0 ? -1.0 : -2.0 - 18.0*(double)(rng() % 1000)/1000.0; const float p = (float)std::pow(10.0, dB/40.0); double h = 0.945433426957143*200*p*std::pow(10.0, (-6.0 - lean*dB/10.0)/40.0); if (w >= from && w < to && w % 4 == 0) h = height; const float s = (float)((h/300)*(h/300)); v.insert(v.end(), {p, p, s, s, 300.f, 300.f, 0.01f, 0.01f, 90.f, 90.f, 0.2f, 0.2f});} return v;};
        const auto half = songRules(names, built(0, 1880, 210, 0)), never = songRules(names, built(0, 0, 0, 2)), wild = songRules(names, built(940, 1880, 400, 0)); const double sec = kSec*188;
        check(std::fabs(half[kRedArea] - 0.125) < 0.001 && std::fabs(half[kRed2] - 0.5) < 0.01 && std::fabs(half[kRed8] - 0.5) < 0.001 && std::fabs(half[kRedMissing] - 10*sec) < 1 && std::fabs(half[kRedSwing] - 0.125) < 0.001 && half[kPast2] == 0 && half[kPastLong] == 0, "red in the first half only (" + juce::String(half[kRedArea], 3) + ", " + juce::String(half[kRed2], 2) + ", " + juce::String(half[kRedMissing], 0) + " s)");
        check(never[kRedArea] == 0 && never[kRed8] == 0 && std::fabs(never[kLean] - 2) < 0.05 && never[kTone14] > never[kTone0] + 2 && std::fabs(never[kTone0] + 5.5) < 0.6, "no red at all, and quieter is brighter (" + juce::String(never[kLean], 2) + " dB)"); check(std::fabs(wild[kPast2] - 0.25) < 0.01 && std::fabs(wild[kPastLong] - 5*sec) < 1, "a long stretch past the limit (" + juce::String(wild[kPastLong], 0) + " s)");
    }
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("mdark-rules-test"); folder.deleteRecursively(); folder.createDirectory(); auto data = std::make_shared<std::vector<std::vector<float>>>(); std::vector<DeepSong> s; auto nm = std::make_shared<const std::vector<std::string>>(names);
    for (int i = 0; i < 120; ++i) { DeepSong d; d.id = "s" + juce::String(i); d.artist = "Artist " + juce::String(i/3); d.year = 1960 + (i/12)*5; d.side = i % 3 == 2 ? 3 : i % 3; data->push_back(song(900u + (unsigned)i, i % 3 == 1 ? 0.9 : 0.99 + 0.001*(i % 40), false, 0.2)); d.names = nm; const size_t q = (size_t)i; d.values = [data, q]() -> const std::vector<float>& {return (*data)[q];}; d.info = {juce::String(d.year)}; s.push_back(d); }
    const auto r = rulesTest(s, {"year"}, folder, [](double, const juce::String&) {}, [] {return 0;}); check(r.songs == 120 && r.chart[0].share > 0.75 && r.charted[0].share > 0.75 && r.artist[0].share > 0.75 && r.artist[0].bigger == 40, "a planted difference is found, also within an artist (" + juce::String(r.chart[0].share, 2) + ", " + juce::String(r.artist[0].share, 2) + ")");
    { Table t; check(t.load(folder.getChildFile("rules-songs.csv")) && t.rows.size() == 120 && t.header.size() == 4 + (int)ruleNames().size() + (int)cubeNames().size() && t.rows[7].size() == t.header.size() && folder.getChildFile("rules-result.txt").getSize() > 300 && t.load(folder.getChildFile("blob-songs.csv")) && t.rows.size() == 120, "the files are complete"); }
    folder.deleteRecursively(); std::cout << "Chris's rules: " << (bad == 0 ? "all right" : "PROBLEMS") << "\n"; return bad;
}

}} // namespace

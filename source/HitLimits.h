#pragma once
// THE HIT TARGET in meterDARK: which hits it aims for (the years and the genre you set), and what follows from them. The calculation is in HitTarget.h (the same file as the Analyser's).
// The Analyser writes the hits' readings to <user app data>/meterDARK/hit-target.csv (year, genre, eight numbers and, from 1 Jan 2027, how high the highs are in eight more; no titles). Without that file: the built-in target, all years.
#include "HitTarget.h"
#include <juce_core/juce_core.h>
#include <array>

struct HitTargetFile {
    std::vector<mdhit::Song> songs; juce::Time loadedTime; bool fromFile = false;
    static juce::File file() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("meterDARK").getChildFile("hit-target.csv"); }
    bool reloadIfChanged() { //true when something changed
        const juce::File f = file(); if (!f.existsAsFile()) { if (!fromFile) return false; *this = HitTargetFile(); return true; }
        const juce::Time t = f.getLastModificationTime(); if (fromFile && t == loadedTime) return false;
        juce::StringArray lines; lines.addLines(f.loadFileAsString()); if (lines.size() < 2 || lines[0].trim() != "meterDARK hit target 2") return false; //(half written, or from a newer Analyser)
        std::vector<mdhit::Song> in;
        for (int i = 2; i < lines.size(); ++i) {
            juce::StringArray c; c.addTokens(lines[i], ",", ""); if (c.size() < 2 + mdhit::kReadings) continue;
            mdhit::Song s; s.year = c[0].getIntValue(); s.genre = c[1].toStdString(); s.r.seconds = 200; s.r.ok = true; for (int k = 0; k < mdhit::kReadings; ++k) {s.r.v[k] = c[2 + k].getDoubleValue(); s.r.ok = s.r.ok && std::isfinite(s.r.v[k]);} s.r.highs = c.size() >= 2 + mdhit::kReadings + mdhit::kOverPoints; for (int k = 0; k < mdhit::kOverPoints && s.r.highs; ++k) {const auto t = c[2 + mdhit::kReadings + k].trim(); s.r.over[k] = t.getDoubleValue(); if (t.isEmpty()) s.r.highs = false;} if (s.r.ok) in.push_back(s);
        }
        if ((int)in.size() < mdhit::kFewHits) return false;
        songs = std::move(in); loadedTime = t; fromFile = true; return true;
    }
    mdhit::Target target(int from, int to, const juce::String& genre) const { //the hits of these years and this genre; none there: the genre in all years; no file: the built-in one
        if (fromFile) for (int all = 0; all < 2; ++all) {const auto t = mdhit::fit(songs, all ? 0 : from, all ? 0 : to, genre.toStdString()); if (t.ok()) return t;}
        return mdhit::builtIn();
    }
    int count(int from, int to, const juce::String& genre) const { int n = 0; const auto g = genre.toStdString(); for (auto& s : songs) n += mdhit::chosen(s, from, to, g); return n; }
};

// THE SWING BARS' FACTORY LIMITS, taken from the same hits: the balance point is the middle of the hits, and each end sits past the edge of their zone by what a song swings about on its
// way (measured on 1057 hits: in four out of five, at most a tenth of the song goes past a mark). Broad on purpose: a bar that lights says "hits are rarely here for long".
// (Punch's high end, squashed, is set in the target itself since 1 Jan 2027, because the grade starts at the same place: HitTarget.h, kFlat.)
namespace hitlimits {
constexpr int bar[3][3] = {{0, 9, 1}, {2, 11, 3}, {4, 18, 5}};           // tune settings: low distance, balance point, high distance (foundation, punch, detail)
inline void apply(const mdhit::Target& t, int k, float* tune) {
    static constexpr double past[3][2] = {{0.034, 0.007}, {0.198, 0.0}, {0.108, 0.055}}; const auto& z = t.zone[k];
    auto put = [&](int i, double v) {tune[i] = (float)juce::jlimit(0.02, 0.98, std::round(v*1000.0)/1000.0);};
    put(bar[k][1], z.middle); put(bar[k][0], z.middle - std::max(z.low - past[k][0], 0.02)); put(bar[k][2], std::min(z.high + past[k][1], 0.98) - z.middle);
}
inline bool same(const float* a, const float* b, int k) { for (int i : bar[k]) if (std::fabs(a[i] - b[i]) > 0.0006f) return false; return true; }
inline int followed(const float* tune, const float* factory) { int m = 0; for (int k = 0; k < 3; ++k) if (same(tune, factory, k)) m |= 1 << k; return m; } // the bars you have not changed yourself
// Up to version 16 the factory limits were round numbers; a file or project that still has those takes the new ones.
inline int upgrade(float* tune, const float* factory) {
    static constexpr float was[3][3] = {{0.35f, 0.50f, 0.35f}, {0.30f, 0.50f, 0.30f}, {0.30f, 0.50f, 0.30f}}; int m = 0;
    for (int k = 0; k < 3; ++k) { bool old = true; for (int j = 0; j < 3; ++j) old = old && std::fabs(tune[bar[k][j]] - was[k][j]) < 0.0006f; if (old) {for (int i : bar[k]) tune[i] = factory[i]; m |= 1 << k;} }
    return m;
}
}

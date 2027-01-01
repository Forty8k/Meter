#pragma once
#include "HitSpread.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>
//WHERE THE HITS SIT, for the numbers in the readouts and for every length of time: the middle 70% of the stretches of that length in the hits of your years and genre (HitSpread.h; every genre with 25 hits or more weighs the same, as in the hit target).
//A guide only: none of these numbers is part of a grade. They hardly tell hits from songs that never charted.
namespace hitzones {
enum {warm, balanced, bright, hz, db, tone, across, measures}; //bright: with what is past the line. across: how much the tone changes from one 8 s part to the next
struct Zone {float low = 0.0f, middle = 0.0f, high = 0.0f;};
struct Zones {
    Zone at[measures][4]; int hits = 0; //for 2, 8, 32 seconds and a whole song (taken as 200 s)
    Zone of(int m, float seconds, bool whole) const { //between the measured lengths it slides, on a logarithmic scale of time
        if (whole || m == across) return at[m][3]; static constexpr float len[4] = {2.0f, 8.0f, 32.0f, 200.0f}; if (seconds <= len[0]) return at[m][0]; if (seconds >= len[3]) return at[m][3];
        int i = 0; while (seconds > len[i + 1]) ++i; const float f = std::log(seconds/len[i])/std::log(len[i + 1]/len[i]); const Zone &a = at[m][i], &b = at[m][i + 1]; return {a.low + f*(b.low - a.low), a.middle + f*(b.middle - a.middle), a.high + f*(b.high - a.high)};
    }
};
inline float value(int m, int code) {const float c = (float)code; switch (m) {case warm: case balanced: case bright: return c*c/62500.0f; case hz: return c/100.0f; case db: return c/15.0f; case tone: return c/20.0f; default: return c/40.0f;}}
inline Zones zones(int from, int to, const std::string& genre) //0 = open, "" = all. Too few hits there: the genre in all years, then everything
{
    using namespace hitspread; constexpr int groups = (int)(sizeof(genres)/sizeof(genres[0])); Zones z;
    for (int wider = 0; wider < 3; ++wider) {
        std::vector<const Hit*> in; std::vector<int> size((size_t)groups + 1, 0);
        for (const auto& h : hits) if ((wider > 0 || ((from <= 0 || h.year >= from) && (to <= 0 || h.year <= to))) && (wider > 1 || genre.empty() || genre == genres[h.genre])) {in.push_back(&h); ++size[(size_t)h.genre];}
        if (in.size() < 15) continue;
        int rest = 0; for (int g = 0; g < groups; ++g) if (size[(size_t)g] < 25 || genres[g][0] == 0) rest += size[(size_t)g];
        auto weight = [&](const Hit& h) {const int c = size[(size_t)h.genre]; return 1.0/(c < 25 || genres[h.genre][0] == 0 ? rest : c);};
        auto cut = [&](int m, int first, int many) { //the hits' stretches, each hit by its own 15, 50 and 85% points (or its one number)
            std::vector<std::pair<int, double>> v; double all = 0; for (const Hit* h : in) for (int q = 0; q < many; ++q) {const int c = h->v[first + q]; if (m == across && c == 255) continue; const double w = weight(*h)*(many == 1 ? 1.0 : q == 1 ? 0.4 : 0.3); v.push_back({c, w}); all += w;}
            std::sort(v.begin(), v.end()); auto at = [&](double share) {double c = 0; for (const auto& p : v) {c += p.second/all; if (c >= share) return value(m, p.first);} return v.empty() ? 0.0f : value(m, v.back().first);}; return Zone{at(0.15), at(0.5), at(0.85)};};
        for (int m = 0; m < 6; ++m) {for (int i = 0; i < 3; ++i) z.at[m][i] = cut(m, m*9 + i*3, 3); z.at[m][3] = cut(m, 54 + m, 1);} for (auto& a : z.at[across]) a = cut(across, 60, 1);
        z.hits = (int)in.size(); return z;
    }
    return z;
}
}

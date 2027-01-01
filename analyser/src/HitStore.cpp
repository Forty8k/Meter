#include "HitStore.h"
#include "HitLab.h"
#include "DeepSearch.h"
#include "LabHints.h"
#include "LevelMatch.h"
#include "OriginalScorer.h"
#include "SameSong.h"
#include <iostream>
#include <random>

namespace mdark { namespace hits {

static const char* const kColumns[mdhit::kReadings] = {"foundation", "punch", "detail", "swing", "build", "beat", "top", "blob"};
static juce::String overColumn(int k) { return "over_" + juce::String(k + 1); }   // how high the highs are: dB from Chris's line that kOverAt[k] of the song is above
static juce::String readingsKey() { return "4:" + juce::String(tunableVersionId()); }   // goes up when the measuring changes: everything is then measured again

HitReadings loadHitReadings(const Library& lib)
{
    HitReadings out; Table t; if (!t.load(lib.folder.getChildFile("hit-readings.csv"))) return out;
    const int id = t.col("id"), made = t.col("made_by"), secs = t.col("seconds"); int c[mdhit::kReadings]; for (int k = 0; k < mdhit::kReadings; ++k) if ((c[k] = t.col(kColumns[k])) < 0) return out;
    if (id < 0 || made < 0 || secs < 0) return out;
    int h[mdhit::kOverPoints]; for (int k = 0; k < mdhit::kOverPoints; ++k) if ((h[k] = t.col(overColumn(k))) < 0) return out;
    const auto key = readingsKey();
    for (auto& r : t.rows) if (r[made] == key) { mdhit::Reading x; x.ok = r[secs].isNotEmpty(); x.seconds = r[secs].getDoubleValue(); for (int k = 0; k < mdhit::kReadings; ++k) x.v[k] = r[c[k]].getDoubleValue(); x.highs = x.ok && r[h[0]].isNotEmpty(); for (int k = 0; k < mdhit::kOverPoints && x.highs; ++k) x.over[k] = r[h[k]].getDoubleValue(); out[r[id]] = x; } //(no seconds = measured, but there is no music in it)
    return out;
}
bool saveHitReadings(const Library& lib, const HitReadings& r)
{
    Table t; t.header = juce::StringArray{"id"}; for (auto* c : kColumns) t.header.add(c); for (int k = 0; k < mdhit::kOverPoints; ++k) t.header.add(overColumn(k)); t.header.add("seconds"); t.header.add("made_by"); const auto key = readingsKey();
    for (auto& [id, x] : r) { juce::StringArray row{id}; for (double v : x.v) row.add(x.ok ? juce::String(v, 6) : juce::String()); for (double v : x.over) row.add(x.ok && x.highs ? juce::String(v, 2) : juce::String()); row.add(x.ok ? juce::String(x.seconds, 2) : juce::String()); row.add(key); t.rows.push_back(row); }
    return t.save(lib.folder.getChildFile("hit-readings.csv"));
}
HitYears loadHitYears(const Library& lib) { const auto v = juce::JSON::parse(lib.folder.getChildFile("hit-target.json")); return {(int)v.getProperty("from", 0), (int)v.getProperty("to", 0), v.getProperty("genre", "").toString()}; }
void saveHitYears(const Library& lib, HitYears y) { auto* o = new juce::DynamicObject(); const juce::var v(o); o->setProperty("from", y.from); o->setProperty("to", y.to); o->setProperty("genre", y.genre); lib.folder.getChildFile("hit-target.json").replaceWithText(juce::JSON::toString(v)); }

mdhit::Reading measureHit(const std::string& ver, double sr, const std::vector<std::string>& names, const std::vector<float>& values)
{
    static const char* const need[6] = {"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT"}; int at[6]; if (names.empty()) return {};
    for (int i = 0; i < 6; ++i) { const auto f = std::find(names.begin(), names.end(), need[i]); if (f == names.end()) return {}; at[i] = (int)(f - names.begin()); }
    int rms[2]; for (int i = 0; i < 2; ++i) { const auto f = std::find(names.begin(), names.end(), i == 0 ? "BRMS_LEFT" : "BRMS_RIGHT"); rms[i] = f == names.end() ? -1 : (int)(f - names.begin()); }   //(Chris's RMS line, for the highs)
    mdhit::Live live; for (size_t w = 0; w + names.size() <= values.size(); w += names.size()) { const float* v = &values[w]; live.window(v[at[0]], v[at[1]], v[at[2]], v[at[3]], v[at[4]], v[at[5]], rms[0] < 0 ? -1.0f : std::fmax(v[rms[0]], 0.0f), rms[1] < 0 ? -1.0f : std::fmax(v[rms[1]], 0.0f)); }
    juce::ignoreUnused(sr); Trace t; if (ver != tunableVersionId()) return {}; quickTrace(prepare(names, levelMatched(names, values)), ScoreParams(), t); const double build = fastScore(t, ScoreParams()).build;
    for (size_t w = 0; w < t.windows(); ++w) live.scored(t.v[5*w + 4], build);
    return live.get();
}

HitResult gradeByHits(const Table& idx, const std::map<juce::String, std::map<juce::String, juce::String>>& mine, const std::vector<CustomColumn>& columns, const HitReadings& readings, HitYears years)
{
    HitResult out; const auto keys = tagKeys(columns);
    const int cId = idx.col("id"), cFile = idx.col("file"), cArtist = idx.col("artist"), cGenre = idx.col("genre"), cDur = idx.col("duration_s"); if (cId < 0 || cFile < 0) return out;
    std::vector<SongInfo> info; std::vector<mdhit::Song> songs;
    for (auto& r : idx.rows) {
        const auto rd = readings.find(r[cId]); if (rd == readings.end() || !rd->second.ok) continue;
        const auto u = mine.find(r[cId]); if (u == mine.end()) continue; const Tag tag = readTag(keys, u->second); const double secs = cDur >= 0 ? r[cDur].getDoubleValue() : 0;
        if (tag.year <= 0 || tag.score < kHitScore || secs < 60 || secs > 600) continue;
        auto value = [&](const char* k, int c) { const auto v = u->second.find(k); return v != u->second.end() && v->second.isNotEmpty() ? v->second : c >= 0 ? r[c] : juce::String(); };
        info.push_back({r[cFile], value("artist", cArtist), secs, false}); mdhit::Song s; s.year = tag.year; s.genre = value("genre", cGenre).toStdString(); s.r = rd->second; songs.push_back(s);
    }
    //one copy of each song: every copy after the first of its group goes
    std::vector<size_t> root(songs.size()); for (size_t i = 0; i < root.size(); ++i) root[i] = i;
    auto top = [&](size_t i) { while (root[i] != i) i = root[i]; return i; };
    for (auto& p : findCopies(info, true)) { const size_t a = top(p.first), b = top(p.second); if (a != b) root[std::max(a, b)] = std::min(a, b); }
    for (size_t i = 0; i < songs.size(); ++i) if (top(i) == i) out.songs.push_back(songs[i]);
    const auto genre = years.genre.toStdString();
    out.builtIn = (int)out.songs.size() < mdhit::kFewHits; out.target = out.builtIn ? mdhit::builtIn() : mdhit::fit(out.songs, years.from, years.to, genre);
    int n = 0, in = 0; for (auto& s : out.songs) if (mdhit::chosen(s, years.from, years.to, genre)) {++n; in += mdhit::grade(out.target, s.r).number <= (int)mdhit::kEdge;} out.inside = n > 0 ? (double)in/n : 0;
    for (auto& [id, r] : readings) { const auto g = mdhit::grade(out.target, r); if (g.number > 0) out.grades[id] = g; }
    return out;
}
bool saveHitGrades(const Library& lib, const HitResult& r)
{
    Table t; t.header = juce::StringArray{"id", "grade", "furthest"}; for (auto& [id, g] : r.grades) t.rows.push_back({id, juce::String(g.number), juce::String(g.word())});
    return t.save(lib.folder.getChildFile("hit-target.csv"));
}
juce::File meterHitFile() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("meterDARK").getChildFile("hit-target.csv"); }
bool sendHitsToMeter(const HitResult& r, const juce::File& to)
{
    if ((int)r.songs.size() < mdhit::kFewHits) return false; //its own target is the better one
    juce::String s = "meterDARK hit target 2\nyear,genre,foundation,punch,detail,swing,build,beat,top,blob,over_1,over_2,over_3,over_4,over_5,over_6,over_7,over_8\n"; //(still "2": what came after the blob is extra, and an older meterDARK leaves it alone)
    for (auto& x : r.songs) { s << x.year << "," << juce::String::fromUTF8(mdhit::genreGroup(x.genre).c_str()).removeCharacters(",\"\r\n"); for (double v : x.r.v) s << "," << juce::String(v, 6); for (double v : x.r.over) s << "," << (x.r.highs ? juce::String(v, 2) : juce::String()); s << "\n"; }
    to.getParentDirectory().createDirectory(); return to.existsAsFile() && to.loadFileAsString() == s ? true : to.replaceWithText(s);
}

int hitTargetTest()
{
    int bad = 0; auto check = [&](bool ok, const juce::String& what) { if (!ok) {++bad; std::cout << "FAIL: " << what << "\n";} };
    std::mt19937 rng(7); std::normal_distribution<double> nd(0, 1);
    { //the readings are the swing bars' own, with the factory settings
        const std::vector<std::string> names{"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT"}; double worst = 0;
        for (int song = 0; song < 12; ++song) {
            std::vector<float> v; const double lvl = 0.25 + 0.06*song; double deep = 200;
            for (int w = 0; w < 3000; ++w) { const bool part = (w/400) % 2; if (w % 9 == 0) deep = 20 + 700*std::fabs(nd(rng)); const double p = w % 501 < 12 ? 0.0 : std::min(1.2, std::fabs(lvl*(part ? 1.4 : 1.0)*(1 + 0.25*nd(rng))));
                const float a = (float)p, s = (float)(p*p*0.1*(1 + 0.3*std::fabs(nd(rng)))), z = (float)deep; v.insert(v.end(), {a, a*0.9f, s, s*0.8f, z, z*1.1f}); }
            const auto h = simulateHints(names, v, HintSettings()); mdhit::Live live; for (size_t w = 0; w < v.size(); w += 6) live.window(v[w], v[w+1], v[w+2], v[w+3], v[w+4], v[w+5]);
            live.scored(0.3, 0.4); live.scored(0.2, 0.4); const auto r = live.get(); for (int k = 0; k < 3; ++k) worst = std::max(worst, std::fabs(r.v[k] - h.reading[k])); worst = std::max(worst, std::fabs(r.seconds - h.audible*mdhit::kWindowSeconds));
        }
        check(worst < 1.0e-6, "the target reads foundation, punch and detail exactly as the swing bars do (difference " + juce::String(worst, 9) + ")");
    }
    std::vector<mdhit::Song> songs; auto song = [&](int year, const char* genre, double f, double p, double d) { mdhit::Song s; s.year = year; s.genre = genre; const double v[mdhit::kReadings] = {f, p, d, 0.13 + 0.5*f + 0.6*d + 0.05*nd(rng), 0.37 + 0.03*nd(rng), 0.31 + 0.09*nd(rng), std::min(-1.0, -1.6 + 0.8*nd(rng)), nd(rng)}; for (int k = 0; k < mdhit::kReadings; ++k) s.r.v[k] = v[k]; s.r.seconds = 200; s.r.ok = true; return s; };
    for (int i = 0; i < 400; ++i) songs.push_back(song(1960 + i % 60, "Rock", 0.24 + 0.03*nd(rng), 0.74 + 0.06*nd(rng), 0.5 + 0.08*nd(rng)));
    for (int i = 0; i < 60; ++i) songs.push_back(song(1990 + i % 30, i % 2 ? "Hip hop" : "Hip Hop, Pop", 0.42 + 0.05*nd(rng), 0.62 + 0.06*nd(rng), 0.5 + 0.08*nd(rng)));
    for (int i = 0; i < 9; ++i) songs.push_back(song(1990 + i, "Polka", 0.9, 0.1, 0.9));
    const auto t = mdhit::fit(songs); auto inside = [&](const char* g) { int in = 0, n = 0; for (auto& s : songs) if (mdhit::genreGroup(s.genre) == g) {++n; in += mdhit::grade(t, s.r).number <= (int)mdhit::kEdge;} return (double)in/n; };
    check(t.hits == 469 && inside("rock") > 0.5 && inside("hip hop") > 0.5, "both a big and a small genre fit the target (rock " + juce::String(100*inside("rock"), 0) + "%, hip hop " + juce::String(100*inside("hip hop"), 0) + "% inside)");
    const auto old = mdhit::fit(songs, 1961, 1974); check(old.hits > 80 && old.hits < 110 && old.zone[0].high < t.zone[0].high && mdhit::fit(songs, 1900, 1910).hits == 0, "a start and an end year");
    { const auto hip = mdhit::fit(songs, 0, 0, "hip hop"), late = mdhit::fit(songs, 1990, 2005, "hip hop"); const auto g = mdhit::genresOf(songs); auto in = [&](const mdhit::Target& x, const char* name) { int a = 0, n = 0; for (auto& s : songs) if (mdhit::genreGroup(s.genre) == name) {++n; a += mdhit::grade(x, s.r).number <= (int)mdhit::kEdge;} return (double)a/n; };
      check(hip.hits == 60 && late.hits > 20 && late.hits < 40 && hip.zone[0].low > 0.3 && in(hip, "hip hop") > 0.55 && in(hip, "rock") < in(hip, "hip hop") - 0.1, "a genre by itself (hip hop " + juce::String(100*in(hip, "hip hop"), 0) + "% inside, rock " + juce::String(100*in(hip, "rock"), 0) + "%)");
      check(g.size() == 2 && g[0].first == "rock" && g[1].second == 60 && mdhit::fit(songs, 0, 0, "polka").hits == 9 && mdhit::fit(songs, 0, 0, "none").hits == 0, "only genres with enough hits are offered"); }
    { mdhit::Reading r = songs[0].r; for (int k = 0; k < 3; ++k) r.v[k] = t.zone[k].middle; r.v[3] = t.swing0 + t.swingF*r.v[0] + t.swingD*r.v[2] + t.zone[3].middle; for (int k : {4, 5, 6, 7}) r.v[k] = t.zone[k].middle; const auto usual = mdhit::grade(t, r); check(usual.number > 1 && usual.number < 50 && usual.word() == "on target", "the middle of everything is on target, and closer than a typical hit (" + juce::String(usual.number) + ")"); r.v[3] += 0.1; r.v[5] = t.zone[5].high;
      check(mdhit::grade(t, r).number == 1 && mdhit::grade(t, r).word() == "on target", "balanced, and moving like the liveliest hits, is a 1");
      auto w = r; w.v[0] = t.zone[0].high + 1.5*(t.zone[0].high - t.zone[0].middle); w.v[3] += t.swingF*(w.v[0] - r.v[0]); check(mdhit::grade(t, w).word() == "wild" && mdhit::grade(t, w).number > 15, "too lively a low end reads wild"); w = r; w.v[2] = t.zone[2].low - 0.05; check(mdhit::grade(t, w).word() == "warm", "too little brightness reads warm");
      w = r; w.v[4] = t.zone[4].high; w.v[3] -= 0.2; w.v[5] = t.zone[5].low; const int late = mdhit::grade(t, w).number; w.seconds = 40; const auto early = mdhit::grade(t, w); check(late > 5 && early.number == 1 && !early.settled, "movement only counts once enough has played (1 -> " + juce::String(late) + ")");
      w = r; w.v[4] = 0; w.v[3] += 1; w.v[5] = 9; check(mdhit::grade(t, w).number == 1, "more movement than the hits costs nothing");
      w = r; w.v[5] = t.zone[5].low - 0.4; check(mdhit::grade(t, w).word() == "weak beat" && mdhit::grade(t, w).number > (int)mdhit::kEdge, "no beat reads weak beat"); w = r; w.v[6] = t.zone[6].low - 6; w.v[5] = t.zone[5].middle; check(mdhit::grade(t, w).word() == "spiky", "a few peaks that stick out read spiky");
      w = r; w.v[5] = t.zone[5].middle; auto limited = w; limited.v[6] = -1.0; w.v[6] = t.zone[6].middle; check(mdhit::grade(t, w).number == mdhit::grade(t, limited).number, "limiting harder than the hits earns nothing");
      w = r; w.v[mdhit::kBlob] = t.zone[mdhit::kBlob].low - 1; const auto far = mdhit::grade(t, w); w.v[mdhit::kBlob] = t.zone[mdhit::kBlob].high + 2; check(far.word() == "shape" && far.number > (int)mdhit::kEdge && mdhit::grade(t, w).number == 1, "dots that are not where the hits' are read shape (" + juce::String(far.number) + "), and more than the hits earns nothing"); }
    { //squashed means a flat line, and the highs past the line
      check(t.zone[1].high >= mdhit::kFlat - 1.0e-9, "squashed starts at a flat line (" + juce::String(t.zone[1].high, 3) + ")"); auto lit = songs; for (size_t i = 0; i < lit.size(); ++i) { auto& r = lit[i].r; r.highs = true; for (int k = 0; k < mdhit::kOverPoints; ++k) r.over[k] = -12.0 + 2.0*k + 1.5*std::sin((double)i); }
      const auto u = mdhit::fit(lit); check(u.overs && !t.overs && u.reach > -2 && u.reach < 2 && u.overHigh >= mdhit::kOverLeast && u.overHigh < 0.2, "the line is where the hits reach (" + juce::String(u.reach, 2) + " dB, " + juce::String(100*u.overHigh, 1) + "%)");
      mdhit::Reading r = lit[0].r; for (int k = 0; k < mdhit::kReadings; ++k) if (k != 3) r.v[k] = u.zone[k].middle; r.v[3] = u.swing0 + u.swingF*r.v[0] + u.swingD*r.v[2] + u.zone[3].middle + 0.1; r.v[5] = u.zone[5].high; auto at = [&](double up) { auto q = r; for (int k = 0; k < mdhit::kOverPoints; ++k) q.over[k] = u.reach - 6 + up + k; return mdhit::grade(u, q); };
      const auto under = at(-3), some = at(3.3), lots = at(7); check(under.number == 1 && under.over <= 0 && some.over > 0 && some.number < lots.number && lots.word() == "over" && lots.number > (int)mdhit::kEdge, "highs past the line cost more the more there are (" + juce::String(under.number) + ", " + juce::String(some.number) + ", " + juce::String(lots.number) + " " + lots.word() + ")");
      mdhit::Live live; for (int i = 0; i < 3000; ++i) { const float s = i % 10 == 0 ? 0.9f : 0.05f; live.window(0.9f, 0.8f, s, s*0.5f, 90, 90, 0.16f, 0.1f); } live.scored(0.3, 0.4); live.scored(0.2, 0.4); const auto q = live.get(); const double want = 20*std::log10(0.9*2.25) - 40*std::log10(std::sqrt(0.81/std::pow(10.0, -0.05)) + 1.025*0.4); /*(level-matched: the peaks come up to -1 dB)*/ check(q.highs && std::fabs(mdhit::overShare(q.over, want - 1.5) - 0.1) < 0.035 && std::fabs(q.over[7] - want) < 0.1, "a tenth of the moments reach " + juce::String(want, 1) + " dB, read as " + juce::String(q.over[7], 1)); }
    { const juce::TemporaryFile f(".csv"); HitResult h; h.songs = songs; check(sendHitsToMeter(h, f.getFile()), "the file for meterDARK is written"); juce::StringArray l; l.addLines(f.getFile().loadFileAsString()); std::vector<mdhit::Song> back;
      for (int i = 2; i < l.size(); ++i) { juce::StringArray c; c.addTokens(l[i], ",", ""); if (c.size() < 2 + mdhit::kReadings) continue; mdhit::Song s; s.year = c[0].getIntValue(); s.genre = c[1].toStdString(); for (int k = 0; k < mdhit::kReadings; ++k) s.r.v[k] = c[2 + k].getDoubleValue(); s.r.ok = true; s.r.seconds = 200; back.push_back(s); }
      const auto b = mdhit::fit(back); double worst = 0; for (int k = 0; k < mdhit::kSteps; ++k) worst = std::max({worst, std::fabs(b.start.at[k] - t.start.at[k])/50, std::fabs(b.full.at[k] - t.full.at[k])/50}); /*(the file is rounded, so two hits can swap places)*/ for (int k = 0; k < mdhit::kReadings; ++k) worst = std::max({worst, std::fabs(b.zone[k].low - t.zone[k].low), std::fabs(b.zone[k].high - t.zone[k].high)}); check(b.hits == t.hits && worst < 1.0e-3, "meterDARK gets the same target from it"); }
    return bad;
}

}} // namespace

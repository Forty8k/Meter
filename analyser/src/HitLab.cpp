#include "HitLab.h"
#include <array>
#include "SameSong.h"
#include "HitStore.h"
#include "DeepSearch.h"
#include "ShapeTest.h"
#include "RulesTest.h"
#include "LabScore.h"
#include "TagFill.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <thread>

namespace mdark { namespace hits {

//================================================================ names
static juce::String fold(const juce::String& in)
{
    //accented letters to plain ones
    static const juce::String from = juce::String::fromUTF8("\xc3\xa0\xc3\xa1\xc3\xa2\xc3\xa3\xc3\xa4\xc3\xa5\xc3\xa8\xc3\xa9\xc3\xaa\xc3\xab\xc3\xac\xc3\xad\xc3\xae\xc3\xaf\xc3\xb2\xc3\xb3\xc3\xb4\xc3\xb5\xc3\xb6\xc3\xb8\xc3\xb9\xc3\xba\xc3\xbb\xc3\xbc\xc3\xa7\xc3\xb1\xc3\xbd\xc3\xbf\xc5\xa1\xc5\xbe\xc4\x9f\xc4\xb1\xc5\x9f\xc5\x93\xc3\xa6\xe2\x80\x99\xe2\x80\x98\xe2\x80\x9c\xe2\x80\x9d\xe2\x80\x93\xe2\x80\x94\xe2\x80\x90"), to("aaaaaaeeeeiiiioooooouuuucnyyszgisoa''\"\"---");  //written as bytes, so every compiler reads them the same
    juce::String s = in.toLowerCase(), out; out.preallocateBytes(s.getNumBytesAsUTF8());
    for (auto p = s.getCharPointer(); !p.isEmpty();) { const auto c = p.getAndAdvance(); const int i = c < 128 ? -1 : from.indexOfChar(c); if (i >= 0) out << to.substring(i, i + 1); else out << juce::String::charToString(c); }
    return out;
}
static juce::StringArray words(const juce::String& s)
{
    juce::String t; for (auto p = s.getCharPointer(); !p.isEmpty();) { const auto c = p.getAndAdvance(); if (c == '\'' || c == '.') continue; t << (juce::CharacterFunctions::isLetterOrDigit(c) ? juce::String::charToString(c) : juce::String(" ")); }
    juce::StringArray w; w.addTokens(t, " ", ""); w.removeEmptyStrings(); return w;
}
static juce::String withoutBrackets(const juce::String& s)
{
    juce::String out; int depth = 0;
    for (auto p = s.getCharPointer(); !p.isEmpty();) { const auto c = p.getAndAdvance(); if (c == '(' || c == '[' || c == '{') ++depth; else if (c == ')' || c == ']' || c == '}') { if (depth > 0) --depth; } else if (depth == 0) out << juce::String::charToString(c); }
    return out;
}
static juce::String beforeFeat(juce::String s)
{
    for (const char* f : {" feat. ", " feat ", " ft. ", " ft ", " featuring "}) { const int i = s.indexOfIgnoreCase(f); if (i > 0) s = s.substring(0, i); }
    return s;
}
static juce::String titleKey(const juce::String& title)
{
    juce::String t = beforeFeat(fold(tagfill::cleanTitle(title)));
    const juce::String bare = withoutBrackets(t);
    if (words(bare).size() > 0) t = bare;
    auto w = words(t.replace("&", " and ").replace("in' ", "ing ") + " ");
    if (t.trimEnd().endsWith("in'") && w.size() > 0) w.set(w.size() - 1, w[w.size() - 1] + "g");
    for (int i = w.size(); --i >= 0;) if (w.size() > 1 && (w[i] == "the" || w[i] == "a" || w[i] == "an")) w.remove(i);
    return w.joinIntoString("");
}
//a song's title, its title with the brackets left in, and each side of a double A side
static juce::StringArray titleKeys(const juce::String& title)
{
    juce::StringArray k; k.add(titleKey(title));
    { auto w = words(fold(title).replace("&", " and ")); for (int i = w.size(); --i >= 0;) if (w.size() > 1 && (w[i] == "the" || w[i] == "a" || w[i] == "an")) w.remove(i); k.addIfNotAlreadyThere(w.joinIntoString("")); }
    if (title.containsChar('/')) { juce::StringArray parts; parts.addTokens(title, "/", ""); for (auto& p : parts) if (p.trim().length() > 2) k.addIfNotAlreadyThere(titleKey(p)); }
    k.removeEmptyStrings(); return k;
}
static juce::StringArray artistWords(const juce::String& artist)
{
    auto w = words(fold(artist));
    for (int i = w.size(); --i >= 0;) if (juce::StringArray{"the", "and", "with", "feat", "ft", "featuring", "his", "her", "orchestra", "of", "band", "vs", "x"}.contains(w[i])) w.remove(i);
    return w.size() > 0 ? w : words(fold(artist));
}
static juce::String leadArtist(const juce::String& artist)
{
    juce::String a = beforeFeat(artist);
    for (const char* sep : {" & ", " and ", " with ", " x ", " vs ", " vs. ", ", ", "/", ";", ": "}) { const int i = a.indexOfIgnoreCase(sep); if (i > 0) a = a.substring(0, i); }
    return a;
}
static double similar(const juce::String& a, const juce::String& b)   //1 = the same, 0 = nothing in common (edit distance)
{
    const int n = a.length(), m = b.length(); if (n == 0 || m == 0) return 0;
    std::vector<int> p((size_t)m + 1), c((size_t)m + 1); for (int j = 0; j <= m; ++j) p[(size_t)j] = j;
    for (int i = 1; i <= n; ++i) { c[0] = i; for (int j = 1; j <= m; ++j) c[(size_t)j] = std::min({p[(size_t)j] + 1, c[(size_t)j-1] + 1, p[(size_t)j-1] + (a[i-1] == b[j-1] ? 0 : 1)}); std::swap(p, c); }
    return 1.0 - (double)p[(size_t)m]/std::max(n, m);
}
static bool sameArtist(const juce::String& a, const juce::String& b)
{
    const auto wa = artistWords(a), wb = artistWords(b);
    const juce::String ja = wa.joinIntoString(""), jb = wb.joinIntoString("");
    if (ja.isEmpty() || jb.isEmpty()) return false;
    if (ja == jb || similar(ja, jb) >= 0.85) return true;
    //the lead artist of one is somewhere in the other ("Queen" / "Queen & David Bowie"): whole words only
    auto inside = [](const juce::StringArray& lead, const juce::StringArray& all) { if (lead.isEmpty()) return false; for (auto& w : lead) if (!all.contains(w)) return false; return true; };
    return inside(artistWords(leadArtist(a)), wb) || inside(artistWords(leadArtist(b)), wa);
}
//a word that says this file is not the record that charted (unless the charted title has it too)
static juce::String otherVersion(const juce::String& trackText, const juce::String& chartTitle)
{
    const auto w = words(fold(trackText)), c = words(fold(chartTitle));
    for (const char* v : {"live", "remix", "rmx", "mashup", "instrumental", "acoustic", "karaoke", "cover", "tribute", "demo", "stem", "stems", "vocal", "vocals", "acapella", "acappella", "drums", "bassline", "extended", "rerecorded", "bootleg", "edit", "dub"})
        if (w.contains(v) && !c.contains(v)) {
            if (juce::String(v) == "edit" && (fold(trackText).contains("radio edit") || fold(trackText).contains("single edit"))) continue;
            return v;
        }
    return {};
}

//================================================================ the chart list
juce::String loadCharts(const juce::File& csv, std::vector<ChartRow>& rows)
{
    rows.clear();
    juce::String text = csv.loadFileAsString();
    if (text.startsWithChar((juce::juce_wchar)0xfeff)) text = text.substring(1);
    const auto all = Table::parse(text);
    if (all.size() < 2) return "That file has no rows.";
    juce::StringArray h = all[0]; h.trim();
    auto col = [&](const char* n) { return h.indexOf(n, true); };
    const int cy = col("chart_year"), ca = col("artist"), ct = col("title"), cb = col("best_rank"), cw = col("world_rank"), cu = col("us_rank"), ck = col("uk_rank"), cn = col("near_miss_peak"), cba = col("batch");
    if (cy < 0 || ca < 0 || ct < 0 || cb < 0) return "This is not the chart list: it needs the columns chart_year, artist, title and best_rank (analyser_tracks.csv has them).";
    auto num = [](const juce::StringArray& r, int c) { return c >= 0 && c < r.size() ? r[c].trim().getIntValue() : 0; };
    for (size_t i = 1; i < all.size(); ++i) {
        const auto& r = all[i]; if (r.size() <= std::max({cy, ca, ct, cb})) continue;
        ChartRow c; c.year = num(r, cy); c.artist = r[ca].trim(); c.title = r[ct].trim(); c.batch = num(r, cba);
        c.best = num(r, cb); c.world = num(r, cw); c.us = num(r, cu); c.uk = num(r, ck);
        if (c.best <= 0) { c.nearMiss = true; c.best = num(r, cn); }
        if (c.year < 1900 || c.title.isEmpty() || c.best <= 0) continue;
        rows.push_back(c);
    }
    return rows.empty() ? juce::String("No usable rows in that file.") : juce::String();
}

static const char* const kTagColumns[6] = {"Chart year", "Chart best", "Chart world", "Chart US", "Chart UK", "Chart group"};
TagKeys tagKeys(const std::vector<CustomColumn>& cols)
{
    TagKeys k; for (auto& c : cols) { if (c.name == kTagColumns[0]) k.year = c.key; if (c.name == kTagColumns[1]) k.best = c.key; if (c.name == kTagColumns[5]) k.group = c.key;
                        if (c.name == "US weeks") k.usWeeks = c.key; if (c.name == "UK weeks") k.ukWeeks = c.key; if (c.name == "Chart score") k.score = c.key; }
    return k;
}
Tag readTag(const TagKeys& k, const std::map<juce::String, juce::String>& v)
{
    Tag t; auto get = [&](const juce::String& key) { auto it = v.find(key); return key.isEmpty() || it == v.end() ? juce::String() : it->second.trim(); };
    t.year = get(k.year).getIntValue(); t.best = get(k.best).getIntValue(); t.nearMiss = get(k.group).equalsIgnoreCase("near miss");
    if (t.year < 1900 || t.best <= 0) return {};
    t.weeks = std::max(get(k.usWeeks).getIntValue(), get(k.ukWeeks).getIntValue());
    const auto p = get(k.score); t.score = p.isNotEmpty() && p.containsOnly("0123456789.") ? p.getDoubleValue() : -1;
    return t;
}

Matches matchCharts(Library& lib, const std::vector<ChartRow>& rows)
{
    Matches out;
    std::multimap<juce::String, int> byTitle; std::multimap<juce::String, int> byLead;
    for (int i = 0; i < (int)rows.size(); ++i) {
        for (auto& k : titleKeys(rows[(size_t)i].title)) byTitle.insert({k, i});
        for (auto& w : artistWords(leadArtist(rows[(size_t)i].artist))) byLead.insert({w, i});
    }
    const Table idx = lib.index(); auto users = lib.userValues(); const TagKeys tk = tagKeys(lib.customColumns());
    std::vector<char> found(rows.size(), 0);
    for (size_t r = 0; r < idx.rows.size(); ++r) {
        const juce::String id = idx.get(r, "id"), file = idx.get(r, "file"); auto& u = users[id];
        auto pick = [&](const char* k) { const juce::String m = u[k].trim(); return m.isNotEmpty() ? m : idx.get(r, k).trim(); };
        juce::String artist = pick("artist"), title = pick("title");
        const auto g = tagfill::fromFileName(file);
        if (title.isEmpty()) title = g.title;
        if (artist.isEmpty() || artist.equalsIgnoreCase("various artists") || artist.equalsIgnoreCase("various") || artist.equalsIgnoreCase("unknown artist")) artist = g.artist;
        if (artist.isEmpty()) artist = tagfill::fromPath(idx.get(r, "source_path")).artist;
        if (title.isEmpty()) continue;

        int best = -1; bool sure = false; juce::String why; double bestScore = -1;
        auto consider = [&](int i, double titleLike, const juce::String& a) {
            const auto& c = rows[(size_t)i]; const bool same = a.isNotEmpty() && sameArtist(a, c.artist);
            if (a.isNotEmpty() && !same) return;                              //another artist's song of the same name, or a cover
            const double s = titleLike + (same ? 1.0 : 0.0) - 0.001*std::min(100, c.best);
            if (s <= bestScore) return;
            bestScore = s; best = i; sure = same && titleLike >= 1.0;
            why = !same ? "no artist name to check against" : titleLike < 1.0 ? "the title is spelled differently" : juce::String();
        };
        for (auto& k : titleKeys(title)) { auto e = byTitle.equal_range(k); for (auto it = e.first; it != e.second; ++it) consider(it->second, 1.0, artist); }
        if (best < 0 && artist.isNotEmpty()) for (auto& k : titleKeys(artist)) { //"Title - Artist"
            auto e = byTitle.equal_range(k); for (auto it = e.first; it != e.second; ++it) consider(it->second, 1.0, title); }
        if (best < 0 && artist.isNotEmpty()) {
            const juce::String mine = titleKey(title); std::set<int> seen;
            if (mine.length() >= 5) for (auto& w : artistWords(leadArtist(artist))) { auto e = byLead.equal_range(w); for (auto it = e.first; it != e.second; ++it) if (seen.insert(it->second).second) {
                const juce::String theirs = titleKey(rows[(size_t)it->second].title); double s = similar(mine, theirs);
                if (theirs.length() >= 5 && (mine.startsWith(theirs) || theirs.startsWith(mine))) s = std::max(s, 0.9);
                if (s >= 0.82) consider(it->second, std::min(s, 0.99), artist); } }
        }
        if (best < 0) continue;
        const juce::String other = otherVersion(file + " " + title, rows[(size_t)best].title);
        if (other.isNotEmpty()) { sure = false; why = "it may be another version (\"" + other + "\")"; }
        Match m{id, artist.isNotEmpty() ? artist + " - " + title : title, best, sure ? juce::String() : why, idx.get(r, "source_path").replaceCharacter('\\', '/').upToLastOccurrenceOf("/", false, false).fromLastOccurrenceOf("/", false, false)};
        if (sure) { found[(size_t)best] = 1; out.sure.push_back(m); }
        else if (readTag(tk, u).year == rows[(size_t)best].year) { found[(size_t)best] = 1; ++out.alreadyTagged; } //you said yes to this one before
        else out.unsure.push_back(m);
    }
    for (int i = 0; i < (int)rows.size(); ++i) if (!found[(size_t)i]) out.missing.push_back(i);
    return out;
}

int applyCharts(Library& lib, const std::vector<ChartRow>& rows, const std::vector<Match>& matches)
{
    if (matches.empty()) return 0;
    juce::String key[6];
    { const auto cols = lib.customColumns(); for (int k = 0; k < 6; ++k) for (auto& c : cols) if (c.name == kTagColumns[k]) key[k] = c.key; }
    for (int k = 0; k < 6; ++k) if (key[k].isEmpty()) key[k] = lib.addCustomColumn(kTagColumns[k], k < 5);
    std::vector<Library::UserEdit> edits;
    auto n = [](int v) { return v > 0 ? juce::String(v) : juce::String(); };
    const auto mine = lib.userValues(); TagKeys tk; tk.year = key[0]; tk.best = key[1]; tk.group = key[5];
    int tagged = 0;
    for (auto& m : matches) {
        if (m.row < 0 || m.row >= (int)rows.size()) continue;
        const auto& c = rows[(size_t)m.row];
        const juce::String v[6] = {n(c.year), n(c.best), n(c.world), n(c.us), n(c.uk), c.nearMiss ? "near miss" : c.best <= 10 ? "top 10" : c.best <= 20 ? "11-20" : c.best <= 30 ? "21-30" : "31-40"};
        //a higher position you already have for the same song and year stays (an imported list can know a better week than this one)
        ++tagged; const auto u = mine.find(m.id); const Tag had = u == mine.end() ? Tag() : readTag(tk, u->second); const bool keep = had.year == c.year && had.best > 0 && had.best < c.best;
        for (int k = 0; k < 6; ++k) if (!(keep && (k == 1 || k == 5)) && !(had.year == c.year && v[k].isEmpty() && k >= 2 && k <= 4)) edits.push_back({m.id, key[k], v[k]});
    }
    lib.setUserValues(edits);
    return tagged;
}

//================================================================ the comparison
static int sideOf(const Tag& t, Versus v)
{
    if (t.year <= 0) return -1;
    if (v == Versus::AllNearMiss) return t.nearMiss ? 0 : 1;
    if (!t.nearMiss && t.best <= 10) return 1;
    if (v == Versus::Top10NearMiss) return t.nearMiss ? 0 : -1;
    return !t.nearMiss && t.best > 20 ? 0 : -1;
}

std::vector<int> sidesOf(const std::vector<Tag>& tags, Versus v)
{
    std::vector<int> out(tags.size(), -1);
    if (v == Versus::Charted) { for (size_t i = 0; i < tags.size(); ++i) out[i] = tags[i].year > 0 ? 1 : tags[i].otherYear > 1900 ? 0 : -1; return out; } //never charted: only where the year is known, because only songs of the same years are compared
    if (v != Versus::LongRun && v != Versus::ChartScore) { for (size_t i = 0; i < tags.size(); ++i) out[i] = sideOf(tags[i], v); return out; }
    auto value = [v](const Tag& t) { return t.year <= 0 ? -1.0 : v == Versus::LongRun ? (t.weeks > 0 ? (double)t.weeks : -1.0) : t.score; };
    std::map<int, std::vector<double>> blocks; for (auto& t : tags) if (value(t) >= 0) blocks[blockOf(t.year)].push_back(value(t));
    for (auto& b : blocks) std::sort(b.second.begin(), b.second.end());
    for (size_t i = 0; i < tags.size(); ++i) {
        const double x = value(tags[i]); if (x < 0) continue;
        const auto& b = blocks[blockOf(tags[i].year)]; if (b.size() < 9) continue;
        const double low = b[(b.size() - 1)/3], high = b[b.size() - 1 - (b.size() - 1)/3]; if (low >= high) continue; //all much the same: nothing to tell apart
        out[i] = x <= low ? 0 : x >= high ? 1 : -1;
    }
    return out;
}
Words wordsFor(Versus v)
{
    if (v == Versus::LongRun) return {"long runner", "long runners", "short runner"};
    if (v == Versus::ChartScore) return {"high scorer", "high scorers", "low scorer"};
    if (v == Versus::Charted) return {"charted song", "charted songs", "uncharted song"};
    return {"bigger hit", "bigger hits", "other song"};
}

Split compare(const std::vector<Sample>& samples)
{
    std::map<int, std::vector<std::pair<double, int>>> blocks;
    for (auto& s : samples) if (s.side >= 0 && std::isfinite(s.value)) blocks[s.block].push_back({s.value, s.side});
    Split r; double won = 0, var = 0;
    for (auto& [b, v] : blocks) {
        juce::ignoreUnused(b);
        double n1 = 0, n0 = 0; for (auto& p : v) (p.second ? n1 : n0) += 1;
        if (n1 == 0 || n0 == 0) continue;                       //nothing to compare with in these years
        std::sort(v.begin(), v.end());
        double below = 0;
        for (size_t i = 0; i < v.size();) { size_t j = i; double t1 = 0, t0 = 0; while (j < v.size() && v[j].first == v[i].first) {(v[j].second ? t1 : t0) += 1; ++j;} won += t1*(below + 0.5*t0); below += t0; i = j; }
        r.bigger += (int)n1; r.others += (int)n0; r.pairs += (long)(n1*n0); var += n1*n0*(n1 + n0 + 1)/12.0;
    }
    if (r.pairs > 0) { r.share = won/(double)r.pairs; r.error = std::sqrt(var)/(double)r.pairs; }
    return r;
}

//================================================================ fast scoring
bool fastScoreKnows(const std::string& versionId) { return versionId.rfind("0.6.8-", 0) == 0; }

Trace traceOf(const std::string& versionId, double sr, const std::vector<std::string>& names, const std::vector<float>& values, const ScoreParams& settings)
{
    Trace t; if (names.empty()) return t;
    ScoreParams& p = scoreParams(); const ScoreParams keep = p;
    p = settings; p.trace = &t.v; t.v.reserve(values.size()/names.size()*5);
    auto run = createTunableRun(versionId, sr, 1);
    for (size_t w = 0; w + names.size() <= values.size(); w += names.size()) run->feedWindow(names, &values[w]);
    p = keep;
    return t;
}

//Chris's paint() goes over every column on the screen at each redraw and adds each one's dot to the bar again, and the number is worked out at the moment it
//reaches the newest column. `left` holds the dots of the columns before the newest one, `all` those of the whole screen, so one redraw costs 20 additions.
Parts fastScore(const Trace& t, const ScoreParams& s, double traceBlackLine)
{
    constexpr double phi = 1.618033988749894; constexpr int bar = 20;
    const size_t width = (size_t)std::max(2.0, std::min(s.width, 5150.0)), n = t.windows();
    std::vector<float> K(width, 0.0f); std::vector<unsigned char> B(width, 0);
    double bins[bar + 2], left[bar + 2] = {}, all[bar + 2] = {}; for (auto& b : bins) b = 0.0; for (int i = 0; i < bar; ++i) bins[i] = 1.0;
    double plus = 0, duration = 32, up = 0, durationUp = 32, nub = 0, previous = 0, divisor = 1, number = 101; Parts out; double weight = 0;
    const float gp = (float)s.gainPeak, gb = (float)s.gainBass, ge = (float)s.gradeExp; const double lineScale = s.blackLine/traceBlackLine;
    size_t at = 0, taken = 0;
    for (size_t w = 0; w < n + n/(width - 1) + 1; ++w) { //every window moves the position on; the redraw at position 0 works nothing out, so it left nothing in the trace
        if (++at >= width) at = 0;
        if (at == 0) { for (int i = 0; i <= bar; ++i) {bins[i] += all[i]; left[i] = 0;} continue; }
        if (taken >= n) break;
        const float* v = &t.v[5*taken++]; const size_t c = at - 1;
        if (c > 0) left[B[c-1]] += K[c-1];
        const double vol = v[3], line = v[4]*lineScale;
        const float P = std::pow(v[0], ge)*gp, S = std::pow(v[1], ge)*(float)(s.gainSlew - vol), Z = std::pow(v[2], ge)*gb;
        const double a = (std::fabs(P - S) + 1.0)*(std::fabs(Z - S) + 1.0)*(std::fabs(P - Z) + 1.0), amount = std::pow(std::sqrt(a), s.matchPower);
        for (int i = 0; i <= bar; ++i) bins[i] += left[i];
        bins[B[c]] += K[c]; all[B[c]] -= K[c];
        const float k = (float)std::pow(line*0.618033988749894/amount, phi), pos = 19.0f - (P + S + Z)*0.3333f;
        K[c] = std::isfinite(k) ? k : 0.0f; B[c] = (unsigned char)std::max(std::min((double)pos, 20.0), 0.0);
        all[B[c]] += K[c]; bins[B[c]] += K[c];
        const double d = vol*0.5 + 0.5; duration += d; plus += line/amount;
        double total = 0, highest = 1.0; for (int i = 1; i < bar; ++i) {total += bins[i]; highest = std::max(highest, bins[i]);}
        divisor = total/highest;
        const double now = plus/duration;
        if (now < nub) nub = now; else nub += std::min(now - nub, vol*vol*0.00618033988749894);
        durationUp += d; if (nub >= previous) up += 1.0; previous = nub;
        const double rise = s.buildPower < 0.0 ? std::max(up/durationUp, 0.05) : up/durationUp;
        number = (6.18033988749894/std::pow(std::pow(now, phi)*std::pow(rise, s.buildPower), phi))/std::pow(divisor, s.spreadPower);
        for (int i = 0; i <= bar; ++i) bins[i] += std::max(0.0, all[i] - left[i] - (i == B[c] ? K[c] : 0.0));
        out.energy += line*d; out.match += d/std::sqrt(a); weight += d;
    }
    if (weight > 0) {out.energy /= weight; out.match /= weight;}
    out.number = std::isfinite(number) ? std::pow(10.0, s.numSize)*std::pow(100.0, 1.0 - s.numPower)*std::pow(number, s.numPower) : 1.0e12; //(range works around the number 100)
    out.build = up/durationUp; out.spread = divisor;
    return out;
}

std::vector<float> balanceLine(const Trace& t, double traceBlackLine)
{
    const ScoreParams s; std::vector<float> out(t.windows(), std::nanf("")); double now = -1; const size_t from = (size_t)(6.0/(4096.0/96000.0));
    const float gp = (float)s.gainPeak, gb = (float)s.gainBass, ge = (float)s.gradeExp; const double scale = s.blackLine/traceBlackLine;
    for (size_t w = from; w < t.windows(); ++w) {
        const float* v = &t.v[5*w]; const float P = std::pow(v[0], ge)*gp, S = std::pow(v[1], ge)*(float)(s.gainSlew - v[3]), Z = std::pow(v[2], ge)*gb;
        const double x = v[4]*scale*0.618033988749894/std::sqrt((std::fabs(P - S) + 1.0)*(std::fabs(Z - S) + 1.0)*(std::fabs(P - Z) + 1.0));
        if (x > 0 && std::isfinite(x)) now = now < 0 ? x : now + (x - now)*0.02; //(as the plugin draws it: silence leaves it where it was)
        if (now >= 0) out[w] = (float)now;
    }
    return out;
}
Movement movementOf(const std::vector<float>& line)
{
    Movement m; double n = 0, sum = 0, sq = 0; for (float x : line) if (std::isfinite(x)) {n += 1; sum += x; sq += (double)x*x;} if (n < 700 || sum <= 0) return m; //(half a minute)
    const double mean = sum/n; m.range = std::sqrt(std::max(0.0, sq/n - mean*mean))/mean;
    const double perSecond = 96000.0/4096.0; const size_t step = (size_t)(4*perSecond); double moved = 0, last = -1, steps = 0;
    for (size_t i = 0; i < line.size(); i += step) if (std::isfinite(line[i])) { if (last >= 0) {moved += std::fabs(line[i] - last); steps += 1;} last = line[i]; }
    m.travel = steps > 0 ? moved/mean/(steps*(double)step/perSecond/60.0) : 0; m.ok = steps > 0; return m;
}
juce::String packLine(const std::vector<float>& line)
{
    std::vector<unsigned char> b;
    for (size_t i = 0; i < line.size(); i += 12) { double s = 0; int n = 0; for (size_t k = i; k < std::min(line.size(), i + 12); ++k) if (std::isfinite(line[k])) {s += line[k]; ++n;} const int q = n == 0 ? 65535 : (int)std::min(65534.0, std::max(0.0, s/n*20000.0 + 0.5)); b.push_back((unsigned char)(q & 255)); b.push_back((unsigned char)(q >> 8)); }
    return packSketch(b);
}

//================================================================ the search
namespace {
struct Knob { double ScoreParams::* m; double lo, hi; };
const std::vector<Knob>& knobs()
{
    static const std::vector<Knob> k = [] { std::vector<Knob> v; for (auto& p : scoreParamInfo()) if (p.level == 0) v.push_back({p.member, p.lo, p.hi}); return v; }();
    return k;
}
template <class F> void inParallel(size_t n, F f)
{
    const size_t cores = std::min<size_t>(n, (size_t)std::max(1, (int)std::thread::hardware_concurrency() - 1));
    std::atomic<size_t> next{0}; std::vector<std::thread> th;
    auto work = [&] { for (size_t i; (i = next++) < n;) f(i); };
    for (size_t c = 1; c < cores; ++c) th.emplace_back(work);
    work(); for (auto& t : th) t.join();
}
}

const SketchColumn* sketchColumns()
{
    static const SketchColumn c[kSketchColumns] = { //foundation = the height of the zero cross dots, as the plugin draws them (0-199, higher = deeper); the rest in dB
        {"foundation_mean", -20, 199}, {"foundation_min", -20, 199}, {"foundation_max", -20, 199}, {"foundation_sd", 0, 100}, {"peak_mean", -72, 0}, {"peak_max", -72, 0}, {"peak_sd", 0, 24},
        {"detail_mean", -40, 40}, {"detail_sd", 0, 24}, {"slew_max", -72, 24}, {"loudness_mean", -84, 0}, {"loudness_sd", 0, 24}};
    return c;
}

std::vector<unsigned char> sketchOf(const std::vector<std::string>& names, const std::vector<float>& values)
{
    static const char* const need[] = {"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT"}; int at[6];
    auto find = [&](const char* n) { const auto f = std::find(names.begin(), names.end(), n); return f == names.end() ? -1 : (int)(f - names.begin()); };
    for (int i = 0; i < 6; ++i) if ((at[i] = find(need[i])) < 0) return {};
    const int rl = find("BRMS_LEFT"), rr = find("BRMS_RIGHT"); const size_t k = names.size(), windows = values.size()/k, blocks = windows/(size_t)kSketchWindows; if (blocks == 0) return {};
    std::vector<unsigned char> out(blocks*(size_t)kSketchColumns);
    auto db = [](double x, double times) { return times*std::log10(std::max(x, 1.0e-9)); };
    auto dot = [](float zero) { const float m = std::min(std::max(std::sqrt(std::max(zero, 0.0f))*6.0f - 6.0f, 0.0f), 192.0f); return std::min(std::sqrt(m)*16.2f - 20.0f, 199.0f); }; //as simulateHints and the plugin
    for (size_t b = 0; b < blocks; ++b) {
        double sum[5] = {}, sq[5] = {}, lo = 1e9, hi = -1e9, peakMax = -1e9, slewMax = -1e9;
        for (size_t w = b*(size_t)kSketchWindows; w < (b + 1)*(size_t)kSketchWindows; ++w) {
            const float* v = &values[w*k]; const double peak = std::max(v[at[0]], v[at[1]]), slew = std::max(v[at[2]], v[at[3]]), f = 0.5*(dot(v[at[4]]) + dot(v[at[5]]));
            const double p = db(peak, 40), s = db(slew, 20), rms = rl >= 0 && rr >= 0 ? 0.5*(std::fabs(v[rl]) + std::fabs(v[rr])) : 0.0;
            //detail as the swing bar reads it: 40 log (slew dot height / its blue-dot peak)
            const double d = std::min(std::max(40.0*std::log10(std::max(std::sqrt(slew)*300.0, 0.01)/std::max(peak*200.0*0.945433426957143, 0.01)), -40.0), 40.0);
            const double x[5] = {f, p, d, db(rms, 20), 0}; for (int q = 0; q < 4; ++q) {sum[q] += x[q]; sq[q] += x[q]*x[q];}
            lo = std::min(lo, f); hi = std::max(hi, f); peakMax = std::max(peakMax, p); slewMax = std::max(slewMax, s);
        }
        const double n = kSketchWindows; auto mean = [&](int q) { return sum[q]/n; }; auto sd = [&](int q) { return std::sqrt(std::max(0.0, sq[q]/n - mean(q)*mean(q))); };
        const double y[kSketchColumns] = {mean(0), lo, hi, sd(0), mean(1), peakMax, sd(1), mean(2), sd(2), slewMax, mean(3), sd(3)};
        for (int c = 0; c < kSketchColumns; ++c) { const auto& r = sketchColumns()[c]; const double u = (y[c] - r.lo)/(r.hi - r.lo)*255.0; out[(size_t)c*blocks + b] = (unsigned char)(std::isfinite(u) ? juce::jlimit(0, 255, juce::roundToInt(u)) : 0); }
    }
    return out;
}

juce::String packSketch(const std::vector<unsigned char>& sketch)
{
    juce::MemoryOutputStream mem; { juce::GZIPCompressorOutputStream z(mem, 9); z.write(sketch.data(), sketch.size()); }
    return juce::Base64::toBase64(mem.getData(), mem.getDataSize());
}

std::vector<unsigned char> unpackSketch(const juce::String& text)
{
    juce::MemoryOutputStream mem; if (!juce::Base64::convertFromBase64(mem, text)) return {};
    juce::MemoryInputStream in(mem.getData(), mem.getDataSize(), false); juce::GZIPDecompressorInputStream z(in); juce::MemoryBlock all; z.readIntoMemoryBlock(all);
    const auto* p = static_cast<const unsigned char*>(all.getData()); return {p, p + all.getSize()};
}

TuneResult tune(const std::vector<TuneTrack>& tracks, const ScoreParams& now, double traceBlackLine, int tries, std::function<void(double)> progress, std::function<bool()> shouldStop)
{
    //always from Chris's settings, never from the sliders: a search that starts where the last one ended drifts further every time, and flatters itself on songs it already knows
    ScoreParams chris = now; const ScoreParams original; chris.trace = nullptr; chris.blackLine = original.blackLine; chris.numSize = 0.0; chris.numPower = 1.0; for (auto& k : knobs()) chris.*(k.m) = original.*(k.m);
    TuneResult r; r.best = chris;
    std::map<int, std::pair<int, int>> have; //block -> how many of each side
    for (auto& t : tracks) if (t.side >= 0 && t.trace) (t.side ? have[blockOf(t.year)].first : have[blockOf(t.year)].second)++;
    std::vector<int> blocks; int big = 0, other = 0; for (auto& [b, c] : have) if (c.first && c.second) {blocks.push_back(b); big += c.first; other += c.second;}
    if (big < 20 || other < 20) {r.problem = "It needs at least 20 songs on each side from the same years (now " + juce::String(big) + " and " + juce::String(other) + ")."; return r;}
    if (blocks.size() < 3) {r.problem = "The songs come from too few different years to test the result on years it has not seen."; return r;}
    std::map<int, int> foldOf; const int folds = (int)std::min<size_t>(4, blocks.size()); for (size_t i = 0; i < blocks.size(); ++i) foldOf[blocks[i]] = (int)i % folds;
    std::vector<const TuneTrack*> use; for (auto& t : tracks) if (t.side >= 0 && t.trace && foldOf.count(blockOf(t.year))) use.push_back(&t);

    using Values = std::vector<double>; //one per track, higher = better grade
    auto score = [&](const ScoreParams& s) { Values v(use.size()); inParallel(use.size(), [&](size_t i) { v[i] = -fastScore(*use[i]->trace, s, traceBlackLine).number; }); return v; };
    auto pick = [&](const Values& v, int fold, bool held) { std::vector<Sample> o; for (size_t i = 0; i < use.size(); ++i) { const int b = blockOf(use[i]->year); if (fold == folds || (held ? foldOf[b] == fold : foldOf[b] != fold)) o.push_back({b, use[i]->side, v[i]}); } return o; };
    auto on = [&](const Values& v, int fold) { return compare(pick(v, fold, false)); }; //on the years this fold may see (fold = `folds`: all)
    auto distance = [&](const ScoreParams& s) { double d = 0; for (auto& k : knobs()) {const double c = chris.*(k.m), u = (s.*(k.m) - c)/std::max(k.hi - c, c - k.lo); d += u*u;} return d; };

    //Each fold has its own search and only ever learns from the years it may see: a step taken from one fold's best is offered to that fold alone, or the years held
    //back would leak in through the others. Only the blind guesses of the first third are shared. fold = `folds` sees every year.
    struct Tried { ScoreParams s; Values v; double share, far; }; struct Best { ScoreParams s; double value = -1, top = 0, error = 0; std::vector<Tried> tried; };
    std::vector<Best> best((size_t)folds + 1);
    auto offer = [&](const ScoreParams& s, const Values& v, int only = -1) {
        const double far = distance(s);
        for (int f = 0; f <= folds; ++f) {
            if (only >= 0 && f != only) continue;
            Best& b = best[(size_t)f]; const auto got = on(v, f);
            if (got.share > b.top) {b.top = got.share; b.error = got.error;}
            if (got.share - 0.01*far > b.value) {b.value = got.share - 0.01*far; b.s = s;}
            b.tried.push_back({s, v, got.share, far});
        }
    };
    const Values first = score(chris); offer(chris, first); r.before = compare(pick(first, folds, false));
    { ScoreParams mine = now; mine.trace = nullptr; bool same = std::fabs(mine.blackLine - chris.blackLine) < 1.0e-9; for (auto& k : knobs()) same = same && std::fabs(mine.*(k.m) - chris.*(k.m)) < 1.0e-9; r.hasNow = !same; r.now = same ? r.before : compare(pick(score(mine), folds, false)); }
    std::mt19937 rng(12345); std::normal_distribution<double> bell(0, 1); std::uniform_real_distribution<double> flat(0, 1);
    for (int i = 0; i < tries; ++i) {
        if (shouldStop && shouldStop()) {r.problem = "Stopped."; return r;}
        //a third at random over the whole range, then ever smaller steps around each fold's own best in turn
        const bool wide = i < tries/3; const double step = 0.22*std::pow(0.12, (double)std::max(0, i - tries/3)/std::max(1, tries - tries/3));
        ScoreParams s = wide ? chris : best[(size_t)(i % (folds + 1))].s;
        for (auto& k : knobs()) if (wide || flat(rng) < 0.5) s.*(k.m) = juce::jlimit(k.lo, k.hi, wide ? k.lo + (k.hi - k.lo)*flat(rng) : s.*(k.m) + bell(rng)*step*(k.hi - k.lo));
        offer(s, score(s), wide ? -1 : i % (folds + 1));
        if (progress) progress(0.85*(i + 1)/(double)tries);
    }
    //Hundreds of settings do about as well as the very best one, which is only the luckiest. Of all that come within 1.5 errors of it, take the one NEAREST TO CHRIS, then put every
    //setting back to his that can go back without falling out of that margin: what is left is what matters. Judged on the years each fold may see.
    std::vector<Sample> held;
    for (int f = 0; f <= folds; ++f) {
        Best& b = best[(size_t)f]; const double enough = b.top - 1.5*b.error; const Tried* near = nullptr;
        for (auto& t : b.tried) if (t.share >= enough && (near == nullptr || t.far < near->far)) near = &t;
        ScoreParams s = near->s; Values v = near->v;
        for (bool more = true; more;) {
            if (shouldStop && shouldStop()) {r.problem = "Stopped."; return r;}
            more = false; double top = 0; ScoreParams bs; Values bv;
            for (auto& k : knobs()) if (std::fabs(s.*(k.m) - chris.*(k.m)) > 1.0e-9) { ScoreParams t = s; t.*(k.m) = chris.*(k.m); Values tv = score(t); const double got = on(tv, f).share; if (got >= enough && got > top) {top = got; bs = t; bv = std::move(tv); more = true;} }
            if (more) {s = bs; v = std::move(bv);}
        }
        if (f < folds) { const auto h = pick(v, f, true); held.insert(held.end(), h.begin(), h.end()); } else {r.best = s; r.seenAfter = on(v, folds).share;}
        b.tried.clear(); if (progress) progress(0.85 + 0.15*(f + 1)/(double)(folds + 1));
    }
    r.after = compare(held);
    for (auto& k : knobs()) if (std::fabs(r.best.*(k.m) - chris.*(k.m)) > 1.0e-9) { ScoreParams t = r.best; t.*(k.m) = chris.*(k.m); r.why.push_back({k.m, r.seenAfter - on(score(t), folds).share}); }
    std::sort(r.why.begin(), r.why.end(), [](const auto& a, const auto& b) {return a.second > b.second;});
    //Settings that sort the songs well can still push every number to 1 or off the scale. The size and range of the finished number are set so that the middle half of these songs
    //gets the numbers it gets from Chris; that changes nothing about their order.
    auto quarters = [](const Values& v) { std::vector<double> n; for (double x : v) n.push_back(std::log(juce::jlimit(1.0e-9, 1.0e12, -x))); std::sort(n.begin(), n.end()); auto at = [&](double p) {return n[(size_t)(p*(double)(n.size() - 1))];}; return std::array<double, 3>{at(0.25), at(0.5), at(0.75)}; };
    const auto want = quarters(first), got = quarters(score(r.best)); const double wide = got[2] - got[0];
    r.best.numPower = wide > 1.0e-6 ? juce::jlimit(0.05, 5.0, (want[2] - want[0])/wide) : 1.0; r.best.numSize = juce::jlimit(-6.0, 6.0, (want[1] - r.best.numPower*got[1])/std::log(10.0) - 2.0*(1.0 - r.best.numPower));
    return r;
}

//================================================================ checks (--hit-test)
int selfTest()
{
    int bad = 0; auto check = [&](bool ok, const juce::String& what) { if (!ok) {++bad; std::cout << "FAIL: " << what << "\n";} };
    //1. matching, on a made-up library
    const juce::File dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("mdark-hit-test", ""); dir.createDirectory();
    {
        const juce::File list = dir.getChildFile("list.csv");
        list.replaceWithText(juce::String::fromUTF8("\xef\xbb\xbfid,batch,chart_year,artist,title,best_rank,world_rank,us_rank,uk_rank,near_miss_peak\n"
            "1985-1,1,1985,a-ha,Take on Me,2,2,10,19,\n1984-1,2,1984,Frankie Goes To Hollywood,Relax,1,7,,1,\n1981-1,2,1981,Queen & David Bowie,Under Pressure,30,,,30,\n"
            "2003-1,2,2003,Beyonc\xc3\xa9" " featuring Jay-Z,Crazy in Love,1,1,4,3,\n1971-1,3,1971,Rod Stewart,Maggie May/Reason to Believe,2,2,2,3,\n1973-1,3,1973,Paul McCartney & Wings,Live and Let Die,20,20,,,\n"
            "2015-1,3,2015,Adele,Hello,1,1,,2,\n1984-2,3,1984,Lionel Richie,Hello,3,3,7,4,\n1978-1,2,1978,Cooper Brothers,The Dream Never Dies,,,,,48\n1965-1,3,1965,The Rolling Stones,(I Can't Get No) Satisfaction,1,1,1,9,\n"
            "1986-1,3,1986,Bon Jovi,Livin' on a Prayer,8,8,10,,\n"));
        std::vector<ChartRow> rows; check(loadCharts(list, rows).isEmpty() && rows.size() == 11, "the list loads (" + juce::String((int)rows.size()) + ")");
        check(rows.size() == 11 && rows[8].nearMiss && rows[8].best == 48 && !rows[0].nearMiss && rows[0].us == 10, "positions and near misses");
        Library lib(dir.getChildFile("lib"));
        juce::String idx = "id,file,artist,title,source_path\n"; //file, artist tag, title tag, the row expected (-1 = none), sure
        struct T { const char *file, *artist, *title; int row; bool sure; };
        const T t[] = {{"01 Take On Me (2015 Remaster).flac", "a\xe2\x80\x90ha", "Take On Me (2015 Remaster)", 0, true}, {"Frankie Goes to Hollywood - Relax.wav", "", "", 1, true}, {"Queen - Under Pressure.mp3", "Queen", "Under Pressure", 2, true},
            {"Beyonce - Crazy In Love (feat. Jay-Z).wav", "", "", 3, true}, {"Rod Stewart - Maggie May.wav", "", "", 4, true}, {"Paul McCartney - Live And Let Die.wav", "", "", 5, true}, {"Adele - Hello.wav", "", "", 6, true},
            {"Lionel Richie - Hello.wav", "", "", 7, true}, {"The Cooper Brothers - Dream Never Dies.wav", "", "", 8, true}, {"Rolling Stones - Satisfaction.wav", "", "", 9, true}, {"Bon Jovi - Living On A Prayer.wav", "", "", 10, true},
            {"Hello.wav", "", "", 6, false}, {"a-ha - Take On Me (Live).wav", "", "", 0, false}, {"a-ha - Take On Me (vocals).wav", "", "", 0, false}, {"Reel Big Fish - Take On Me.wav", "", "", -1, false},
            {"Relax - Frankie Goes To Hollywood.wav", "", "", 1, true}, {"Queen - Under Presure.wav", "", "", 2, false}, {"Daft Punk - One More Time.wav", "", "", -1, false}};
        int k = 0; for (auto& x : t) idx << "t" << juce::String(k++) << ",\"" << juce::String::fromUTF8(x.file) << "\",\"" << juce::String::fromUTF8(x.artist) << "\",\"" << juce::String::fromUTF8(x.title) << "\",\n";
        dir.getChildFile("lib").createDirectory(); dir.getChildFile("lib").getChildFile("index.csv").replaceWithText(idx);
        const auto m = matchCharts(lib, rows); std::map<juce::String, std::pair<int, bool>> got;
        for (auto& x : m.sure) got[x.id] = {x.row, true}; for (auto& x : m.unsure) got[x.id] = {x.row, false};
        k = 0; for (auto& x : t) { const juce::String id = "t" + juce::String(k++); const auto g = got.count(id) ? got[id] : std::pair<int, bool>{-1, false}; check(g.first == x.row && (x.row < 0 || g.second == x.sure), juce::String("match: ") + juce::String::fromUTF8(x.file) + " -> " + juce::String(g.first) + (g.second ? " sure" : "")); }
        check(applyCharts(lib, rows, m.sure) == (int)m.sure.size(), "every sure match is tagged");
        const auto tk = tagKeys(lib.customColumns()); auto users = lib.userValues(); const auto a = readTag(tk, users["t0"]), n = readTag(tk, users["t8"]);
        check(a.year == 1985 && a.best == 2 && !a.nearMiss && n.year == 1978 && n.best == 48 && n.nearMiss, "the tags read back");
        const int cols = (int)lib.customColumns().size(); std::vector<Match> yes{m.unsure.front()}; applyCharts(lib, rows, yes);
        const auto again = matchCharts(lib, rows); check(again.unsure.size() + 1 == m.unsure.size() && again.alreadyTagged == 1 && (int)lib.customColumns().size() == cols, "a match you confirmed is not asked again, and no column is made twice");
        //a better position that came from somewhere else stays when the list is read again; for another year the list wins
        lib.setUserValue("t2", tk.best, "4"); lib.setUserValue("t2", tk.group, "top 10"); applyCharts(lib, rows, m.sure);
        { const auto x = readTag(tk, lib.userValues()["t2"]); check(x.best == 4 && !x.nearMiss, "a higher position you already had is kept"); }
        lib.setUserValue("t2", tk.year, "1999"); applyCharts(lib, rows, m.sure);
        { const auto x = readTag(tk, lib.userValues()["t2"]); check(x.best == 30 && x.year == 1981, "another year's position is not kept"); }
        lib.addCustomColumn("UK weeks", true); lib.addCustomColumn("Chart score", true); lib.setUserValue("t0", "c_uk_weeks", "12"); lib.setUserValue("t0", "c_chart_score", "71.5");
        { const auto x = readTag(tagKeys(lib.customColumns()), lib.userValues()["t0"]); check(x.weeks == 12 && x.score == 71.5, "weeks on the chart and chart score read back"); }
    }
    dir.deleteRecursively();
    //2. the comparison
    { std::vector<Tag> t; for (int i = 0; i < 12; ++i) {Tag x; x.year = 1980 + i % 5; x.best = 1 + i; x.weeks = i + 1; x.score = 50; t.push_back(x);} for (int i = 0; i < 6; ++i) {Tag x; x.year = 1990; x.best = 5; x.weeks = 1 + i; t.push_back(x);} t.push_back({});
      const auto run = sidesOf(t, Versus::LongRun), pop = sidesOf(t, Versus::ChartScore); int hi = 0, lo = 0, late = 0; for (size_t i = 0; i < run.size(); ++i) {hi += run[i] == 1; lo += run[i] == 0; late += i >= 12 && run[i] >= 0;}
      check(hi == 4 && lo == 4 && run[0] == 0 && run[11] == 1 && run[5] == -1 && late == 0, "long and short runs: the outer thirds of five years with enough songs");
      check(std::all_of(pop.begin(), pop.end(), [](int s) {return s == -1;}), "all the same score: nothing to compare");
      const auto top = sidesOf(t, Versus::Top10Lower); check(top[0] == 1 && top[11] == -1 && top.back() == -1, "the chart comparisons go by position"); }
    //copies of the same song (what "one copy of each song" goes by)
    { check(songKey("03 - Alright (2015 - Remaster).wav") == "alright" && songKey("99 Problems.flac") == "99problems" && songKey("(Everything).wav") == "everything" && songKey("Feel Good Inc..wav") == "feelgoodinc", "song names");
      const std::vector<SongInfo> s{{"Loser.wav", "3 Doors Down", 200}, {"Pop.wav", "NSYNC", 200}, {"Loser.wav", "Beck", 200.5}, {"loser (Remastered).flac", "Beck", 201}, {"Loser (Live).wav", "Beck", 200}, {"Loser (Single Version).wav", "Beck", 180}, {"Loser.wav", "", 200}, {"Loser.wav", "Beck", 200, true}};
      auto has = [](const std::vector<std::pair<size_t, size_t>>& p, size_t a, size_t b) {return std::find(p.begin(), p.end(), std::pair<size_t, size_t>{a, b}) != p.end();};
      const auto near = findCopies(s, false), any = findCopies(s, true);
      check(has(near, 2, 3) && !has(near, 0, 2) && !has(near, 0, 1) && !has(near, 2, 4) && !has(near, 2, 5) && has(near, 2, 6), "copies: the same name, length and artist");
      check(has(any, 2, 5) && !has(any, 0, 5) && !has(any, 2, 4) && !has(any, 2, 7), "a single edit counts as the same song, a live version or one you ticked off does not"); }
    { std::vector<Sample> s; for (int b = 0; b < 4; ++b) for (int i = 0; i < 5; ++i) {s.push_back({b, 1, 100.0*b + 1}); s.push_back({b, 0, 100.0*b});} const auto r = compare(s); check(r.share == 1.0 && r.pairs == 100 && r.z() > 3, "always higher = 100%"); }
    { std::vector<Sample> s; for (int i = 0; i < 20; ++i) s.push_back({i < 10 ? 0 : 1, i < 10 ? (i < 9) : (i < 11), i < 10 ? 100.0 : 1.0}); check(compare(s).share == 0.5, "a difference between eras alone reads as no difference"); }
    //3. the fast score against the real replay, on made-up windows, at the original settings and at random ones
    const std::string ver = tunableVersionId(); check(fastScoreKnows(ver), "the fast score is for the newest Meter version (" + juce::String(ver) + "): a new version needs a look at fastScore()");
    if (!fastScoreKnows(ver)) return bad;
    std::vector<std::string> names; { const auto* mv = findMeterVersion(ver); auto run = mv->create(44100, 1); std::vector<float> z(44100, 0.1f); run->process(z.data(), z.data(), 44100); names = run->names; }
    check(names.size() > 10, "the window values have names");
    std::mt19937 rng(7); std::uniform_real_distribution<float> u(0, 1); std::vector<std::vector<float>> songs; std::vector<Trace> traces;
    for (int k = 0; k < 4; ++k) {
        std::vector<float> v; const int n = k < 2 ? 700 : 2600; //shorter and longer than the screen (1058)
        for (int w = 0; w < n; ++w) { const float e = 0.25f + 0.7f*u(rng)*(k % 2 ? (float)w/(float)n : 1.0f); for (auto& nm : names) { auto is = [&](const char* p) {return nm.rfind(p, 0) == 0;};
            v.push_back(is("PEAK") ? std::sqrt(e) : is("SLEW") ? e*e*0.5f*(0.4f + u(rng)) : is("ZERO") ? 60.0f + 900.0f*u(rng)*e : is("BZER") ? 80.0f + 60.0f*u(rng) : is("BRMS") ? 0.1f*e : is("BSLW") ? 0.03f*e : is("DSLW") ? 0.02f*(u(rng) - 0.5f) : is("DRMS") ? 0.2f*e*u(rng) : 30.0f*u(rng)); } }
        songs.push_back(v); traces.push_back(traceOf(ver, 44100, names, v, ScoreParams()));
        check(!songs.back().empty() && traces.back().windows() > (size_t)(n*0.99), "a trace for every window");
    }
    double worst = 0;
    for (int trial = 0; trial < 6; ++trial) {
        ScoreParams s; if (trial > 0 && trial < 4) for (auto& kn : knobs()) s.*(kn.m) = kn.lo + (kn.hi - kn.lo)*(0.15 + 0.6*u(rng));
        if (trial >= 4) {s.buildPower = trial == 4 ? -2.5 : -4.0; s.numPower = 0.6; s.numSize = trial == 4 ? 0.5 : -0.3;} //rising counts against a song; the number made bigger or smaller
        for (size_t k = 0; k < songs.size(); ++k) {
            ScoreParams& p = scoreParams(); const ScoreParams keep = p; p = s; auto run = createTunableRun(ver, 44100, 1); for (size_t w = 0; w + names.size() <= songs[k].size(); w += names.size()) run->feedWindow(names, &songs[k][w]); p = keep;
            const int real = run->result().bonusValue; const double fast = fastScore(traces[k], s).number;
            if (real >= 1000) {check(fast > 985, "off the scale in both");} else {const double off = std::fabs(std::max(1.45, fast) - (real + 0.5)) - 0.5; worst = std::max(worst, off/(real + 1.0)); check(off <= 0.01*real + 0.1, "fast score " + juce::String(fast, 3) + " = the real one " + juce::String(real) + " (trial " + juce::String(trial) + ", song " + juce::String((int)k) + ")");}
        }
    }
    std::cout << "Fast score: largest difference from the real replay " << juce::String(100*std::max(0.0, worst), 2) << "%\n";
    //4. the search: finds a planted difference, and does not claim one in random data
    auto planted = [&](bool real, unsigned seed) {
        std::mt19937 g(seed); std::normal_distribution<float> nd(0, 1); static std::vector<Trace> tr; tr.clear(); tr.reserve(160); std::vector<TuneTrack> tt;
        for (int i = 0; i < 160; ++i) { const int side = i % 2; Trace x; const float apart = 6.0f + 1.5f*nd(g) + (real && side == 0 ? 3.5f : 0.0f), line = 0.6f + 0.35f*std::fabs(nd(g));
            for (int w = 0; w < 300; ++w) {const float b = 4.0f + 0.4f*nd(g); x.v.insert(x.v.end(), {b, b, std::max(0.1f, b - apart*0.25f), 0.8f, std::max(0.05f, line + 0.1f*nd(g))});}
            tr.push_back(std::move(x)); tt.push_back({1960 + (i/2 % 8)*5, side, nullptr}); }
        for (size_t i = 0; i < tt.size(); ++i) tt[i].trace = &tr[i];
        const auto r = tune(tt, ScoreParams(), 0.3, 120);
        auto middle = [&](const ScoreParams& sp) { std::vector<double> n; for (auto& t : tr) n.push_back(fastScore(t, sp).number); std::nth_element(n.begin(), n.begin() + (long)(n.size()/2), n.end()); return n[n.size()/2]; };
        check(std::fabs(std::log(middle(r.best)/middle(ScoreParams()))) < 0.15, "the middle song's number stays where Chris has it (" + juce::String(middle(ScoreParams()), 1) + " -> " + juce::String(middle(r.best), 1) + ")");
        return r;
    };
    { const auto r = planted(true, 3); std::cout << "Search, planted difference: " << r.before.share << " -> " << r.after.share << " on unseen years\n"; check(r.problem.isEmpty() && r.seenAfter > 0.8 && r.after.share > 0.8 && r.after.share >= r.before.share - 0.02, "finds a planted difference"); }
    { int claimed = 0; for (unsigned s = 1; s <= 4; ++s) {const auto r = planted(false, s); claimed += r.proven(); if (s == 1) std::cout << "Search, random data: " << r.before.share << " -> " << r.after.share << " on unseen years (" << r.seenAfter << " on the years it saw)\n";} check(claimed == 0, "claims nothing in random data (" + juce::String(claimed) + " of 4)"); }
    { //the search never starts from the sliders, and the numbers it gives stay where Chris's are
        std::vector<TuneTrack> tt; for (size_t i = 0; i < 48; ++i) tt.push_back({1960 + (int)(i/2 % 4)*5, (int)(i % 2), &traces[i % traces.size()]}); ScoreParams odd; odd.matchPower = 2.9; odd.buildPower = 0.05; odd.numSize = 1.6;
        const auto a = tune(tt, ScoreParams(), 0.3, 60), b = tune(tt, odd, 0.3, 60); bool same = b.hasNow && !a.hasNow; for (auto& kn : knobs()) same = same && a.best.*(kn.m) == b.best.*(kn.m); check(same && a.best.numSize == b.best.numSize, "the same result wherever the sliders are");
        check(!planted(true, 5).why.empty(), "says which settings mattered"); }
    { //the arrangement sketch: a quiet verse with little low end, then a loud, deep and bright chorus
        const std::vector<std::string> names{"PEAK_LEFT", "PEAK_RIGHT", "SLEW_LEFT", "SLEW_RIGHT", "ZERO_LEFT", "ZERO_RIGHT", "BRMS_LEFT", "BRMS_RIGHT"}; std::vector<float> v;
        for (int w = 0; w < 250; ++w) { const bool chorus = w >= 120; const float p = chorus ? 0.9f : 0.5f, s = chorus ? 0.5f : 0.02f, z = chorus ? 300.0f : 20.0f, r = chorus ? 0.2f : 0.05f; v.insert(v.end(), {p, p, s, s, z, z, r, r}); }
        const auto k = sketchOf(names, v); const size_t blocks = k.size()/(size_t)kSketchColumns; auto at = [&](int c, size_t b) { const auto& q = sketchColumns()[c]; return q.lo + (q.hi - q.lo)*k[(size_t)c*blocks + b]/255.0; };
        check(blocks == 20 && at(0, 15) > at(0, 5) + 20 && at(4, 15) > at(4, 5) + 5 && at(7, 15) > at(7, 5) + 10 && std::fabs(at(10, 15) - 20.0*std::log10(0.2)) < 0.4 && std::fabs(at(4, 5) - 40.0*std::log10(0.5)) < 0.3, "the sketch tells the verse from the chorus");
        check(unpackSketch(packSketch(k)) == k, "the sketch survives being written as text"); check(sketchOf({"PEAK_LEFT"}, {1.0f}).empty(), "no sketch without the values it needs"); }
    { Tag c; c.year = 1985; c.best = 60; c.nearMiss = true; Tag u; u.otherYear = 1986; const auto x = sidesOf({c, u, Tag()}, Versus::Charted); check(x[0] == 1 && x[1] == 0 && x[2] == -1 && songYear(u) == 1986 && songYear(c) == 1985, "charted against the rest, where the year is known"); }
    { //the balance line: a flat song does not move; going up and going down count the same; a song that swings back travels more than one that only climbs
        auto song = [&](auto level) { Trace t; for (int w = 0; w < 4000; ++w) { const float x = (float)level((double)w/4000.0); t.v.insert(t.v.end(), {1.0f, 1.0f, 1.0f, 0.6f, x}); } return movementOf(balanceLine(t)); };
        const auto flat = song([](double) {return 1.0;}), up = song([](double x) {return 0.6 + 0.8*x;}), down = song([](double x) {return 1.4 - 0.8*x;}), swing = song([](double x) {return 1.0 + 0.4*std::sin(x*25.0);});
        check(flat.ok && flat.range < 0.001 && flat.travel < 0.001, "a flat balance line does not move"); check(up.range > 0.15 && std::fabs(up.range - down.range) < 0.03 && std::fabs(up.travel - down.travel) < 0.05*up.travel + 0.02, "up and down count the same");
        check(swing.travel > 3*up.travel, "swinging travels more than climbing"); check(unpackSketch(packLine(std::vector<float>(1200, 0.5f))).size() == 200, "the balance line as text");
    }
    bad += hitTargetTest();
    bad += deepSearchTest();
    bad += shapeSelfTest(); bad += rulesSelfTest(); bad += cubeSelfTest(); bad += blobSelfTest();
    { const auto r = tune({}, ScoreParams(), 0.3, 10); check(r.problem.isNotEmpty(), "says so when there are too few songs"); }
    return bad;
}

}} // namespace

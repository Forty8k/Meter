// Which tracks of the library are copies of the same song. Judged by the NAME, never by the measurements alone: with thousands of tracks a lot of unrelated
// loud songs share their length, loudness and peaks (that rule used to hide hundreds of songs as "copies").
#pragma once
#include <juce_core/juce_core.h>
#include <cmath>
#include <map>
#include <vector>

namespace mdark {

struct SongInfo { juce::String file, artist; double seconds = 0; bool notACopy = false; };   // notACopy: you said so ("Not a duplicate")

// the name without case, spaces, the extension, a leading track number and anything in brackets, e.g. "03 - Alright (2015 - Remaster).wav" -> "alright"
inline juce::String songKey(const juce::String& file)
{
    juce::String f = file.replaceCharacter('\\', '/').fromLastOccurrenceOf("/", false, false).toLowerCase();
    if (f.length() > 5 && f.lastIndexOfChar('.') >= f.length() - 5) f = f.upToLastOccurrenceOf(".", false, false);
    juce::String bare, all; int depth = 0;
    for (auto p = f.getCharPointer(); !p.isEmpty();) {
        const auto c = p.getAndAdvance(); const bool open = c == '(' || c == '[', shut = c == ')' || c == ']';
        if (juce::CharacterFunctions::isLetterOrDigit(c)) { all << juce::String::charToString(c); if (depth == 0) bare << juce::String::charToString(c); }
        if (open) ++depth; else if (shut && depth > 0) --depth;
    }
    if (bare.isEmpty()) return all;   //a name that is all brackets
    const juce::String t = f.trimStart(); int i = 0; while (i < t.length() && i < 3 && juce::CharacterFunctions::isDigit(t[i])) ++i;
    const bool numbered = i > 0 && (t.substring(i).startsWith(". ") || t.substring(i).startsWith(" - ")); //"03 - Name", not "99 Problems"
    return numbered && bare.length() > i ? bare.substring(i) : bare;
}

// what the brackets say about it being another recording: "(Live)" and "(Instrumental)" are not copies of the song itself; "(2015 Remaster)" or "(feat. X)" are
inline juce::String versionMarks(const juce::String& file)
{
    juce::String inside; int depth = 0;
    for (auto p = file.toLowerCase().getCharPointer(); !p.isEmpty();) { const auto c = p.getAndAdvance(); if (c == '(' || c == '[') {++depth; inside << " ";} else if ((c == ')' || c == ']') && depth > 0) {--depth; inside << " ";} else if (depth > 0) inside << (juce::CharacterFunctions::isLetterOrDigit(c) ? juce::String::charToString(c) : juce::String(" ")); }
    juce::StringArray w; w.addTokens(inside, " ", ""); w.removeEmptyStrings();
    juce::StringArray marks;
    for (const char* k : {"live", "remix", "acoustic", "instrumental", "demo", "extended", "karaoke", "rework", "refix", "dub", "acapella", "cappella", "orchestral", "unplugged"}) if (w.contains(k)) marks.add(k);
    for (int i = 0; i < w.size(); ++i) if (w[i] == "mix" && !(i > 0 && juce::StringArray{"original", "radio", "single", "stereo", "mono", "album"}.contains(w[i-1]))) marks.addIfNotAlreadyThere("remix");
    return marks.joinIntoString("+");
}

// false only when both artists are known and share no word ("My Girl" by Otis Redding and by The Temptations)
inline bool artistsAgree(const juce::String& a, const juce::String& b)
{
    auto words = [](const juce::String& s) {
        juce::String t; for (auto p = s.toLowerCase().getCharPointer(); !p.isEmpty();) { const auto c = p.getAndAdvance(); if (c == '\'' || c == '.' || c == 0x2019) continue; t << (juce::CharacterFunctions::isLetterOrDigit(c) ? juce::String::charToString(c) : juce::String(" ")); }
        juce::StringArray w; w.addTokens(t, " ", ""); w.removeEmptyStrings();
        for (int i = w.size(); --i >= 0;) if (w.size() > 1 && juce::StringArray{"the", "and", "feat", "ft", "featuring", "with", "of", "his", "her", "orchestra", "band"}.contains(w[i])) w.remove(i);
        return w;
    };
    if (a.trim().isEmpty() || b.trim().isEmpty() || a.equalsIgnoreCase(b)) return true;
    const auto x = words(a), y = words(b); if (x.isEmpty() || y.isEmpty()) return true;
    for (auto& w : x) if (y.contains(w)) return true;
    return x.joinIntoString("") == y.joinIntoString("");   //"DJ Shadow" / "DJShadow"
}

// Pairs of copies (indexes into `songs`). anyLength = false: only within 2 seconds of the same length (the red "possible duplicate" rows).
// true: a single edit and an album version count as one song too, where the artist is known on both.
inline std::vector<std::pair<size_t, size_t>> findCopies(const std::vector<SongInfo>& songs, bool anyLength)
{
    std::map<juce::String, std::vector<size_t>> byName;
    for (size_t i = 0; i < songs.size(); ++i) { if (songs[i].notACopy) continue; const auto k = songKey(songs[i].file); if (k.isNotEmpty()) byName[k + "|" + versionMarks(songs[i].file)].push_back(i); }
    std::vector<std::pair<size_t, size_t>> out;
    for (auto& kv : byName) for (size_t x = 0; x < kv.second.size(); ++x) for (size_t y = x + 1; y < kv.second.size(); ++y) {
        const auto &a = songs[kv.second[x]], &b = songs[kv.second[y]];
        const bool sameLength = std::fabs(a.seconds - b.seconds) <= 2.0, known = a.artist.trim().isNotEmpty() && b.artist.trim().isNotEmpty();
        if ((sameLength || (anyLength && known)) && artistsAgree(a.artist, b.artist)) out.push_back({kv.second[x], kv.second[y]});
    }
    return out;
}

} // namespace mdark

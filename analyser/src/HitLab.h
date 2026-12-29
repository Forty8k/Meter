// gradeLAB's chart work: tags library tracks with their chart position, compares the measurements of big hits with songs that did less well in the same
// years, and searches for the grade settings that tell them apart. Nothing here changes Chris's code or the Library's own grades.
#pragma once
#include <juce_core/juce_core.h>
#include <functional>
#include <vector>
#include "Engine.h"
#include "OriginalScorer.h"

namespace mdark { namespace hits {

//---------------------------------------------------------------- 1. chart tags
struct ChartRow {
    int batch = 0, year = 0, best = 0, world = 0, us = 0, uk = 0;   // 0 = not in that chart. best: the best yearly position, or a near miss's best weekly position
    bool nearMiss = false;                                          // it charted, but never made the top of any of the lists
    juce::String artist, title;
    juce::String name() const { return artist + " - " + title; }
};
// The chart list (analyser_tracks.csv). Returns "" or what is wrong with the file.
juce::String loadCharts(const juce::File& csv, std::vector<ChartRow>& rows);

struct Match { juce::String id, track; int row = -1; juce::String why, folder; };   // why: the reason it needs checking (unsure ones only)
struct Matches { std::vector<Match> sure, unsure; std::vector<int> missing; int alreadyTagged = 0; };
// Finds each library track's song in the list by artist and title (your values, then the file's tags, then the file name). Changes nothing.
// A track is only "sure" when both agree and nothing in its name says it is another version (live, remix, a stem ...).
Matches matchCharts(Library& lib, const std::vector<ChartRow>& rows);
// Writes the tags into your own columns "Chart year", "Chart best", "Chart world", "Chart US", "Chart UK" and "Chart group". Returns how many tracks.
int applyCharts(Library& lib, const std::vector<ChartRow>& rows, const std::vector<Match>& matches);
struct Tag { int year = 0, best = 0; bool nearMiss = false; int otherYear = 0; int weeks = 0; double score = -1; };   // weeks: the longest run on the US or UK chart; score: 0-100, every week on the chart and how high, against its own five years (-1 = not known)
struct TagKeys { juce::String year, best, group, usWeeks, ukWeeks, score; };                // the keys of those columns ("" = not there yet)
TagKeys tagKeys(const std::vector<CustomColumn>& columns);
Tag readTag(const TagKeys& k, const std::map<juce::String, juce::String>& values);

//---------------------------------------------------------------- 2. the comparison
enum class Versus { Top10NearMiss = 1, Top10Lower = 2, AllNearMiss = 3, LongRun = 4, ChartScore = 5, Charted = 6 };
inline int songYear(const Tag& t) { return t.year > 0 ? t.year : t.otherYear; }   // the chart year, or (a song that never charted) the year it came out: 0 = not known
// Which side each song is on: 1 = the bigger hits (or the longer runs, or the higher chart scores), 0 = the others, -1 = not in this comparison.
// The last two compare the top third with the bottom third of the charted songs of the same five years (at least 9 of them).
std::vector<int> sidesOf(const std::vector<Tag>& tags, Versus v);
struct Words { const char *one, *many, *other; };                    // "bigger hit", "bigger hits", "other song"
Words wordsFor(Versus v);
struct Sample { int block = 0, side = -1; double value = 0; };       // block: only songs of the same block (five years) are compared with each other
struct Split { double share = 0.5, error = 0; int bigger = 0, others = 0; long pairs = 0; bool enough() const { return bigger >= 10 && others >= 10; }
               double z() const { return error > 0 ? (share - 0.5)/error : 0; } };
// Of all pairs (a bigger hit, another song, same block): the share where the bigger hit has the HIGHER value. 0.5 = no difference. Ties count half; values that are not finite are left out.
Split compare(const std::vector<Sample>& samples);
inline int blockOf(int year) { return year/5; }

//---------------------------------------------------------------- 3. fast scoring and the search
// One track's five numbers per window, taken from a real run of the tunable meter (ScoreParams::trace).
struct Trace { std::vector<float> v; size_t windows() const { return v.size()/5; } };
Trace traceOf(const std::string& versionId, double sampleRate, const std::vector<std::string>& names, const std::vector<float>& values, const ScoreParams& settings);
struct Parts { double number = 0, energy = 0, match = 0, build = 0, spread = 0; };   // number: 1 = best, no upper limit; match: 1 = the meters always agree
// The last stage of Meter 0.6.8's scoring worked out from a trace: the seven settings shown first in gradeLAB, some thousand times faster than a replay.
Parts fastScore(const Trace& t, const ScoreParams& s, double traceBlackLine = 0.3);
// THE BALANCE LINE (the black line on meterDARK's top bar): Chris's black line divided by how far the three meters are apart, smoothed over about 2 seconds, from 6 seconds in. One value per window
// (NaN before that). Always with Chris's own settings. range: how far it strays from its average over the song; travel: how much it moves up AND down, added up. Both relative to its average, so
// neither cares how high the line sits, or which way it goes.
std::vector<float> balanceLine(const Trace& t, double traceBlackLine = 0.3);
struct Movement { double range = 0, travel = 0; bool ok = false; };  // travel: per minute, read every 4 seconds so that jitter does not count
Movement movementOf(const std::vector<float>& line);
juce::String packLine(const std::vector<float>& line);              // half-second averages, 16 bit (value*20000, 65535 = none), zipped as text, for a closer look outside the app
bool fastScoreKnows(const std::string& versionId);                   // the Meter versions whose last stage this is

struct TuneTrack { int year = 0, side = -1; const Trace* trace = nullptr; };
struct TuneResult {
    juce::String problem;            // not empty = could not run
    ScoreParams best;                // the settings found with every year in use
    Split before, after;             // before: Chris's settings. after: on years the search had NOT seen (each year held back once)
    Split now; bool hasNow = false;  // the settings on the sliders, if they are not Chris's (they may have been tuned on these very songs)
    std::vector<std::pair<double ScoreParams::*, double>> why;   // the settings that differ from Chris's, and how much of the share goes when that one is put back; biggest first
    double seenAfter = 0.5;          // on the years it was tuned on: flattering, for comparison only
    //three errors above guessing, not two: over 1500 searches in random data two let 3% through, three let 0.3% through (the folds are not independent, and the button gets pressed often)
    bool proven() const { return problem.isEmpty() && after.share - before.share > after.error && after.share - 0.5 > 3*after.error; }
};
// Always starts from Chris's settings. now: what is on the sliders (its ADVANCED settings are in the traces, so they stay).
TuneResult tune(const std::vector<TuneTrack>& tracks, const ScoreParams& now, double traceBlackLine, int tries,
                std::function<void(double)> progress = {}, std::function<bool()> shouldStop = {});

// THE ARRANGEMENT SKETCH: where each meter's cloud sits, every half second (kSketchWindows windows), so that the shift from one part of a song to another can be looked at over any
// length of time outside the app. kSketchColumns bytes per block, one column after the other, each value 0-255 over the range in sketchColumns(); packed and written as text.
constexpr int kSketchWindows = 12, kSketchColumns = 12;
struct SketchColumn { const char* name; double lo, hi; };
const SketchColumn* sketchColumns();
std::vector<unsigned char> sketchOf(const std::vector<std::string>& names, const std::vector<float>& values);   // empty when the values it needs are missing
juce::String packSketch(const std::vector<unsigned char>& sketch);
std::vector<unsigned char> unpackSketch(const juce::String& text);

int selfTest();   // --hit-test: returns how many checks failed

}} // namespace

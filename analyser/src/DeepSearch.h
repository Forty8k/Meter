// DEEP SEARCH (gradeLAB): 1. other ways for Chris's meters to LISTEN (how long each one remembers, how full its cloud can get, which part of it counts), tried on half of the chart songs and
// tested once on the other half; 2. a few hundred measurements of every song, for a look outside the app. It changes nothing: it writes three files and shows what it found.
#pragma once
#include "HitLab.h"
#include <array>
#include <functional>
#include <map>
#include <memory>

namespace mdark { namespace hits {

// One song, ready for quick scoring: everything about a window that does not depend on how the meters listen.
struct Prep {
    struct W { float pL, pR, dotPL, dotPR, dotSL, dotSR, dotBL, dotBR, vol, line; double clip; unsigned char sL, sR, bL, bR; bool scored; };
    std::vector<W> w;
};
Prep prepare(const std::vector<std::string>& names, const std::vector<float>& values, const ScoreParams& s = ScoreParams());   // values as traceOf gets them (level-matched); of s only the clip level and the clip decays count here
// Chris's scores without his drawing: about a thousand times quicker than traceOf(), and equal to it (--hit-test checks that).
void quickTrace(const Prep& song, const ScoreParams& s, Trace& out);
const std::vector<double ScoreParams::*>& listening();
// gradeLAB's live grades: one song, scored again at every move of a slider. Only what the move touches is worked out again. The grade as Chris's meter writes it ("" = 1000 or more).
class LiveSong {
public:
    juce::String grade(const std::vector<std::string>& names, const std::vector<float>& values, bool matched, const ScoreParams& s);
private:
    Prep prep; Trace trace; std::vector<double> heard; const void* from = nullptr; bool wasMatched = false; double line = 0.3;
};
void parallel(size_t n, const std::function<void(size_t)>& f);

struct DeepSong { juce::String id, artist; int year = 0, side = -1; std::shared_ptr<const std::vector<std::string>> names; std::function<const std::vector<float>&()> values; juce::StringArray info; };  // side: 1 bigger, 0 smaller, -1 only measured
struct DeepResult {
    juce::String problem; int tries = 0, searched = 0, kept = 0; double fastError = 0;   // fastError: the largest difference between the quick scores and Chris's real ones on a few songs, as a share
    ScoreParams bestGrade, bestMove; Split gradeChris, gradeBest, moveChris, moveBest;   // all four on the songs kept aside. Higher = the bigger hit has the better value
    double gradeSeen = 0.5, moveSeen = 0.5; bool stopped = false, saved = true;
    bool proven() const { return moveBest.share >= 0.63 && moveBest.share - moveChris.share > 0.01; }   // the rule agreed beforehand
};
// Writes deep-songs.csv, deep-tries.csv and deep-result.txt into the folder. progress: 0-1 and what it is doing. infoNames: the columns of DeepSong::info.
DeepResult deepSearch(const std::vector<DeepSong>& songs, const juce::StringArray& infoNames, const juce::File& folder, int tries, std::function<void(double, const juce::String&)> progress, std::function<int()> shouldStop);   // 0 = go on, 1 = stop, test the best so far, 2 = the app is closing: drop everything
bool deepKeptAside(const juce::String& artist);                            // which half a song is in: by artist, so no artist is in both

std::vector<double> songFeatures(const std::vector<std::string>& names, const std::vector<float>& values, const Trace& chris);
const std::vector<std::string>& songFeatureNames();
int deepSearchTest();                                                       // part of --hit-test

}} // namespace

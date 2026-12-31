// CHRIS'S RULES (gradeLAB, for research): what he says a hit record's sound does (his video on Meter 0.6.8, see CHRIS-ON-METER.md), measured in every song from the stored windows and held against
// the charts. Only the rules the deep search and the Shape test had not looked at. It changes nothing: it writes two files and says what it found.
#pragma once
#include "BlobShape.h"

namespace mdark { namespace hits {

const std::vector<std::string>& ruleNames();                               // the measurements, in order
std::vector<double> songRules(const std::vector<std::string>& names, const std::vector<float>& values);   // values as stored (real level). All NaN = under half a minute of music
struct Rule { const char *name, *say; int at; double sign; };              // a rule he gives, the measurement that stands for it, and which way is his way (+1 = more is better)
const std::vector<Rule>& chrisRules();
struct RulesResult { juce::String problem; int songs = 0; bool stopped = false, saved = true; std::vector<Split> chart, charted, artist; double under = 0, underNever = 0; CubeResult cube; BlobResult blob; };   // per rule: high against low Chart score, hits against never charted (same years), and the same by the same artist. under: the share of hits with fewer than 1 in 100 moments past his limit
// Writes rules-songs.csv and rules-result.txt into the folder. DeepSong::side as in shapeTest
RulesResult rulesTest(const std::vector<DeepSong>& songs, const juce::StringArray& infoNames, const juce::File& folder, std::function<void(double, const juce::String&)> progress, std::function<int()> shouldStop);
int rulesSelfTest();                                                       // part of --hit-test

}} // namespace

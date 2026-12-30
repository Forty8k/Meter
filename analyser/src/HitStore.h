// The HIT TARGET in the library: the measurements of every track (hit-readings.csv), the target made from your own hits, and the grade of every track against it
// (hit-target.csv: the Library's columns "Hit target" and "Furthest off"). The calculation itself is in HitTarget.h, the file meterDARK shares.
#pragma once
#include "Engine.h"
#include "HitTarget.h"
#include <map>

namespace mdark { namespace hits {

constexpr double kHitScore = 85.0;                                       // a hit = a Chart score of at least this (70 or 95 give almost the same target)
struct HitYears { int from = 0, to = 0; juce::String genre; bool operator== (const HitYears& o) const { return from == o.from && to == o.to && genre == o.genre; } };   // 0 = open; genre: "" = all, else as mdhit::genreGroup() writes it
using HitReadings = std::map<juce::String, mdhit::Reading>;              // track id -> what was measured

HitReadings loadHitReadings(const Library& lib);                         // empty when they were made by another Meter version
bool saveHitReadings(const Library& lib, const HitReadings& r);
HitYears loadHitYears(const Library& lib);
void saveHitYears(const Library& lib, HitYears y);
mdhit::Reading measureHit(const std::string& versionId, double sampleRate, const std::vector<std::string>& names, const std::vector<float>& values);   // one track's stored windows (not level-matched)

struct HitResult { mdhit::Target target; std::map<juce::String, mdhit::Grade> grades; std::vector<mdhit::Song> songs; double inside = 0; bool builtIn = false; };   // songs: every hit, all years; inside: the share of the chosen hits that land inside themselves; builtIn: too few hits here, so it is the target meterDARK comes with
// Your hits (one copy of each, 1 to 10 minutes long), the target of the chosen years, and the grade of every measured track. No filter plays a part.
HitResult gradeByHits(const Table& index, const std::map<juce::String, std::map<juce::String, juce::String>>& mine, const std::vector<CustomColumn>& columns, const HitReadings& readings, HitYears years);
bool saveHitGrades(const Library& lib, const HitResult& r);
juce::File meterHitFile();                                               // <app data>/meterDARK/hit-target.csv: year, genre and the seven numbers of each hit. No titles, no chart positions
bool sendHitsToMeter(const HitResult& r, const juce::File& to = meterHitFile());

int hitTargetTest();                                                     // part of --hit-test

}} // namespace

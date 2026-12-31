// THE CUBE (gradeLAB, for research; his idea, 31 Dec 2026): foundation's Hz, the level and the tone of every moment as one point in a box, as meterDARK 3D draws it. What shape do those points make, how
// big is it, which way does it lean, and how much does it change from one stretch of a song to the next. Two shapes can have the same volume and still be quite different, so the volume is only one of the values.
// Measured by "Chris's rules" (RulesTest.h) and by the deep search, from the stored windows; the same sums as measureCube() in meterDARK 3D (CubeView.inc): change both or neither.
#pragma once
#include "DeepSearch.h"

namespace mdark { namespace hits {

struct CubeForm { int n = 0; double hz = 0, dB = 0, tone = 0, sdHz = 0, sdDb = 0, sdTone = 0, volume = 0, tiltHzDb = 0, tiltHzTone = 0, tiltDbTone = 0; bool ok() const { return n >= 24; } };   // the middle (hz in octaves: log2), the spread (one standard deviation: octaves, dB, dB) and how much two of them go together (-1 to 1)
struct CubeSong { std::vector<std::array<double, 10>> sum; int windows() const { return std::max(0, (int)sum.size() - 1); } CubeForm at(int from, int to) const; };   // running totals, one more than there are windows
constexpr int kCubeLengths = 5; extern const int cubeLengths[kCubeLengths];    // in windows: about 2, 4, 8, 16 and 32 seconds
int cubeDots(const std::vector<std::string>& names, const std::vector<float>& values, const std::function<void(size_t, double, double, double, bool)>& dot);   // every dot of the music: window, Hz (octaves), dB under the loud moments, tone, past full scale. Returns the windows of music (0 = under half a minute)
double cubeHz(double zero);                                                // a stored zero crossing length as foundation shows it, in Hz (20 at least)
CubeSong cubeSong(const std::vector<std::string>& names, const std::vector<float>& values);   // values as stored. Empty = under half a minute of music
const std::vector<std::string>& cubeNames();
std::vector<double> cubeMeasures(const std::vector<std::string>& names, const std::vector<float>& values);
// Which of them tell the hits apart: chosen on half of the artists, then checked on the other half, which played no part in the choice
struct CubeFind { std::string name; double sign = 1; Split seen, charted, chart, artist; };   // seen: where it was chosen. The other three on the artists kept aside: hits against never charted (same years), high against low Chart score, and hits against the same artist's songs that never charted
struct CubeResult { std::vector<CubeFind> best; CubeFind together; std::vector<std::string> used; int tried = 0; };   // together: the few that add most to each other, as one number
CubeResult cubeSearch(const std::vector<DeepSong>& songs, const std::vector<std::vector<double>>& measured);
juce::String cubeReport(const CubeResult& r);
juce::String cubeSay(const CubeFind& f);                                   // in plain words
int cubeSelfTest();                                                        // part of --hit-test

}} // namespace

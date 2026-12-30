// SHAPES OVER TIME (gradeLAB): what the clouds on meterDARK's maps look like over any length of time, how much they differ from one moment to the next, and at which length of time that
// shows best. A short window sees call and response, a long one verse against chorus; the wrong one blurs them into a single steady shape. Used by the 3D view and by the Shape test.
#pragma once
#include "DeepSearch.h"

namespace mdark { namespace hits {

// One song in half seconds (kShapeBlock windows), silence before and after taken off. Kept as sums, so a window of any length costs nothing.
constexpr int kShapeBlock = 12; constexpr double kShapeSeconds = kShapeBlock*4096.0/96000.0;
struct Shape { double pitch = 0, width = 0, level = 0, height = 0, tone = 0, toneWidth = 0; };   // the middle and the spread: foundation (position on the map, 0-199), level (dB), detail (dB, 0 = blue dots)
struct ShapeSong {
    std::vector<std::array<double, 8>> sum;                                // running totals; one more than there are blocks
    int blocks() const { return std::max(0, (int)sum.size() - 1); }
    Shape at(int from, int length) const;                                  // the cloud of these blocks
};
ShapeSong shapeSong(const std::vector<std::string>& names, const std::vector<float>& values);   // values as stored (not level-matched: the song's own rise and fall has to stay). Empty = under half a minute of music
std::vector<Shape> shapeLine(const ShapeSong& s, int length);              // one per block, for drawing: of the windows that touch a moment the calmest one, so a change of shape stays a clean edge

constexpr int kShapeWindows = 7; extern const int shapeWindows[kShapeWindows];   // in blocks: 1, 2, 4 ... 64 seconds (near enough)
enum ShapeMeter { kShapeHz, kShapeDb, kShapeSlew, kShapeAll, kShapeMeters };
struct ShapeStats {
    double real[kShapeWindows][6] = {}, chance[kShapeWindows][6] = {}; bool has[kShapeWindows] = {};   // how much each of the six values differs between windows; chance = with the half seconds in random order
    double contrast(int w, int meter) const;                               // what is left once chance is taken off, in steps you can see
    int clearest(int meter = kShapeAll) const;                             // the window that shows most of it; -1 = nothing above chance
    double repeat[kShapeMeters] = {}, repeats[kShapeMeters] = {};          // it comes back every ... seconds, and how strongly (0-1)
};
ShapeStats shapeStats(const ShapeSong& s);
ShapeSong shuffled(const ShapeSong& s, unsigned seed);                     // its half seconds in random order
struct ShapeCount { int shapes = 0; double biggest = 1, changes = 0; };    // shapes held for at least a twelfth of the song; the share of the one held most; changes a minute
ShapeCount countShapes(const std::vector<Shape>& line, int length, bool detail = false, double stepX = 0, double stepDb = 0, std::vector<int>* which = nullptr);   // line: from shapeLine(), length: the one it was made with (a shape has to last half of that). steps: how far apart two shapes have to be (0 = the usual). which: the shape every block belongs to

struct ShapeResult {
    juce::String problem; int songs = 0; bool stopped = false, saved = true; int typical[kShapeMeters] = {}, window[kShapeMeters] = {}; Split chart[kShapeMeters], charted[kShapeMeters];   // both on the songs kept aside, with the window chosen on the others
    std::map<juce::String, int> clearest;                                  // track id -> window number, or -1
};
// Every song at every window length. Writes shape-songs.csv, shape-best.csv and shape-result.txt into the folder. DeepSong::side: 1 high, 0 low Chart score, 2 a hit but not high here, 3 never charted (year known), -1 only measured
ShapeResult shapeTest(const std::vector<DeepSong>& songs, const juce::StringArray& infoNames, const juce::File& folder, std::function<void(double, const juce::String&)> progress, std::function<int()> shouldStop);
int shapeSelfTest();                                                       // part of --hit-test

}} // namespace

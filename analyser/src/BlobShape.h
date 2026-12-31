// THE BLOB (gradeLAB, for research; his idea, 31 Dec 2026): the space a song's dots fill in the cube (Hz, level, tone), kept as it is instead of as an average and a spread (CubeShape.h). Two separate clumps stay two clumps.
// Measured with "Chris's rules" and saved for every song in blob-songs.csv. The question: does it tell hits from songs that never charted better than the cube's few numbers do, on top of the hit target.
#pragma once
#include "CubeShape.h"

namespace mdark { namespace hits {

constexpr int kBlobHz = 10, kBlobDb = 8, kBlobTone = 12, kBlobCells = kBlobHz*kBlobDb*kBlobTone;   // the whole song: Hz in even steps on foundation's scale, level under the song's loud moments (3 dB steps near the top, wider below), tone in 4 dB steps
constexpr int kFormSide = 9, kFormCells = kFormSide*kFormSide*kFormSide;                            // one stretch at a time, each round its own middle: what shape it makes, wherever it sits (steps of half an octave, 2.5 dB, 2.5 dB)
constexpr int kFormLengths = 2; extern const int formLengths[kFormLengths];                          // in windows: about 4 and 16 seconds
struct Blob { std::vector<float> whole, form[kFormLengths]; std::vector<double> numbers; bool ok() const { return !whole.empty(); } };   // each grid adds up to 1
const std::vector<std::string>& blobNames();                               // the numbers: for stretches of about 2 to 32 seconds how much space they fill, and how much of it the next one, and any other one, shares
Blob songBlob(const std::vector<std::string>& names, const std::vector<float>& values);   // values as stored. Empty = under half a minute of music
double blobShare(const std::vector<float>& a, const std::vector<float>& b);  // how much two of them overlap, 0-1
juce::String packBlob(const std::vector<float>& g); std::vector<float> unpackBlob(const juce::String& s, int cells);   // for the file: the roots, 0-255, packed
// How much each song looks like the hits rather than the never charted songs of the same five years, learnt on half of the artists and checked on the other half
struct BlobResult { Split seen, charted, chart, artist; int learnt = 0; std::vector<double> like; };
BlobResult blobSearch(const std::vector<DeepSong>& songs, const std::vector<Blob>& blobs);
juce::String blobReport(const BlobResult& r);
int blobSelfTest();                                                        // part of --hit-test

}} // namespace

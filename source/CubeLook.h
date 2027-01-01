#pragma once
#include <algorithm>
#include <array>
#include <cmath>
//How the cube view looks, saved with the project. main: what has the big place (0 cube, 1 foundation, 2 slew, 3 tone, 4 the readouts). show: bit 1 the red area at every angle, bit 2 the dots as one soft cloud. (Bit 0 was the white lines, gone since 1 Jan 2027: he never used them.)
//yaw and pitch: 0 to 90 degrees each. 0, 0 = straight at foundation; 90, 0 = straight at slew; any, 90 = from above, tone: each the same way round as its flat square.
struct CubeLook {
    int main = 0, show = 0, len = 0; float yaw = 45.0f, pitch = 40.0f; //(his default view, 31 Dec 2026). len: how many windows the focus shows once you have set its length (0 = as long as the dots stay); it stays set when you go back to live
    bool operator==(const CubeLook& o) const {return main == o.main && show == o.show && len == o.len && std::abs(yaw - o.yaw) < 1.0e-4f && std::abs(pitch - o.pitch) < 1.0e-4f;}
    bool operator!=(const CubeLook& o) const {return !(*this == o);}
};

//THE ZOOM (1 Jan 2027): which part of each scale the pictures show. A range belongs to its scale, not to a picture, so foundation, slew, tone and the cube always agree. 0 = Hz (foundation's position, 199 - the timeline's),
//1 = level, 2 = warm to bright (dB of slew against peak; 0 = a blue dot).
namespace zoom {
enum {hz, level, tone, axes};
//LEVEL is a height: as in punch (the square root of the level, 1 = full scale) down to -24 dB, and from there on even steps in dB, joined without a kink. By the square root alone everything under -60 dB had 3% of the picture.
constexpr float joint = 0.2511886f, steep = 0.0144594f;
inline float heightOf(float tall) {return tall > joint ? tall : joint + (40.0f*std::log10(std::max(tall, 1.0e-3f)) + 24.0f)*steep;} //tall: the square root of the level, as the windows keep it
inline float heightAt(float dB) {return dB > -24.0f ? std::pow(10.0f, dB/40.0f) : joint + (dB + 24.0f)*steep;}
struct View {
    float lo[axes] = {-2.0f, joint - 39.0f*steep, -24.0f}, hi[axes] = {201.0f, 1.1f, 24.0f}; //the usual view: from 20 Hz, -63 to +1.7 dB, 24 dB either way
    float place(int a, float v) const {return (v - lo[a])/(hi[a] - lo[a]);} //0-1 across the picture (also outside it)
    float value(int a, float at) const {return lo[a] + at*(hi[a] - lo[a]);}
    float span(int a) const {return hi[a] - lo[a];}
    bool usual(int a) const {const View u; return std::abs(lo[a] - u.lo[a]) < 0.002f*u.span(a) && std::abs(hi[a] - u.hi[a]) < 0.002f*u.span(a);}
    bool usual() const {return usual(0) && usual(1) && usual(2);}
    bool operator==(const View& o) const {for (int a = 0; a < axes; ++a) if (std::abs(lo[a] - o.lo[a]) > 1.0e-5f || std::abs(hi[a] - o.hi[a]) > 1.0e-5f) return false; return true;}
    bool operator!=(const View& o) const {return !(*this == o);}
    //no closer than this, and no further out than there is anything: 20 Hz and up, -90 to +12 dB, 36 dB either way
    static constexpr float least[axes] = {14.0f, 0.04f, 3.0f}, low[axes] = {-2.0f, joint - 66.0f*steep, -36.0f}, high[axes] = {201.0f, 1.9952623f, 36.0f};
    void set(int a, float from, float to) {
        if (!std::isfinite(from) || !std::isfinite(to)) return; if (from > to) std::swap(from, to);
        const float w = std::min(std::max(to - from, least[a]), high[a] - low[a]), start = std::min(std::max((from + to - w)*0.5f, low[a]), high[a] - w); lo[a] = start; hi[a] = start + w;
    }
    //What is past the end of a scale in the usual view stands at its edge, as it always did; once you are closer in, whatever is outside is not in the picture. (Very quiet dots are never piled up at the bottom.)
    float edge(int a, float v) const {const View u; v = std::min(v, std::max(hi[a], u.hi[a])); return a == level ? v : std::max(v, std::min(lo[a], u.lo[a]));}
    std::array<float, 6> key() const {return {lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]};}
};
struct Saved { //on: the pictures show `view`; off: the usual view, and a click on "zoom" brings `view` back
    View view; bool on = false; bool operator==(const Saved& o) const {return on == o.on && view == o.view;} bool operator!=(const Saved& o) const {return !(*this == o);}
};
}

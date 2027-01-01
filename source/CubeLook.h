#pragma once
#include <cmath>
//How the cube view looks, saved with the project. main: what has the big place (0 cube, 1 foundation, 2 tone, 3 Hz v tone). show: bit 1 the red area, bit 2 the dots as one soft cloud. (Bit 0 was the white lines, gone since 1 Jan 2027: he never used them.)
//yaw and pitch: 0 to 90 degrees each. 0, 0 = straight at foundation; 90, 0 = straight at tone; any, 90 = from above, Hz v tone: each the same way round as its flat square.
struct CubeLook {
    int main = 0, show = 0, len = 0; float yaw = 45.0f, pitch = 40.0f; //(his default view, 31 Dec 2026). len: how many windows the focus shows once you have set its length (0 = as long as the dots stay); it stays set when you go back to live
    bool operator==(const CubeLook& o) const {return main == o.main && show == o.show && len == o.len && std::abs(yaw - o.yaw) < 1.0e-4f && std::abs(pitch - o.pitch) < 1.0e-4f;}
    bool operator!=(const CubeLook& o) const {return !(*this == o);}
};

#pragma once
#include <cmath>
//How the cube view looks, saved with the project. main: what has the big place (0 cube, 1 foundation, 2 tone, 3 Hz v tone). show: bit 0 the white lines (the box and the tone line), bit 1 the red area. They are measured whether they show or not. The white lines start switched off (his choice after trying them).
//yaw and pitch: 0 to 90 degrees each. 0, 0 = straight at foundation; 90, 0 = straight at tone; any, 90 = from above, Hz v tone: each the same way round as its flat square.
struct CubeLook {
    int main = 0, show = 2; float yaw = 45.0f, pitch = 24.0f;
    bool operator==(const CubeLook& o) const {return main == o.main && show == o.show && std::abs(yaw - o.yaw) < 1.0e-4f && std::abs(pitch - o.pitch) < 1.0e-4f;}
    bool operator!=(const CubeLook& o) const {return !(*this == o);}
};

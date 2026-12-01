#pragma once

namespace stranger_things {
enum class LightType { Directional, Point, Spot };
// TODO: Add position, direction, color, intensity, attenuation and cone angles.
struct Light {
    LightType type = LightType::Point;
};
}

#pragma once

#include <glm/glm.hpp>

namespace stranger_things {

enum class LightType { Directional, Point, Spot };

struct Light {
    LightType type = LightType::Point;
    bool enabled = true;
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, -1.0f, 0.0f}; // Direction along the rays.
    glm::vec3 ambient{0.05f};
    glm::vec3 diffuse{0.8f};
    glm::vec3 specular{1.0f};
    float intensity = 1.0f;
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;
    float innerAngleDegrees = 12.5f;
    float outerAngleDegrees = 17.5f;
};

} // namespace stranger_things

#pragma once

#include <vector>
#include <glm/glm.hpp>

namespace stranger_things {

struct Obstacle {
    float minX = 0.0f;
    float minZ= 0.0f;
    float maxX= 0.0f;
    float maxZ= 0.0f;
};

bool circleHitsBox(glm::vec2 c, float r, const Obstacle& b);

glm::vec3 resolveMove(glm::vec3 from, glm::vec3 to, float r, const std::vector<Obstacle>& obs);

}
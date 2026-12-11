#include "Collision.h"

namespace stranger_things {

bool circleHitsBox(glm::vec2 c, float r, const Obstacle& b) {
    float closestX = glm::clamp(c.x, b.minX, b.maxX);
    float closestZ = glm::clamp(c.y, b.minZ, b.maxZ);
    float dx = c.x - closestX;
    float dz = c.y - closestZ;
    return dx * dx + dz * dz < r * r;
}

glm::vec3 resolveMove(glm::vec3 from, glm::vec3 to, float r, const std::vector<Obstacle>& obs) {
    for (const Obstacle& o : obs) {
        if (circleHitsBox(glm::vec2(to.x, to.z), r, o)) {
            return from;   
        }
    }
    return to; 
}

}
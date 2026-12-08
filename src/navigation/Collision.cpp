#include "Collision.h"

namespace stranger_things {

bool circleHitsBox(glm::vec2 c, float r, const Obstacle& b) {
    if (c.x - r > b.maxX || c.x + r < b.minX || c.y - r > b.maxZ || c.y + r < b.minZ){
        return false;
    }
    return true;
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
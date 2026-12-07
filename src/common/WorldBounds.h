#pragma once
#include <glm/glm.hpp>

namespace stranger_things {
struct WorldBounds {
    float minX = -6.0f;
    float maxX = 6.0f;
    float minZ = -5.0f;
    float maxZ = 5.0f;

    glm::vec3 clampPosition(glm::vec3 position, float margin = 0.3f) const
    {
        position.x = glm::clamp(position.x, minX + margin, maxX - margin);
        position.z = glm::clamp(position.z, minZ + margin, maxZ - margin);
        return position;
    }
};
}

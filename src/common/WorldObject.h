#pragma once
#include "Transform.h"
#include <memory>
#include <string>

namespace stranger_things {
class Model3D;
enum class ObjectAnimation { Rock, Float };

struct WorldObject {
    std::string name;
    Transform transform;
    bool visible = true;
    std::shared_ptr<Model3D> model;
    glm::vec3 modelOffset{0.0f};
    Transform startTransform;
    bool interactive = false;
    bool horrorAnimated = true;
    ObjectAnimation animation = ObjectAnimation::Rock;
    float animationTime = -1.0f;
    glm::vec3 cameraOffset{0.0f, 0.5f, 2.0f};
    float interactionRange = 3.0f;
    float maxViewAngleDeg = 45.0f;
        
};
}

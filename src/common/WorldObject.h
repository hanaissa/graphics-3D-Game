#pragma once
#include "Transform.h"
#include <memory>
#include <string>

namespace stranger_things {
class Model3D;
class InteractiveObject;
enum class ObjectMotion { Rock, Float, None };

struct WorldObject {
    std::string name;
    Transform transform;
    bool visible = true;
    bool solid = true;
    std::shared_ptr<Model3D> model;
    std::shared_ptr<InteractiveObject> interaction;
    glm::vec3 modelOffset{0.0f};
    Transform startTransform;
    bool interactive = false;
    bool horrorAnimated = true;
    bool horrorOnly = false;
    ObjectMotion animation = ObjectMotion::Rock;
    glm::vec3 cameraOffset{0.0f, 0.5f, 2.0f};
    float interactionRange = 3.0f;
    float maxViewAngleDeg = 45.0f;
        
};
}

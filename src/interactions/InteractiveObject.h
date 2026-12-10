#pragma once

#include <string>
#include <vector>
#include <glm/glm.hpp>

#include "common/Transform.h"
#include "graphics/Model3D.h"
#include "lighting/ShaderProgram.h"
#include "interactions/ObjectAnimation.h"

namespace stranger_things {

struct InteractionConfig {
    float range = 2.0f;  //allowed distance so we interact after we press E 
    float maxViewAngleDeg = 35.0f; //allowed angle so we interact after we press E 
    glm::vec3 cameraOffset{0.0f}; // where camera goes to object 
    glm::vec3 targetOffset{0.0f}; //where camera targets 
    float holdTime = 0.5f; //time to wait after animation ends
};

struct HorrorIdleSpec {
    std::string part; // which part animates lao "" yeb2a el object kolo
    glm::vec3 axis{0.0f, 1.0f, 0.0f};
    glm::vec3 pivot{0.0f};
    float angleDeg = 5.0f;
    float speed = 1.0f; 
};

class InteractiveObject {
public:
    InteractiveObject(std::string name, Model3D* model, const Transform& base, const InteractionConfig& config);

    void addAnimation(const AnimationSpec& spec);
    bool hasMultipleAnimationTypes() const;

    glm::vec3 getCameraWorldPosition() const;
    glm::vec3 getCameraWorldTarget() const;

    void setHorrorIdle(const HorrorIdleSpec& spec);
    void setModelOffset(glm::vec3 offset);
    void setTransform(const Transform& transform);

    const std::string& getName() const;
    const InteractionConfig& getConfig() const;
    glm::vec3 getPosition() const;

    float horizontalDistanceTo(const glm::vec3& p) const;
    bool isWithinRange(const glm::vec3& playerPos) const;
    bool isWithinViewAngle(const glm::vec3& playerPos, const glm::vec3& playerFront) const;
    bool canInteract(const glm::vec3& playerPos, const glm::vec3& playerFront) const;

    void startInteraction();
    void update(float dt);
    bool isInteractionFinished() const;
    void resetToInitialState();

    void setHorrorMode(bool on);

    glm::mat4 getMeshMatrix(const std::string& meshName) const;
    glm::vec3 getMeshTint(const std::string& meshName) const;
    void draw(const ShaderProgram& shader, const Model3D::EmissionProvider& emission = {}) const;

private:
    std::string name;
    Model3D* model;
    Transform base; //reseting position 
    glm::vec3 modelOffset{0.0f};
    InteractionConfig config;
    std::vector<ObjectAnimation> animations;
    HorrorIdleSpec horror;
    bool horrorOn = false;
    float horrorTime = 0.0f;
    bool interacting = false;
    float holdTimer = 0.0f;
};

}

#pragma once
#include "../common/WorldObject.h"
#include "../common/WorldBounds.h"
#include "../engine/FrameTime.h"
#include "../lighting/LightingManager.h"
#include "Environment.h"
#include <string>
#include <vector>

namespace stranger_things {
class ShaderProgram;

class Scene {
public:
    std::string name;
    WorldBounds bounds;
    glm::vec3 spawnPosition{0.0f,0.0f,3.5f};
    float spawnYaw = -90.0f;
    glm::vec3 backgroundColor{0.1f,0.1f,0.15f};
    bool outdoor = false;
    std::vector<WorldObject> objects;

    virtual ~Scene() = default;
    virtual void load() = 0;
    void update(const FrameTime& time);
    void draw(const ShaderProgram& shader, const Environment& environment,
              const FrameTime& time, bool horror, glm::vec3 eye) const;
    int findInteractiveObject(glm::vec3 eye, glm::vec3 direction) const;
    bool interact(int index);
    bool isAnimating() const;
    void resetAnimations();
    glm::vec3 getObjectCenter(int index) const;
    void addObject(const std::string& name, const std::string& path,
                   glm::vec3 position, float height, bool interactive = false,
                   ObjectAnimation animation = ObjectAnimation::Rock,
                   float yaw = 0.0f, bool horrorAnimated = true, float importRotationX = 0.0f);
};
}

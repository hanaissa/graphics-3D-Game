#pragma once
#include "../common/WorldObject.h"
#include "../common/WorldBounds.h"
#include "../engine/FrameTime.h"
#include "../lighting/LightingManager.h"
#include "Environment.h"
#include "../interactions/InteractiveObject.h"
#include "../navigation/Collision.h"
#include <string>
#include <string_view>
#include <vector>

namespace stranger_things {
class ShaderProgram;

struct SceneViewBounds {
    glm::vec3 center;
    glm::vec3 size;
};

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
    virtual void update(const FrameTime& time);
    // View-dependent lights are updated after the final camera pose is known.
    void updateLighting(const FrameTime& time, bool horror, glm::vec3 eye, glm::vec3 direction);
    LightingManager& lighting() { return lighting_; }
    const LightingManager& lighting() const { return lighting_; }
    const LightingManager& normalLighting() const { return normalLighting_; }
    glm::mat4 objectModelMatrix(const WorldObject& object, const FrameTime& time, bool horror) const;
    virtual void onLeave() {}
    void draw(const ShaderProgram& shader, const Environment& environment,
              const FrameTime& time, bool horror, glm::vec3 eye) const;
    void setupInteractions();
    std::vector<InteractiveObject*> getInteractiveObjects() const;
    std::vector<Obstacle> getObstacles() const;
    SceneViewBounds getViewBounds() const;
    void resetAnimations();
    glm::vec3 getObjectCenter(int index) const;
    glm::vec3 getInteractionCameraPosition(int index) const;
    void addObject(const std::string& name, const std::string& path,
                   glm::vec3 position, float height, bool interactive = false,
                   ObjectMotion animation = ObjectMotion::Rock,
                   float yaw = 0.0f, bool horrorAnimated = true, float importRotationX = 0.0f);
protected:
    LightingManager lighting_;
    LightingManager normalLighting_;
    void saveNormalLighting() { normalLighting_ = lighting_; horrorPreview_ = false; }
    std::size_t reservePointLight(const Light& light);
    virtual void updateDynamicLights(const FrameTime&, bool, glm::vec3, glm::vec3) {}
    virtual MaterialEmission materialEmission(const WorldObject&, std::string_view) const { return {}; }
private:
    bool horrorPreview_ = false;
};
}

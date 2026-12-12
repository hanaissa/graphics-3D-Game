#pragma once
#include "Scene.h"
namespace stranger_things {
class Scene2 : public Scene {
public:
    ~Scene2() override;
    void load() override;
    void toggleCampfire();
    void drawCampfire(const glm::mat4& view, const glm::mat4& projection) const;
    std::size_t puzzlePointSlot() const { return puzzlePoint_; }
    std::size_t supernaturalPointSlot() const { return supernaturalPoint_; }
    bool castleUnlocked = false;
protected:
    void updateDynamicLights(const FrameTime&, bool, glm::vec3 eye, glm::vec3 direction) override;
private:
    bool campfireLit_ = true;
    std::size_t campfireObject_ = 0, campfirePoint_ = 0;
    std::unique_ptr<ShaderProgram> flameShader_;
    std::unique_ptr<Mesh> flameCard_;
    unsigned int flameAtlas_ = 0;
    std::size_t puzzlePoint_ = 0, supernaturalPoint_ = 0;
};
}

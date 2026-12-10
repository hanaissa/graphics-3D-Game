#pragma once
#include "Scene.h"
namespace stranger_things {
class Scene2 : public Scene {
public:
    void load() override;
    std::size_t puzzlePointSlot() const { return puzzlePoint_; }
    std::size_t supernaturalPointSlot() const { return supernaturalPoint_; }
    bool castleUnlocked = false;
protected:
    void updateDynamicLights(const FrameTime&, bool, glm::vec3 eye, glm::vec3 direction) override;
private:
    std::size_t puzzlePoint_ = 0, supernaturalPoint_ = 0;
};
}

#pragma once
#include "Scene.h"
#include "../lighting/AlphabetLightController.h"
namespace stranger_things {
class Scene1 : public Scene {
public:
    void load() override;
    void update(const FrameTime& time) override;
    void onLeave() override;
    // Member 2 can invoke the same playback API from final puzzle triggers.
    AlphabetLightController& alphabet() { return *alphabet_; }
    const AlphabetLightController& alphabet() const { return *alphabet_; }
    std::size_t alphabetObjectIndex() const { return alphabetObject_; }
    std::size_t alphabetPointSlot() const { return alphabetPoint_; }
    std::size_t supernaturalPointSlot() const { return supernaturalPoint_; }
protected:
    void updateDynamicLights(const FrameTime&, bool, glm::vec3, glm::vec3) override;
    MaterialEmission materialEmission(const WorldObject&, std::string_view) const override;
private:
    void setupBookshelf(std::size_t index);
    std::unique_ptr<AlphabetLightController> alphabet_;
    std::size_t alphabetObject_ = 0, alphabetPoint_ = 0, supernaturalPoint_ = 0;
};
}

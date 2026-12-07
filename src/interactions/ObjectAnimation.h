#pragma once

#include <string>
#include <glm/glm.hpp>

namespace stranger_things {

enum class AnimationType { Rotate, Translate, Scale, ColorChange };

struct AnimationSpec {
    AnimationType type = AnimationType::Rotate;
    std::string part;
    float delay = 0.0f;
    float duration = 2.0f;
    bool returnToStart = false;
    int cycles = 0;
    glm::vec3 pivot{0.0f}; //for rot
    glm::vec3 axis{0.0f, 1.0f, 0.0f}; //for rot
    float angleDeg = 90.0f; //for rot
    glm::vec3 offset{0.0f};
    glm::vec3 targetScale{1.0f};
    glm::vec3 targetColor{1.0f};
};

class ObjectAnimation {
public:
    explicit ObjectAnimation(const AnimationSpec& spec);

    void play();
    void update(float dt);
    void reset();

    bool isPlaying() const;
    bool isFinished() const;
    AnimationType getType() const;
    bool appliesTo(const std::string& meshName) const;

    float getProgress() const;
    float getAmount() const;
    glm::mat4 getTransform() const;
    glm::vec3 getColorTint() const;

private:
    AnimationSpec spec;
    float elapsed = 0.0f;
    bool playing = false;
    bool finished = false;
};

}
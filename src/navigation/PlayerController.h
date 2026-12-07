#pragma once

#include <glm/glm.hpp>
#include "common/WorldBounds.h"
#include "navigation/Player.h"

namespace stranger_things {

struct MovementInput {
    bool forward = false, backward = false, left = false, right = false;
};

class PlayerController {
public:
    explicit PlayerController(Player& player);

    void setBounds(const WorldBounds& b);
    void setEnabled(bool e);
    bool isEnabled() const;

    void update(const MovementInput& in, float dt);
    glm::vec3 computeMoveDirection(const MovementInput& in) const;

    bool hitBoundaryThisFrame() const;
    bool isMoving() const;

private:
    void applyMovement(const MovementInput& in, float dt);

    Player& player;
    WorldBounds bounds;
    bool enabled = true;
    bool hitBoundary = false;
    bool moving = false;
};

}
#pragma once

#include <glm/glm.hpp>
#include "common/WorldBounds.h"
#include "navigation/Player.h"
#include "navigation/Collision.h" 
#include <vector>  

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
    void update(const MovementInput& in, float dt, glm::vec3 forward);
    glm::vec3 computeMoveDirection(const MovementInput& in) const;

    bool hitBoundaryThisFrame() const;
    bool isMoving() const;
    
    void setObstacles(const std::vector<Obstacle>& obs); 

private:
    glm::vec3 computeMoveDirection(const MovementInput& in, glm::vec3 forward) const;
    void applyMovement(glm::vec3 direction, float dt);

    Player& player;
    WorldBounds bounds;
    bool enabled = true;
    bool hitBoundary = false;
    bool moving = false;
    std::vector<Obstacle> obstacles;
};

}
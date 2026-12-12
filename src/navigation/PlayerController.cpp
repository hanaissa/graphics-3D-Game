#include "PlayerController.h"


namespace stranger_things {

PlayerController::PlayerController(Player& player) : player(player) {
}

void PlayerController::setBounds(const WorldBounds& b) { // needed cause kol scene leh bounds 8er 
    this->bounds = b;
}

void PlayerController::setEnabled(bool e) {
    this->enabled = e;
}

bool PlayerController::isEnabled() const {
    return this->enabled;
}

void PlayerController::update(const MovementInput& in, float dt) {
    update(in, dt, player.getFront());
}

void PlayerController::update(const MovementInput& in, float dt, glm::vec3 forward) {
    this->hitBoundary = false;
    this->moving = false; //resetting them cause this is a new frame it is called per frame 
    if (!this->enabled || dt <= 0.0f) {
        return;
    }
    applyMovement(computeMoveDirection(in, forward), dt);
}

glm::vec3 PlayerController::computeMoveDirection(const MovementInput& in) const {
    return computeMoveDirection(in, player.getFront());
}

glm::vec3 PlayerController::computeMoveDirection(const MovementInput& in, glm::vec3 forward) const {
    float forwardA = (in.forward ? 1.0f : 0.0f) - (in.backward ? 1.0f : 0.0f);
    float rightA   = (in.right   ? 1.0f : 0.0f) - (in.left     ? 1.0f : 0.0f);
    const glm::vec3 right = glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::vec3 direction = forward * forwardA + right * rightA;
    return glm::dot(direction, direction) > 0.0f ? glm::normalize(direction) : glm::vec3(0.0f);
}

void PlayerController::applyMovement(glm::vec3 direction, float dt) {
    glm::vec3 oldPos = player.getPosition();
    glm::vec3 wanted = oldPos + direction * player.getMoveSpeed() * dt;
    wanted = resolveMove(oldPos, wanted, player.getRadius(), this->obstacles);
    glm::vec3 clamped = bounds.clamp(wanted, player.getRadius());
    if (clamped != wanted) {
        this->hitBoundary = true;
    }
    if (clamped != oldPos) {
        this->moving = true;
    }
    player.setPosition(clamped);
}

bool PlayerController::hitBoundaryThisFrame() const {
    return this->hitBoundary;
}

bool PlayerController::isMoving() const {
    return this->moving;
}

void PlayerController::setObstacles(const std::vector<Obstacle>& obs) {   
    this->obstacles = obs;    
}
}
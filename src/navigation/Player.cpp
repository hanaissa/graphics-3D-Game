#include "Player.h"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace stranger_things {

Player::Player(glm::vec3 spawnPosition, float spawnYawDeg) {
    setPosition(spawnPosition);
    setYaw(spawnYawDeg);
}

glm::vec3 Player::getPosition() const {
    return this->position;
}

void Player::setPosition(const glm::vec3& p) {
    glm::vec3 newP = p; 
    newP.y=0.0f;
    this->position = newP;
}

float Player::getYaw() const {
    return this->yawDeg;
}

void Player::setYaw(float deg) {
    this->yawDeg = deg;
}

void Player::turn(float deltaYawDeg) {
    this->yawDeg += deltaYawDeg;
}

glm::vec3 Player::getFront() const {
     float yawRad = glm::radians(yawDeg);
    return glm::normalize(glm::vec3(std::cos(yawRad), 0.0f, std::sin(yawRad)));
}

glm::vec3 Player::getRight() const {
    return glm::normalize(cross(this->getFront(),glm::vec3(0.0f, 1.0f, 0.0f)));
}

float Player::getMoveSpeed() const {
    return this->moveSpeed;
}

float Player::getTurnSpeed() const {
    return this->turnSpeed;
}

float Player::getRadius() const {
    return this->radius;
}

float Player::getEyeHeight() const {
    return this->eyeHeight;
}

void Player::setModel(Model3D* m, const Transform& correction) {
    this->model = m;
    this->modelCorrection = correction;
}

glm::mat4 Player::getModelMatrix() const {
     glm::mat4 m(1.0f);                                                                     
    m = glm::translate(m, this->position);                                                
    m = glm::rotate(m, glm::radians(90.0f - this->yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));  
    return m * this->modelCorrection.toMatrix(); 
    //My yaw and the model's rotation start counting from different directions, so 90 - yaw converts my yaw into the model's rotation, which makes the model face the direction it walks.
    //correction needed if model too big or something                                          
}

void Player::setVisible(bool v) {
    this->visible = v;
}

bool Player::isVisible() const {
    return this->visible;
}

void Player::draw(const ShaderProgram& shader) const {
    if(!this->isVisible() || this->model == nullptr){
        return;
    }
    shader.setMat4("model", getModelMatrix());
    model->Draw(shader);
}

void Player::respawn(const glm::vec3& pos, float yawDeg) {
    this->setPosition(pos);
    this->setYaw(yawDeg);
}

}

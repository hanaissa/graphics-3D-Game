#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

Camera::Camera(glm::vec3 pos, float initialYaw, float initialPitch) {
    position = pos;
    worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
    setOrientation(initialYaw, initialPitch);
}

glm::vec3 Camera::getPosition() const {
    return position;
}

glm::vec3 Camera::getTarget() const {
    return target;
}

glm::vec3 Camera::getUp() const {
    return up;
}

void Camera::setPosition(glm::vec3 pos) {
    position = pos;
    target = position + front; 
}

void Camera::setTarget(glm::vec3 tar) {
    target = tar;
}

void Camera::setUp(glm::vec3 upp) {
    up = upp;
}


glm::vec3 Camera::getDirection() const {
    return target - position;
}

glm::vec3 Camera::getNormalizedDirection() {
    glm::vec3 dir = getDirection();
    if(glm::length(dir)==0) {
        return dir;
    }
    return glm::normalize(dir);
}

glm::mat4 Camera::getViewMatrix() const {
    return glm::lookAt(position, target, up);
}

glm::mat4 Camera::getPerspectiveMatrix(float fov, float aspectRatio, float nearPlane, float farPlane) const {
    return glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
}

glm::mat4 Camera::getOrthographicMatrix(float left, float right, float bottom, float top, float nearPlane, float farPlane) const {
    return glm::ortho(left, right, bottom, top, nearPlane, farPlane);
}


glm::vec3 Camera::calculateDirection(float yaw, float pitch) const {
    float yawRad = glm::radians(yaw);
    float pitchRad = glm::radians(pitch);

    glm::vec3 direction;

    direction.x = std::cos(yawRad) * std::cos(pitchRad);
    direction.y = std::sin(pitchRad);
    direction.z = std::sin(yawRad) * std::cos(pitchRad);

    return glm::normalize(direction);
}

glm::vec3 Camera::calculateRight(glm::vec3 front, glm::vec3 worldUp) const {
    return glm::normalize(glm::cross(front, worldUp)); 
}

glm::vec3 Camera::calculateUp(glm::vec3 right, glm::vec3 front) const {
    return glm::normalize(glm::cross(right, front));
}

void Camera::updateCameraVectors() {
    front = calculateDirection(yaw, pitch);
    right = calculateRight(front, worldUp);
    up = calculateUp(right, front);
    target = position + front;
}

void Camera::setOrientation(float newYaw, float newPitch) {
    yaw = newYaw;
    pitch = glm::clamp(newPitch, -89.0f, 89.0f);
    updateCameraVectors();
}

void Camera::rotate(float deltaYaw, float deltaPitch) {
    yaw += deltaYaw;
    pitch += deltaPitch;
    setOrientation(yaw, pitch);
}

void Camera::rotateRight(float rotationSpeed, float deltaTime) {
    float deltaYaw = rotationSpeed * deltaTime;
    rotate(deltaYaw, 0.0f);
}

void Camera::rotateLeft(float rotationSpeed, float deltaTime) {
    float deltaYaw = -rotationSpeed * deltaTime;
    rotate(deltaYaw, 0.0f);
}

void Camera::rotateUp(float rotationSpeed, float deltaTime) {
    float deltaPitch = rotationSpeed * deltaTime;
    rotate(0.0f, deltaPitch);
}

void Camera::rotateDown(float rotationSpeed, float deltaTime) {
    float deltaPitch = -rotationSpeed * deltaTime;
    rotate(0.0f, deltaPitch);
}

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


glm::vec3 Camera::getDirection() const {
    return target - position;
}

glm::vec3 Camera::getNormalizedDirection()const{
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
    glm::vec3 result = glm::cross(front, worldUp);

    if (glm::length(result) <= 0.0f)
        return glm::vec3(0.0f);

    return glm::normalize(result);
}

glm::vec3 Camera::calculateUp(glm::vec3 right, glm::vec3 front) const {
    glm::vec3 result = glm::cross(right, front);

    if (glm::length(result) <= 0.0f)
        return glm::vec3(0.0f);

    return glm::normalize(result);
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
    if (deltaYaw == 0.0f && deltaPitch == 0.0f)
        return;

    setOrientation(yaw + deltaYaw, pitch + deltaPitch);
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

void Camera::updateFirstPerson(glm::vec3 playerPosition, float eyeHeight) {
    glm::vec3 cameraposition = playerPosition + glm::vec3(0.0f, eyeHeight, 0.0f);
    setPosition(cameraposition);
}
void Camera::updateThirdPerson(glm::vec3 playerPosition, float distance, float height,float targetHeight,glm::vec3 playerFront) {
    glm::vec3 newCamera= playerPosition -(playerFront*distance)+(glm::vec3(0.0f, height, 0.0f));
    setPosition(newCamera);
    glm::vec3 newTarget=playerPosition+glm::vec3(0.0f,targetHeight,0.0f);
    lookAtTarget(newTarget);

}

void Camera::setTopView(glm::vec3 sceneCenter,float height){
    if (height <= 0.0f)
        return;
    position=sceneCenter+ glm::vec3(0.0f,height,0.0f);
    target=sceneCenter;
    front=glm::vec3(0,-1,0);
    right=calculateRight(front,glm::vec3(0.0f, 0.0f, -1.0f));
    up=calculateUp(right,front);
    yaw = -90.0f;
    pitch = -90.0f;
}

void Camera::lookAtTarget(glm::vec3 newTarget) {
    if (glm::length(newTarget - position) < 0.0001f)
        return;

    target = newTarget;
    front = glm::normalize(newTarget - position);
    synchronizeAngles();
    float yawRad = glm::radians(yaw);
    right = glm::normalize(glm::vec3(-std::sin(yawRad),0.0f,std::cos(yawRad)));
    up = calculateUp(right, front);

}

void Camera::synchronizeAngles() {
    float horizontalLength = glm::length(glm::vec2(front.x, front.z));
    if (horizontalLength > 0.0001f)
        yaw = glm::degrees(std::atan2(front.z, front.x));

    pitch = glm::degrees(std::atan2(front.y, horizontalLength));
}

void Camera::setFrontView(glm::vec3 sceneCenter,float distance){
     position=sceneCenter+ glm::vec3(0.0f,0.0f,distance);
     setPosition(position);
     lookAtTarget(sceneCenter);
}

void Camera::setSideView(glm::vec3 sceneCenter,float distance){
     position=sceneCenter+ glm::vec3(distance,0.0f,0.0f);
     lookAtTarget(sceneCenter);

}

glm::vec3 Camera::calculateShakeOffset(float deltaTime,float frequency,float intensity)const{
    float x= (std::sin(deltaTime*frequency)) * intensity;
    float y= (std::cos(deltaTime*frequency)) * intensity;
    return glm::vec3(x,y,0.0f);

}

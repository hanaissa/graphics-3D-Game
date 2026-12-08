#pragma once
#include <glm/glm.hpp>

class Camera {
private:
    glm::vec3 position;
    glm::vec3 target;
    glm::vec3 up;
    float yaw;
    float pitch;
    glm::vec3 front;
    glm::vec3 right;
    glm::vec3 worldUp;

public:
    Camera(glm::vec3 pos, float initialYaw, float initialPitch);
    glm::vec3 getPosition() const;
    glm::vec3 getTarget() const;
    glm::vec3 getUp() const;
    float getYaw() const { return yaw; }
    float getPitch() const { return pitch; }
    void setPosition(glm::vec3 pos);
    glm::vec3 getDirection() const;
    glm::vec3 getNormalizedDirection()const;
    glm::mat4 getViewMatrix() const;
    glm::mat4 getPerspectiveMatrix(float fov, float aspectRatio, float nearPlane, float farPlane) const;
    glm::mat4 getOrthographicMatrix(float left, float right, float bottom, float top, float nearPlane, float farPlane) const;
    glm::vec3 calculateDirection(float yaw, float pitch) const;
    glm::vec3 calculateRight(glm::vec3 front , glm::vec3 worldUp) const;   
    glm::vec3 calculateUp(glm::vec3 right, glm::vec3 front) const;
    void updateCameraVectors();
    void setOrientation(float newYaw, float newPitch);
    void rotate(float deltaYaw, float deltaPitch);
    void rotateRight(float rotationSpeed, float deltaTime);
    void rotateLeft(float rotationSpeed, float deltaTime);
    void rotateUp(float rotationSpeed, float deltaTime);
    void rotateDown(float rotationSpeed, float deltaTime);
    void updateFirstPerson(glm::vec3 playerPosition,float eyeHeight);
    void updateThirdPerson(glm::vec3 playerPosition, float distance, float height,float targetHeight,glm::vec3 playerFront);
    void lookAtTarget(glm::vec3 newTarget);
    void synchronizeAngles();
    void setTopView(glm::vec3 sceneCenter,float height);
    void setFrontView(glm::vec3 sceneCenter,float distance);
    void setSideView(glm::vec3 sceneCenter,float distance);
    glm::vec3 calculateShakeOffset(float deltaTime,float frequency,float intensity)const;
};
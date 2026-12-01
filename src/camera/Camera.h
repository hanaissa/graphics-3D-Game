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
    void setPosition(glm::vec3 pos);
    void setTarget(glm::vec3 tar);
    void setUp(glm::vec3 upp);
    glm::vec3 getDirection() const;
    glm::vec3 getNormalizedDirection();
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
};
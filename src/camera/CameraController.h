#pragma once
#include "Camera.h"
#include <optional>
namespace stranger_things {


enum class CameraMode {
    FirstPerson,
    ThirdPerson,
    Top,
    Front,
    Side
};

class CameraController {
public:
    void setCameraMode(CameraMode mode );
    CameraController(Camera& camera);
    CameraMode getCameraMode() const;
    void update(glm::vec3 playerPosition, glm::vec3 playerFront, glm::vec3 sceneCenter, glm::vec3 sceneSize);
    glm::vec3 getMovementForward(glm::vec3 playerFront) const;
    void toggleCameraMode();
    void rotateCamera(float deltaYaw,float deltaPitch);
    void focusOnObject(glm::vec3 cameraPosition, glm::vec3 targetPosition);
    void restoreCamera();
    glm::vec3 applyCameraShake(bool horrorMode,float elapsedTime,float frequency,float intensity);
    glm::mat4 getProjectionMatrix(float aspectRatio, glm::vec3 sceneSize) const;
    void resetNavigationCamera(float yaw, float pitch);
    
    

private:
    Camera& camera;
    CameraMode currentMode;
    CameraMode lastPerspective = CameraMode::ThirdPerson;
    bool isFocusing = false;
    float thirdPersonPitch = 0.0f;
    std::optional<Camera> previousCamera;
    std::optional<Camera> firstPersonCamera;
    CameraMode previousMode = CameraMode::ThirdPerson;
};


} 

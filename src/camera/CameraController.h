#pragma once
#include "Camera.h"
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
    void update(glm::vec3 playerPosition,glm::vec3 playerFront,glm::vec3 sceneCenter);
    void toggleCameraMode();
    void rotateCamera(float deltaYaw,float deltaPitch);
    void focusOnObject(glm::vec3 objectPosition);
    void restoreCamera();
    glm::vec3 applyCameraShake(bool horrorMode,float elapsedTime,float frequency,float intensity);

private:
    Camera& camera;
    CameraMode currentMode;
    bool isFocusing = false;
    glm::vec3 previousPosition{0.0f};
    glm::vec3 previousTarget{0.0f};
    CameraMode previousMode = CameraMode::ThirdPerson;
};


} 

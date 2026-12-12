#include "CameraController.h"
#include <cmath>
#include <stdexcept>
#include <algorithm>

namespace stranger_things {


CameraController::CameraController(Camera& camera)
    : camera(camera),
      currentMode(CameraMode::ThirdPerson)
{
} 


void CameraController::setCameraMode(CameraMode mode){
    if (isFocusing || mode == currentMode)
        return;
    else{
        if (currentMode== CameraMode::FirstPerson)
            firstPersonCamera = camera;
        if (mode == CameraMode::FirstPerson &&firstPersonCamera.has_value()) {
            camera = firstPersonCamera.value();
}
    }
    currentMode = mode;
    if (mode == CameraMode::FirstPerson || mode == CameraMode::ThirdPerson)
        lastPerspective = mode;
}

CameraMode CameraController::getCameraMode() const {
    return currentMode;
}

glm::vec3 CameraController::getMovementForward(glm::vec3 playerFront) const {
    switch (currentMode) {
    case CameraMode::Top:
    case CameraMode::Front:
        return {0.0f, 0.0f, -1.0f};
    case CameraMode::Side:
        return {-1.0f, 0.0f, 0.0f};
    default:
        return playerFront;
    }
}

void CameraController::update(glm::vec3 playerPosition, glm::vec3 playerFront,
                              glm::vec3 sceneCenter, glm::vec3 sceneSize) {
    if (isFocusing)
        return;
    switch (currentMode) {
    case CameraMode::FirstPerson:
        camera.updateFirstPerson(playerPosition, 1.7f);
        break;

    case CameraMode::ThirdPerson: {
    float angle = glm::radians(thirdPersonPitch);

    float distance = 3.0f * std::cos(angle);
    float height = 1.8f - 3.0f * std::sin(angle);

    camera.updateThirdPerson(playerPosition, distance, height,1.0f, playerFront); break;}
    
    case CameraMode::Top:
        camera.setTopView(sceneCenter, sceneSize.y * 0.5f + 1.0f);
        break;
    
    case CameraMode::Front:
        camera.setFrontView(sceneCenter, sceneSize.z * 0.5f + 1.0f);
        break;
    
    case CameraMode::Side:
        camera.setSideView(sceneCenter, sceneSize.x * 0.5f + 1.0f);
        break;
    
  
}
}

void CameraController::toggleCameraMode() {
    if (isFocusing)
        return;
    if (currentMode == CameraMode::FirstPerson) {
        setCameraMode(CameraMode::ThirdPerson);
    }
    else if (currentMode == CameraMode::ThirdPerson) {
        setCameraMode(CameraMode::FirstPerson);
    }
    else {
        setCameraMode(lastPerspective);
    }
}

void CameraController::rotateCamera(float deltaYaw, float deltaPitch) {
    if (isFocusing)
        return;

    if (currentMode == CameraMode::FirstPerson) {
        camera.rotate(deltaYaw, deltaPitch);
    }
    else if (currentMode == CameraMode::ThirdPerson) {
        thirdPersonPitch = std::clamp(
            thirdPersonPitch + deltaPitch,
            -45.0f, 10.0f
        );
    }
}

void CameraController::focusOnObject(glm::vec3 cameraPosition, glm::vec3 targetPosition) {
    if (isFocusing)
        return;
    previousCamera = camera;
    previousMode = currentMode;
    isFocusing = true;
    camera.setPosition(cameraPosition);
    camera.lookAtTarget(targetPosition);
}

void CameraController::restoreCamera() {
    if (!isFocusing || !previousCamera.has_value())
        return;

    camera = previousCamera.value();

    isFocusing = false;
    setCameraMode(previousMode);

    previousCamera.reset();
}

glm::vec3 CameraController::applyCameraShake(bool horrorMode,float elapsedTime,float frequency,float intensity){
    if (!horrorMode)
        return glm::vec3(0.0f);

    return camera.calculateShakeOffset(
        elapsedTime, frequency, intensity);
}

glm::mat4 CameraController::getProjectionMatrix(float aspectRatio, glm::vec3 sceneSize) const{
    if (!std::isfinite(aspectRatio) || aspectRatio <= 0.0f) {
    throw std::invalid_argument("Invalid aspect ratio");
}

    if (currentMode == CameraMode::FirstPerson || currentMode == CameraMode::ThirdPerson || isFocusing){
        return camera.getPerspectiveMatrix( 45.0f, aspectRatio, 0.1f, 100.0f);
}

    float width = 1.0f;
    float height = 1.0f;
    switch (currentMode) {
        case CameraMode::Top:
            width = sceneSize.x;
            height = sceneSize.z;
            break;

        case CameraMode::Front:
            width = sceneSize.x;
            height = sceneSize.y;
            break;

        case CameraMode::Side:
            width = sceneSize.z;
            height = sceneSize.y;
            break;

        default:
            break;
}

if (!std::isfinite(width) || !std::isfinite(height) ||width <= 0.0f || height <= 0.0f) {
    throw std::invalid_argument("Invalid scene dimensions");
}    
    
    width *= 1.1f;
    height *= 1.1f;


     return camera.getOrthographicMatrix(-width / 2.0f, width / 2.0f,
                                         -height / 2.0f, height / 2.0f,
                                         0.1f, glm::length(sceneSize) + 2.0f);
}


void CameraController::resetNavigationCamera(float yaw, float pitch) {
    camera.setOrientation(yaw, pitch);
    firstPersonCamera = camera;
    thirdPersonPitch = 0.0f;
}

}

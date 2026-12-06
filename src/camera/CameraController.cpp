#include "CameraController.h"

namespace stranger_things {


CameraController::CameraController(Camera& camera)
    : camera(camera),
      currentMode(CameraMode::ThirdPerson)
{
} 


void CameraController::setCameraMode(CameraMode mode){
    if (isFocusing)
        return;

    currentMode = mode;
}

CameraMode CameraController::getCameraMode() const {
    return currentMode;
}

void CameraController::update(glm::vec3 playerPosition,glm::vec3 playerFront,glm::vec3 sceneCenter){
    if (isFocusing)
        return;
    switch (currentMode) {
    case CameraMode::FirstPerson:
        camera.updateFirstPerson(playerPosition, 1.7f);
        break;

    case CameraMode::ThirdPerson:
        camera.updateThirdPerson(playerPosition, 5.0f, 3.0f, 1.0f, playerFront);
        break;
    
    case CameraMode::Top:
        camera.setTopView(sceneCenter, 15.0f);
        break;
    
    case CameraMode::Front:
        camera.setFrontView(sceneCenter, 15.0f);
        break;
    
    case CameraMode::Side:
        camera.setSideView(sceneCenter, 15.0f);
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
        setCameraMode(CameraMode::ThirdPerson);
    }
}

void CameraController::rotateCamera(float deltaYaw,float deltaPitch){
    if (isFocusing)
        return;
    if (getCameraMode()==CameraMode::FirstPerson){
        camera.rotate(deltaYaw, deltaPitch);
    }
}

void CameraController::focusOnObject(glm::vec3 objectPosition) {
    if (isFocusing)
        return;

    previousPosition = camera.getPosition();
    previousTarget = camera.getTarget();
    previousMode = currentMode;

    isFocusing = true;

    camera.lookAtTarget(objectPosition);
}

void CameraController::restoreCamera() {
    if (!isFocusing)
        return;

    camera.setPosition(previousPosition);
    camera.lookAtTarget(previousTarget);

    isFocusing = false;
    setCameraMode(previousMode);
}

glm::vec3 CameraController::applyCameraShake(bool horrorMode,float elapsedTime,float frequency,float intensity){
    if (!horrorMode)
        return glm::vec3(0.0f);

    return camera.calculateShakeOffset(
        elapsedTime, frequency, intensity);
}

}








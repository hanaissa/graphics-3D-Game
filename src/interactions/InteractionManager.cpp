#include "InteractionManager.h"

namespace stranger_things {

InteractionManager::InteractionManager(CameraController& camera) : camera(camera) {
}

void InteractionManager::setObjects(std::vector<InteractiveObject*> objs) {
    this->objects = objs;
    for (InteractiveObject* a : this->objects) {   
        a->setHorrorMode(this->horrorOn);
    }

}

InteractiveObject* InteractionManager::findNearestInteractable(const Player& p) const {
    InteractiveObject* objs = nullptr;  
    float closest = 0.0f;
    for(InteractiveObject* a : this->objects ){
        if(a->canInteract(p.getPosition(),p.getFront())){
            float d = a->horizontalDistanceTo(p.getPosition());
            if (objs == nullptr || d < closest) {            // NEW: keep the closest one
                objs = a;
                closest = d;
            }
        }
    }
    return objs;
}

bool InteractionManager::tryInteract(const Player& p) {
    if (this->isBusy()){
        return false;
    }
     InteractiveObject* objs = findNearestInteractable(p); 
    if (objs== nullptr){
       
        return false;
    }
    this->active = objs;
     objs->startInteraction();
     this->camera.focusOnObject(objs->getCameraWorldPosition(),objs->getCameraWorldTarget());
     this->state = InteractionState::Playing;
     this->startedThisFrame = true;

    return true;
}

void InteractionManager::update(float dt) {
    this->startedThisFrame = false;
    for(InteractiveObject* a : this->objects){
        a->update(dt);
    }
    if(this->state == InteractionState::Playing && this->active != nullptr && this->active->isInteractionFinished()){
        this->finishInteraction() ;
    }
}

void InteractionManager::finishInteraction() {
    if (!(this->active == nullptr)){
        this->active->resetToInitialState();
        this->active = nullptr;
    }
    this->camera.restoreCamera();
    this->state = InteractionState::Idle;
}

void InteractionManager::cancelInteraction() {
    if (!(this->active == nullptr)){
        this->active->resetToInitialState();
        this->active = nullptr;
    }
    this->camera.restoreCamera();
    this->state = InteractionState::Idle;
}

void InteractionManager::onSceneChanged(std::vector<InteractiveObject*> newObjs) {
    if (this->isBusy()){
    this->cancelInteraction();}
    this->setObjects(newObjs);
}

bool InteractionManager::isBusy() const {
    return this->state != InteractionState::Idle;
}

InteractiveObject* InteractionManager::getActiveObject() const {
    return this->active;
}

void InteractionManager::setHorrorMode(bool on) {
    this->horrorOn = on;
    for (InteractiveObject* a : this->objects) {   
        a->setHorrorMode(this->horrorOn);
    }

}

bool InteractionManager::interactionStartedThisFrame() const {
    return this->startedThisFrame;
}

}
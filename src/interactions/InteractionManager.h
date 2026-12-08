#pragma once

#include <string>
#include <vector>

#include "camera/CameraController.h"
#include "navigation/Player.h"
#include "interactions/InteractiveObject.h"

namespace stranger_things {

enum class InteractionState { Idle, Playing };

class InteractionManager {
public:
    explicit InteractionManager(CameraController& camera);

    void setObjects(std::vector<InteractiveObject*> objs); //list of objects fe el current scene 
    InteractiveObject* findNearestInteractable(const Player& p) const; //uses can interact 
    bool tryInteract(const Player& p); //when e pressed 
    void update(float dt);
    void finishInteraction();
    void cancelInteraction();
    void onSceneChanged(std::vector<InteractiveObject*> newObjs); //when we switch scene to cancel the current interaction

    bool isBusy() const;
    InteractiveObject* getActiveObject() const;
    void setHorrorMode(bool on);
    bool interactionStartedThisFrame() const;

private:
    CameraController& camera;
    std::vector<InteractiveObject*> objects;
    InteractiveObject* active = nullptr;
    InteractionState state = InteractionState::Idle;
    bool horrorOn = false;
    bool startedThisFrame = false;
};

}
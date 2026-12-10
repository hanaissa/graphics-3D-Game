#include "InteractiveObject.h"

#include <set>
#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace stranger_things {

InteractiveObject::InteractiveObject(std::string name, Model3D* model, const Transform& base, const InteractionConfig& config): name(name), model(model), base(base), config(config) {
}

void InteractiveObject::addAnimation(const AnimationSpec& spec) {
    ObjectAnimation an = ObjectAnimation(spec);
    this->animations.push_back(an);

}

bool InteractiveObject::hasMultipleAnimationTypes() const {
    if (this->animations.empty()) {
    return false;
}
    AnimationType first = this->animations[0].getType();
    for (ObjectAnimation a : this->animations){
        if(a.getType() != first){
            return true;
        }
    }
    return false;
}

glm::vec3 InteractiveObject::getCameraWorldPosition() const {
    return glm::vec3(this->base.toMatrix() * glm::vec4(this->config.cameraOffset, 1.0f)); //base.toMatrix() = where the phone is and how it's turned cameraOffset = "1 forward, 1 up, from the phone"
}

glm::vec3 InteractiveObject::getCameraWorldTarget() const {
    return glm::vec3(this->base.toMatrix() * glm::vec4(this->config.targetOffset, 1.0f)); //base.toMatrix() = where the phone is and how it's turned cameraOffset = "1 forward, 1 up, from the phone"
}

void InteractiveObject::setHorrorIdle(const HorrorIdleSpec& spec) {
    this->horror = spec;
}

void InteractiveObject::setModelOffset(glm::vec3 offset) {
    modelOffset = offset;
}

void InteractiveObject::setTransform(const Transform& transform) {
    base = transform;
}

const std::string& InteractiveObject::getName() const {
    return this->name;
}

const InteractionConfig& InteractiveObject::getConfig() const {
    return this->config;
}

glm::vec3 InteractiveObject::getPosition() const {
    return this->base.position;
}


float InteractiveObject::horizontalDistanceTo(const glm::vec3& p) const {
    return glm::length(glm::vec2(p.x - this->base.position.x, p.z - this->base.position.z));
}

bool InteractiveObject::isWithinRange(const glm::vec3& playerPos) const {
    return horizontalDistanceTo(playerPos) <= this->config.range;
}

bool InteractiveObject::isWithinViewAngle(const glm::vec3& playerPos, const glm::vec3& playerFront) const {
     glm::vec3 toObj = this->getPosition() - playerPos;
    toObj.y = 0.0f;
    if (glm::length(toObj) < 0.001f) {   //to not / by 0 
        return true;
    }  

    glm::vec3 front = playerFront;
    front.y = 0.0f;

    toObj = glm::normalize(toObj);
    front = glm::normalize(front);

    return glm::dot(front, toObj) >= std::cos(glm::radians(this->config.maxViewAngleDeg));
}

bool InteractiveObject::canInteract(const glm::vec3& playerPos, const glm::vec3& playerFront) const {
    return !this->interacting && isWithinRange(playerPos) && isWithinViewAngle(playerPos,playerFront);
}

void InteractiveObject::startInteraction() {
    this->interacting = true;
    this->holdTimer = 0.0f;
    for(ObjectAnimation& a : this->animations){
        a.play();
    }
}

void InteractiveObject::update(float dt) {
    if(this->horrorOn){
        this->horrorTime+=dt;
    }
    if(!this->interacting){
        return;
    }
    bool allFinished = true;
    for (ObjectAnimation& a : this->animations){
        a.update(dt);
        if(!a.isFinished()){
            allFinished = false;
        }
    }
    if(allFinished){
        holdTimer +=dt;
    }
}

bool InteractiveObject::isInteractionFinished() const {
    if(!this->interacting){
        return false;
    }
    for (const ObjectAnimation& anim : this->animations) {
        if (!anim.isFinished()) {
            return false;
        }
    }
    return this->holdTimer >= this->config.holdTime;
}

void InteractiveObject::resetToInitialState() {
    for (ObjectAnimation& a : this->animations) {
        a.reset();
    }
    this->holdTimer = 0.0f;
    this->interacting = false;
}

void InteractiveObject::setHorrorMode(bool on) {
    if(!on){
         this->horrorTime = 0.0f;
    }
    this->horrorOn =on;
}

glm::mat4 InteractiveObject::getMeshMatrix(const std::string& meshName) const {
    glm::mat4 m = this->base.toMatrix();

    if (this->horrorOn && (this->horror.part.empty() || meshName.rfind(this->horror.part, 0) == 0)) {
        float angle = this->horror.angleDeg * std::sin(2.0f * glm::pi<float>() * this->horror.speed * this->horrorTime);
        m = glm::translate(m, this->horror.pivot);
        m = glm::rotate(m, glm::radians(angle), glm::normalize(this->horror.axis));
        m = glm::translate(m, -this->horror.pivot);
    }

    for (const ObjectAnimation& anim : this->animations) {
        if (anim.appliesTo(meshName)) {
            m = m * anim.getTransform();
        }
    }
    return m;
}

glm::vec3 InteractiveObject::getMeshTint(const std::string& meshName) const {
    glm::vec3 tint {1.0f};
    for (ObjectAnimation a : this->animations){
        if (a.appliesTo(meshName)) {
        tint *= a.getColorTint();
        }
    }
    return tint; //Because the loop doesn't know which animation is the colour one. It goes through all of them, and multiplying lets the non-colour ones pass through without changing anything. thas why we set it to one white by default 
}

void InteractiveObject::draw(const ShaderProgram& shader, const Model3D::EmissionProvider& emission) const {
    if (this->model == nullptr) {
        return;
    }
    for (const Mesh& mesh : model->meshes) {
        shader.setMat4("model", glm::translate(getMeshMatrix(mesh.name), modelOffset));
        MaterialEmission glow = emission ? emission(mesh.materialName) : MaterialEmission{};
        mesh.Draw(shader, glow, getMeshTint(mesh.name));
    }
}

}

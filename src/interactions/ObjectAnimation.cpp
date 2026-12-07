#include "ObjectAnimation.h"

#include <cmath>
#include <glm/gtc/matrix_transform.hpp>

namespace stranger_things {

ObjectAnimation::ObjectAnimation(const AnimationSpec& spec) : spec(spec) {
}

void ObjectAnimation::play() {
    this->elapsed= 0.0f;
    this->finished = false;
    this->playing = true;
}

void ObjectAnimation::update(float dt) {
    if(!this->isPlaying()){
        return;
    }
    this->elapsed+=dt;
    float end = this->spec.delay+this->spec.duration;

    if(this->elapsed >= end){
        this->playing = false;
        this->elapsed = end;
        this->finished = true;
    }
    
}

void ObjectAnimation::reset() {
    this->elapsed= 0.0f;
    this->finished = false;
    this->playing = false;
}

bool ObjectAnimation::isPlaying() const {
    return this->playing;
}

bool ObjectAnimation::isFinished() const {
    return this->finished;
}

AnimationType ObjectAnimation::getType() const {
    return this->spec.type;
}

bool ObjectAnimation::appliesTo(const std::string& meshName) const {
    return this->spec.part.empty() || meshName.rfind(this->spec.part, 0) == 0; // if empty then we move the whole object else we move only that specefic part 
}

float ObjectAnimation::getProgress() const {
    float t = (this->elapsed - this->spec.delay) / this->spec.duration;
    return glm::clamp(t, 0.0f, 1.0f);
}

float ObjectAnimation::getAmount() const {
    float t = getProgress();                                                               
    if (this->spec.cycles > 0) {    // shaking stuff we will use the progress and make it go up and down make it shake                                                          // NEW: shaking (ringing phone)
        return std::sin(2.0f * glm::pi<float>() * this->spec.cycles * t) * (1.0f - t);    //inc cycles to inc freq 
    }
    if (this->spec.returnToStart) {   // things that after reaching 1 need to gradually go back                                                       // NEW: out and back
        return std::sin(glm::pi<float>() * t);                                   
    }
    return t * t * (3.0f - 2.0f * t);   //smoothstep its a famous curve starts smootley the goes steep then and hooks at 1                                              
}

glm::mat4 ObjectAnimation::getTransform() const {
    float amount = getAmount();
    glm::mat4 m =  {1.0f};
    if (this->spec.type == AnimationType::Rotate){
        m = glm::translate(m,this->spec.pivot);
        m =glm::rotate(m,glm::radians(amount*this->spec.angleDeg),glm::normalize(this->spec.axis));
       m = glm::translate(m,-this->spec.pivot);
    }
    if (this->spec.type == AnimationType::Translate){
        m =glm::translate(m,amount*this->spec.offset);
    }
     if (this->spec.type == AnimationType::Scale){
        m =glm::translate(m,this->spec.pivot);
       m = glm::scale(m, glm::mix(glm::vec3(1.0f), this->spec.targetScale, amount)); // formula fe mix a + t × (b − a) 34an na5od el nos ,glm::mix(a, b, t)
        m =glm::translate(m,-this->spec.pivot);
    }
    return m;

}

glm::vec3 ObjectAnimation::getColorTint() const {
    if (this->spec.type == AnimationType::ColorChange){
        float amount = getAmount();
        return glm::mix(glm::vec3(1.0f), this->spec.targetColor, amount);
    }
    return glm::vec3 {1.0f}; // white is norm 
}

}
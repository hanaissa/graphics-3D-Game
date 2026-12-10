#pragma once


#include <glm/glm.hpp>           
#include "common/Transform.h"    
#include "graphics/Model3D.h" 
#include "lighting/ShaderProgram.h"
   
namespace stranger_things {

class Player {
public:
    Player(glm::vec3 spawnPosition = glm::vec3(0.0f), float spawnYawDeg = -90.0f) ;
    glm::vec3 getPosition() const;
    void setPosition(const glm::vec3& p);

    float getYaw() const;
    void setYaw(float deg);
    void turn(float deltaYawDeg);

    glm::vec3 getFront() const;
    glm::vec3 getRight() const;

    float getMoveSpeed() const;
    float getTurnSpeed() const;
    float getRadius() const;
    float getEyeHeight() const;

    void setModel(Model3D* m, const Transform& correction);
    glm::mat4 getModelMatrix() const;

    void setVisible(bool v);
    bool isVisible() const;

    void draw(const ShaderProgram& shader) const;
    void respawn(const glm::vec3& pos, float yawDeg);


private:
    glm::vec3 position;
    float yawDeg;
    float moveSpeed = 3.0f; // metres per second
    float turnSpeed = 90.0f; // degrees per second
    float radius = 0.3f; // body size for bounds/collision
    float eyeHeight = 1.6f;
    Model3D* model = nullptr; 
    Transform modelCorrection; 
    bool visible = true;
};
};




#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp> 

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace stranger_things {
struct Transform {
    glm::vec3 position{0.0f}; // vec3 means vector with 3 values all initialized to 0 here 
    glm::vec3 rotation{0.0f}; // x = pitch, Rotate up/down, y = yaw, left/right, z = roll,sideways , in degrees
    glm::vec3 scale{1.0f};
    glm::mat4 toMatrix() const{
        glm::mat4 m(1.0f);                                                             
        m = glm::translate(m, position);                                                
        m = glm::rotate(m, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));   
        m = glm::rotate(m, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));   
        m = glm::rotate(m, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));   
        m = glm::scale(m, scale);                                                     
        return m; 
    }
    glm::mat4 getModelMatrix() const { return toMatrix(); } // same thing, name used by Member 1's code
};
}

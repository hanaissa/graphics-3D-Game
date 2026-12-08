#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp> 

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace stranger_things {
struct Transform {
    glm::vec3 position{0.0f}; // vec3 means vector with 3 values all initialized to 0 here 
    glm::vec3 rotationDeg{0.0f}; // x = pitch, Rotate up/down, y = yaw, left/right, z = roll,sideways , in degrees
    glm::vec3 scale{1.0f};
    glm::mat4 toMatrix() const{
        glm::mat4 m(1.0f);                                                             
        m = glm::translate(m, position);                                                
        m = glm::rotate(m, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));   
        m = glm::rotate(m, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));   
        m = glm::rotate(m, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));   
        m = glm::scale(m, scale);                                                     
        return m; 
    }
};
}

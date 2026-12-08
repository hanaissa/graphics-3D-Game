#pragma once
#include <glm/glm.hpp> 


namespace stranger_things {
struct WorldBounds {// the rectangle the player must stay inside 
    float minX = -6.0f;
    float minZ= -5.0f;
    float maxX= 6.0f;
    float maxZ= 5.0f;

    bool contains(const glm::vec3& p, float margin = 0.0f) const{
        bool x = minX+margin <= p.x && p.x <= maxX-margin;
        bool z = minZ+margin <= p.z && p.z <= maxZ-margin;
        return x&&z;
    }

    glm::vec3 clamp(const glm::vec3& p, float margin = 0.0f) const{
        glm::vec3 newP= p; 
        newP.x = glm::clamp(newP.x, minX+margin, maxX-margin);
        newP.z = glm::clamp(newP.z, minZ+margin, maxZ-margin);
        return newP;
    }
    glm::vec3 clampPosition(const glm::vec3& p, float margin = 0.3f) const { // name used by Member 1's code
        return clamp(p, margin);
    }
    glm::vec3 center() const {
        return glm::vec3((minX+maxX)/2, 0.0f, (minZ+maxZ)/2);
    }
    float width() const{
        return maxX-minX;
    
    }
    
    float depth()const{
        return maxZ-minZ;
    }


};
}

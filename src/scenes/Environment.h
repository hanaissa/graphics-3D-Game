#pragma once
#include "../graphics/Mesh.h"
#include "../common/WorldBounds.h"

namespace stranger_things {
class ShaderProgram;

class Environment {
public:
    Environment();
    void draw(const ShaderProgram& shader,const WorldBounds& bounds, bool outdoor,glm::vec3 eye) const;
private:
    
    Mesh cube;
    void drawBox(const ShaderProgram& shader, glm::vec3 position,glm::vec3 size, glm::vec3 color,unsigned int texture = 0) const;
    unsigned int forestTexture;

};
}

#pragma once
#include "Mesh.h"
#include "../engine/FrameTime.h"

namespace stranger_things {
class Scene;
class Environment;
class ShaderProgram;

class Renderer {
public:
    void clear(glm::vec3 color = {0.1f,0.1f,0.15f});
    void draw(Mesh& mesh);
    void draw(const Scene& scene, const ShaderProgram& shader,
              const Environment& environment, const FrameTime& time, bool horror,
              const glm::mat4& view, const glm::mat4& projection, glm::vec3 eye);
};
}

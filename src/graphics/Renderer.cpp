#include "Renderer.h"
#include "../scenes/Scene.h"
#include "../lighting/ShaderProgram.h"

namespace stranger_things {
void Renderer::clear(glm::vec3 color)
{
    glClearColor(color.r, color.g, color.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void Renderer::draw(Mesh& mesh) { mesh.Draw(); }

void Renderer::draw(const Scene& scene, const ShaderProgram& shader,
    const Environment& environment, const FrameTime& time, bool horror,
    const glm::mat4& view, const glm::mat4& projection, glm::vec3 eye)
{
    shader.use();
    shader.setMat4("view", view);
    shader.setMat4("projection", projection);
    scene.draw(shader, environment, time, horror, eye);
}
}

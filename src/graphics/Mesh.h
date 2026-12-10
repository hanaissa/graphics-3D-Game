#pragma once
#include "OpenGL.h"
#include "Texture.h"
#include <glm/glm.hpp>
#include <vector>

namespace stranger_things {
class ShaderProgram;

struct MaterialEmission {
    glm::vec3 color{0.0f};
    float intensity = 0.0f;
};

struct Vertex {
    glm::vec3 Position{0.0f};
    glm::vec3 Normal{0.0f, 1.0f, 0.0f};
    glm::vec2 TexCoords{0.0f};
};

class Mesh {
public:
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture> textures;
    std::string materialName;
    std::string name;
    glm::vec3 diffuseColor{1.0f};
    float shininess = 32.0f;
    unsigned int VAO = 0;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices,
         std::vector<Texture> textures = {});
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;
    void Draw() const;
    void Draw(const ShaderProgram& shader, MaterialEmission emission = {},
              glm::vec3 tint = glm::vec3(1.0f)) const;

private:
    unsigned int VBO = 0, EBO = 0;
    void setupMesh();
    void release();
};
}

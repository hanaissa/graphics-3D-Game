#pragma once
#include "Mesh.h"
#include <assimp/scene.h>
#include <string>
#include <vector>
#include <functional>
#include <string_view>

namespace stranger_things {
class ShaderProgram;

class Model3D {
public:
    std::vector<Mesh> meshes;
    std::vector<Texture> textures_loaded;
    const std::string sourcePath;
    glm::vec3 minBounds{0.0f}, maxBounds{0.0f};

    explicit Model3D(const std::string& path, float importRotationX = 0.0f);
    ~Model3D();
    Model3D(const Model3D&) = delete;
    Model3D& operator=(const Model3D&) = delete;
    using EmissionProvider = std::function<MaterialEmission(std::string_view)>;
    void Draw(const ShaderProgram& shader, const EmissionProvider& emission = {}) const;
    bool splitPart(const std::string& name, glm::vec3 low, glm::vec3 high);

private:
    std::string directory;
    glm::mat3 importRotation{1.0f};
    void loadModel(const std::string& path);
    void processNode(aiNode* node, const aiScene* scene);
    Mesh processMesh(aiMesh* mesh, const aiScene* scene);
    std::vector<Texture> loadMaterialTextures(aiMaterial* material, aiTextureType type,
                                             const std::string& typeName, const aiScene* scene);
};
}

#include "Model3D.h"
#include "../lighting/ShaderProgram.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace stranger_things {

Model3D::Model3D(const std::string& path, float importRotationX) : sourcePath(path)
{
    // Correct source-file axes before measuring bounds and fitting the model.
    importRotation = glm::mat3(glm::rotate(glm::mat4(1.0f),
        glm::radians(importRotationX), glm::vec3(1,0,0)));
    loadModel(path);
}

Model3D::~Model3D()
{
    for (const Texture& texture : textures_loaded)
        glDeleteTextures(1, &texture.id);
}

void Model3D::Draw(const ShaderProgram& shader, const EmissionProvider& emission) const
{
    for (const Mesh& mesh : meshes)
        mesh.Draw(shader, emission ? emission(mesh.materialName) : MaterialEmission{});
}

bool Model3D::splitPart(const std::string& name, glm::vec3 low, glm::vec3 high)
{
    std::vector<Mesh> parts;
    for (Mesh& mesh : meshes) {
        std::vector<unsigned int> selected, remaining;
        for (std::size_t i = 0; i < mesh.indices.size(); i += 3) {
            bool inside = true;
            for (int corner = 0; corner < 3; ++corner) {
                glm::vec3 p = mesh.vertices[mesh.indices[i+corner]].Position;
                inside = inside && p.x >= low.x && p.x <= high.x &&
                                   p.y >= low.y && p.y <= high.y &&
                                   p.z >= low.z && p.z <= high.z;
            }
            auto& destination = inside ? selected : remaining;
            destination.insert(destination.end(), mesh.indices.begin()+i, mesh.indices.begin()+i+3);
        }
        if (selected.empty()) continue;
        Mesh part(mesh.vertices, std::move(selected), mesh.textures);
        part.name = name + "_" + std::to_string(parts.size());
        part.materialName = mesh.materialName;
        part.diffuseColor = mesh.diffuseColor;
        part.shininess = mesh.shininess;
        parts.push_back(std::move(part));

        // Remove the selected triangles from the original mesh so there is no duplicate book.
        mesh.indices = std::move(remaining);
        glBindVertexArray(mesh.VAO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.indices.size()*sizeof(unsigned int),
                     mesh.indices.data(), GL_STATIC_DRAW);
        glBindVertexArray(0);
    }
    bool found = !parts.empty();
    for (Mesh& part : parts) meshes.push_back(std::move(part));
    return found;
}

void Model3D::loadModel(const std::string& path)
{
    Assimp::Importer importer;
    // Bake the imported node transforms before collecting the static meshes.
    const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate |
        aiProcess_FlipUVs | aiProcess_GenSmoothNormals | aiProcess_PreTransformVertices);
    if (!scene || !scene->mRootNode || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE))
        throw std::runtime_error("Cannot load model " + path + ": " + importer.GetErrorString());
    directory = std::filesystem::path(path).parent_path().string();
    minBounds = glm::vec3(std::numeric_limits<float>::max());
    maxBounds = glm::vec3(std::numeric_limits<float>::lowest());
    processNode(scene->mRootNode, scene);
    if (meshes.empty())
        throw std::runtime_error("Model has no meshes: " + path);
    std::cout << "Loaded " << path << " (" << meshes.size() << " meshes, "
              << textures_loaded.size() << " textures)\n";
}

void Model3D::processNode(aiNode* node, const aiScene* scene)
{
    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
        meshes.push_back(processMesh(scene->mMeshes[node->mMeshes[i]], scene));
    for (unsigned int i = 0; i < node->mNumChildren; ++i)
        processNode(node->mChildren[i], scene);
}

Mesh Model3D::processMesh(aiMesh* source, const aiScene* scene)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    for (unsigned int i = 0; i < source->mNumVertices; ++i) {
        Vertex vertex;
        vertex.Position = {source->mVertices[i].x, source->mVertices[i].y, source->mVertices[i].z};
        if (source->HasNormals())
            vertex.Normal = {source->mNormals[i].x, source->mNormals[i].y, source->mNormals[i].z};
        vertex.Position = importRotation * vertex.Position;
        vertex.Normal = importRotation * vertex.Normal;
        if (source->mTextureCoords[0])
            vertex.TexCoords = {source->mTextureCoords[0][i].x, source->mTextureCoords[0][i].y};
        minBounds = glm::min(minBounds, vertex.Position);
        maxBounds = glm::max(maxBounds, vertex.Position);
        vertices.push_back(vertex);
    }
    for (unsigned int i = 0; i < source->mNumFaces; ++i)
        for (unsigned int j = 0; j < source->mFaces[i].mNumIndices; ++j)
            indices.push_back(source->mFaces[i].mIndices[j]);

    std::vector<Texture> textures;
    aiMaterial* material = scene->mMaterials[source->mMaterialIndex];
    textures = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse", scene);
    if (textures.empty())
        textures = loadMaterialTextures(material, aiTextureType_BASE_COLOR, "texture_diffuse", scene);
    auto specular = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular", scene);
    textures.insert(textures.end(), specular.begin(), specular.end());
    Mesh mesh(std::move(vertices), std::move(indices), std::move(textures));
    mesh.name = source->mName.C_Str();
    aiString materialName;
    material->Get(AI_MATKEY_NAME, materialName);
    mesh.materialName = materialName.C_Str();
    aiColor3D color(1.0f, 1.0f, 1.0f);
    material->Get(AI_MATKEY_COLOR_DIFFUSE, color);
    mesh.diffuseColor = {color.r, color.g, color.b};
    material->Get(AI_MATKEY_SHININESS, mesh.shininess);
    mesh.shininess = std::max(1.0f, mesh.shininess);
    return mesh;
}

std::vector<Texture> Model3D::loadMaterialTextures(aiMaterial* material, aiTextureType type,
    const std::string& typeName, const aiScene* scene)
{
    std::vector<Texture> textures;
    for (unsigned int i = 0; i < material->GetTextureCount(type); ++i) {
        aiString name;
        material->GetTexture(type, i, &name);
        std::string path = name.C_Str();
        std::replace(path.begin(), path.end(), '\\', '/');
        unsigned int id = 0;
        for (const Texture& loaded : textures_loaded)
            if (loaded.path == path) { id = loaded.id; break; }
        if (!id) {
            const aiTexture* embedded = scene->GetEmbeddedTexture(name.C_Str());
            if (embedded && embedded->mHeight == 0) {
                id = TextureFromMemory(reinterpret_cast<const unsigned char*>(embedded->pcData),
                                       static_cast<int>(embedded->mWidth));
            } else if (embedded) {
                std::vector<unsigned char> pixels(embedded->mWidth * embedded->mHeight * 4);
                for (unsigned int p = 0; p < embedded->mWidth * embedded->mHeight; ++p) {
                    pixels[p*4] = embedded->pcData[p].r;
                    pixels[p*4+1] = embedded->pcData[p].g;
                    pixels[p*4+2] = embedded->pcData[p].b;
                    pixels[p*4+3] = embedded->pcData[p].a;
                }
                id = TextureFromPixels(pixels.data(), embedded->mWidth, embedded->mHeight);
            } else {
                id = TextureFromFile((std::filesystem::path(directory) / path).string());
            }
            if (id)
                textures_loaded.push_back({id, typeName, path});
        }
        if (id)
            textures.push_back({id, typeName, path});
    }
    return textures;
}
}

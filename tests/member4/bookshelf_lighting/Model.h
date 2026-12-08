#pragma once
#include "lighting/ShaderProgram.h"
#include <glad/glad.h>
#include <iostream>
#include <stdexcept>
#include <windows.h>
#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#include <filesystem>
#include <memory>
#include <map>
#include <vector>
#include <cstring>
#include <cstddef>

// Same Assimp C-ABI bridge as the existing Member 3 viewer, so an x64 GCC
// executable can use the course's MSVC-built DLL without a C++ ABI mismatch.
template<class T> T assimpSymbol(HMODULE dll,const char* name){
    auto address=GetProcAddress(dll,name);T result;
    static_assert(sizeof(result)==sizeof(address));std::memcpy(&result,&address,sizeof(result));
    if(!result)throw std::runtime_error(std::string("Assimp symbol missing: ")+name);
    return result;
}
struct Vertex{glm::vec3 Position,Normal;glm::vec2 TexCoords;};
struct Mesh{
    GLuint VAO=0,VBO=0,EBO=0,diffuse=0,specular=0;
    GLsizei count=0;
    glm::vec3 color{1};float shininess=24;
    std::string materialName;
    glm::vec3 emissionColor{0};
    float emissionIntensity = 0;
    void Draw(const stranger_things::ShaderProgram& shader)const{
        // Set both samplers and flags EVERY draw, even if a prior mesh had maps.
        shader.setInt("material.texture_diffuse1",0);
        shader.setInt("material.texture_specular1",1);
        shader.setBool("hasDiffuseMap",diffuse!=0);
        shader.setBool("hasSpecularMap",specular!=0);
        shader.setVec3("material.diffuseColor",color);
        shader.setFloat("material.shininess",shininess);
        shader.setVec3("material.emissionColor", emissionColor);
        shader.setFloat("material.emissionIntensity", emissionIntensity);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,diffuse);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,specular);
        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(VAO);glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);
    }
};
class Model{
    std::map<std::string,GLuint> textureCache;
    GLuint TextureFromFile(const std::filesystem::path& path){
        auto key=path.lexically_normal().string();auto found=textureCache.find(key);
        if(found!=textureCache.end())return found->second;
        int width=0,height=0,channels=0;
        auto* data=stbi_load(key.c_str(),&width,&height,&channels,4);
        if(!data)throw std::runtime_error("Texture failed: "+key+" / "+stbi_failure_reason());
        GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
        stbi_image_free(data);glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        std::cout<<"Texture loaded: "<<key<<" "<<width<<"x"<<height<<'\n';
        textureCache[key]=id;return id;
    }
public:
    std::vector<Mesh> meshes;
    explicit Model(const std::filesystem::path& path){
        HMODULE dll=LoadLibraryA(ASSIMP_DLL);
        if(!dll)throw std::runtime_error("Assimp DLL load failed (Windows error "+std::to_string(GetLastError())+"): " ASSIMP_DLL);
        try{
            auto import=assimpSymbol<decltype(&aiImportFile)>(dll,"aiImportFile");
            auto release=assimpSymbol<decltype(&aiReleaseImport)>(dll,"aiReleaseImport");
            auto getTexture=assimpSymbol<decltype(&aiGetMaterialTexture)>(dll,"aiGetMaterialTexture");
            auto getColor=assimpSymbol<decltype(&aiGetMaterialColor)>(dll,"aiGetMaterialColor");
            auto getString=assimpSymbol<decltype(&aiGetMaterialString)>(dll,"aiGetMaterialString");
            auto error=assimpSymbol<decltype(&aiGetErrorString)>(dll,"aiGetErrorString");
            // Lab import flags + static node pretransform, as in Member 3's viewer.
            // The shader still applies the instance model matrix exactly once.
            const aiScene* raw=import(path.string().c_str(),aiProcess_Triangulate|aiProcess_FlipUVs|aiProcess_GenNormals|aiProcess_PreTransformVertices|aiProcess_ValidateDataStructure);
            if(!raw)throw std::runtime_error(std::string("Assimp import: ")+error());
            {
                std::unique_ptr<const aiScene,decltype(release)> scene(raw,release);
                size_t triangles=0,textured=0;
                for(unsigned j=0;j<scene->mNumMeshes;j++){
                    auto* source=scene->mMeshes[j];Mesh mesh;
                    auto* material=scene->mMaterials[source->mMaterialIndex];
                    aiString name;
                    if (getString(material, AI_MATKEY_NAME, &name) == AI_SUCCESS) mesh.materialName = name.C_Str();
                    aiColor4D color(1,1,1,1);getColor(material,AI_MATKEY_COLOR_DIFFUSE,&color);
                    mesh.color={color.r,color.g,color.b};
                    aiString texture;
                    if(getTexture(material,aiTextureType_DIFFUSE,0,&texture,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr)==AI_SUCCESS){mesh.diffuse=TextureFromFile(path.parent_path()/texture.C_Str());textured++;}
                    if(getTexture(material,aiTextureType_SPECULAR,0,&texture,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr)==AI_SUCCESS)mesh.specular=TextureFromFile(path.parent_path()/texture.C_Str());
                    std::vector<Vertex> vertices;std::vector<unsigned> indices;
                    if(!source->HasNormals()||!source->HasTextureCoords(0))throw std::runtime_error("Model requires normals and UVs.");
                    for(unsigned i=0;i<source->mNumVertices;i++){
                        auto v=source->mVertices[i],n=source->mNormals[i],uv=source->mTextureCoords[0][i];
                        vertices.push_back({{v.x,v.y,v.z},{n.x,n.y,n.z},{uv.x,uv.y}});
                    }
                    for(unsigned i=0;i<source->mNumFaces;i++)for(unsigned k=0;k<source->mFaces[i].mNumIndices;k++)indices.push_back(source->mFaces[i].mIndices[k]);
                    mesh.count=static_cast<GLsizei>(indices.size());triangles+=indices.size()/3;
                    glGenVertexArrays(1,&mesh.VAO);glBindVertexArray(mesh.VAO);
                    glGenBuffers(1,&mesh.VBO);glBindBuffer(GL_ARRAY_BUFFER,mesh.VBO);
                    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STATIC_DRAW);
                    glGenBuffers(1,&mesh.EBO);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,mesh.EBO);
                    glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(unsigned),indices.data(),GL_STATIC_DRAW);
                    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,Position));
                    glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,Normal));
                    glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsetof(Vertex,TexCoords));
                    meshes.push_back(mesh);
                }
                std::cout<<"Assimp OBJ/MTL import: "<<path.string()<<" meshes="<<meshes.size()<<" triangles="<<triangles<<" diffuse meshes="<<textured<<'\n';
                if(meshes.empty()||!textured)throw std::runtime_error("No imported textured geometry.");
            }
        }catch(...){FreeLibrary(dll);throw;}
        FreeLibrary(dll);
    }
    ~Model(){
        for(auto& mesh:meshes){glDeleteVertexArrays(1,&mesh.VAO);glDeleteBuffers(1,&mesh.VBO);glDeleteBuffers(1,&mesh.EBO);}
        for(auto& entry:textureCache)glDeleteTextures(1,&entry.second);
    }
    Model(const Model&)=delete;
    Model& operator=(const Model&)=delete;
    std::string materialName;
    glm::vec3 emissionColor{0};
    float emissionIntensity = 0;
    void Draw(const stranger_things::ShaderProgram& shader)const{for(const auto& mesh:meshes)mesh.Draw(shader);glBindVertexArray(0);}
};

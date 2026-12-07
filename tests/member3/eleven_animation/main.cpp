// Standalone CPU-skinning experiment. No production engine files are modified.
#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <assimp/Importer.hpp>
#include <assimp/config.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>
#include "graphics/Texture.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
glm::mat4 matrix(const aiMatrix4x4& m) {
    return glm::transpose(glm::make_mat4(&m.a1));
}
glm::vec3 vector(const aiVector3D& v) { return {v.x,v.y,v.z}; }
struct Clip {
    Assimp::Importer importer; // Owns the scene and all animation pointers.
    const aiScene* scene;
    std::unordered_map<std::string,const aiNodeAnim*> channels;
    explicit Clip(const char* file) {
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);
        scene = importer.ReadFile(std::string(ASSET_ROOT)+"/animations/"+file,
            aiProcess_Triangulate | aiProcess_GenSmoothNormals | aiProcess_FlipUVs);
        if (!scene) throw std::runtime_error(importer.GetErrorString());
        check(scene->mNumAnimations>0,"No animation in FBX");
        for (unsigned i=0;i<scene->mAnimations[0]->mNumChannels;++i) {
            auto channel=scene->mAnimations[0]->mChannels[i];
            channels[channel->mNodeName.C_Str()]=channel;
        }
    }
    double ticks(double seconds, bool loop) const {
        const auto a=scene->mAnimations[0];
        const double t=seconds*(a->mTicksPerSecond>0 ? a->mTicksPerSecond : 30.0);
        return loop ? std::fmod(t,std::max(a->mDuration,0.001)) : std::min(t,a->mDuration);
    }
};
template<class Key, class Value, class Interpolate>
Value sample(const Key* keys, unsigned count, double t, Value fallback, Interpolate interpolate) {
    if (!count) return fallback;
    if (count==1 || t<=keys[0].mTime) return keys[0].mValue;
    for (unsigned i=1;i<count;++i) if(t<keys[i].mTime) {
        const double span=keys[i].mTime-keys[i-1].mTime;
        return interpolate(keys[i-1].mValue,keys[i].mValue,
                           static_cast<float>(span>0 ? (t-keys[i-1].mTime)/span : 0));
    }
    return keys[count-1].mValue;
}
aiVector3D lerp(aiVector3D a,aiVector3D b,float t) { return a+(b-a)*t; }
aiQuaternion slerp(aiQuaternion a,aiQuaternion b,float t) {
    aiQuaternion q; aiQuaternion::Interpolate(q,a,b,t); return q.Normalize();
}
using Pose=std::unordered_map<std::string,glm::mat4>;
void evaluate(aiNode* node,const Clip& clip,double time,const glm::mat4& parent,
              const glm::mat4& inverseRoot,bool telekinesis,Pose& pose) {
    const std::string name=node->mName.C_Str();
    aiVector3D scale,position; aiQuaternion rotation;
    node->mTransformation.Decompose(scale,rotation,position);
    const auto found=clip.channels.find(name);
    if(found!=clip.channels.end()) {
        const auto c=found->second;
        scale=sample(c->mScalingKeys,c->mNumScalingKeys,time,scale,lerp);
        position=sample(c->mPositionKeys,c->mNumPositionKeys,time,position,lerp);
        rotation=sample(c->mRotationKeys,c->mNumRotationKeys,time,rotation,slerp);
    }
    // Keep locomotion in-place; WASD is responsible for world movement.
    if(name=="mixamorig:Hips") {
        const auto bind=node->mTransformation;
        position.x=bind.a4; position.z=bind.c4;
    }
    glm::mat4 local=glm::translate(glm::mat4(1),vector(position)) *
        glm::mat4_cast(glm::quat(rotation.w,rotation.x,rotation.y,rotation.z)) *
        glm::scale(glm::mat4(1),vector(scale));
    glm::mat4 global=parent*local;
    // Procedural power pose, NOT a telekinesis animation supplied by the asset.
    if(telekinesis && (name=="mixamorig:RightArm" || name=="mixamorig:RightForeArm")) {
        const char* childName=name=="mixamorig:RightArm" ? "mixamorig:RightForeArm" : "mixamorig:RightHand";
        const auto child=node->FindNode(aiString(childName));
        if(child) {
            const auto cm=child->mTransformation;
            glm::vec3 direction=glm::mat3(global)*glm::vec3(cm.a4,cm.b4,cm.c4);
            if(glm::length(direction)>0.001f) {
                glm::quat aim=glm::rotation(glm::normalize(direction),glm::normalize(glm::vec3(0,0.15f,1)));
                const glm::vec3 pivot=glm::vec3(global[3]);
                global=glm::translate(glm::mat4(1),pivot)*glm::mat4_cast(aim)*
                    glm::translate(glm::mat4(1),-pivot)*global;
            }
        }
    }
    pose[name]=inverseRoot*global;
    for(unsigned i=0;i<node->mNumChildren;++i)
        evaluate(node->mChildren[i],clip,time,global,inverseRoot,telekinesis,pose);
}
struct Vertex { glm::vec3 position,normal; glm::vec2 uv; };
struct Part {
    aiMesh* source;
    std::vector<Vertex> vertices;
    GLuint vao=0,vbo=0,ebo=0,texture=0;
    explicit Part(aiMesh* mesh,const aiScene* scene):source(mesh),vertices(mesh->mNumVertices) {
        std::vector<unsigned> indices;
        for(unsigned f=0;f<mesh->mNumFaces;++f)
            for(unsigned j=0;j<mesh->mFaces[f].mNumIndices;++j) indices.push_back(mesh->mFaces[f].mIndices[j]);
        count=static_cast<GLsizei>(indices.size());
        aiString path;scene->mMaterials[mesh->mMaterialIndex]->GetTexture(aiTextureType_DIFFUSE,0,&path);
        const aiTexture* image=scene->GetEmbeddedTexture(path.C_Str());
        if(image && image->mHeight==0)
            texture=stranger_things::TextureFromMemory(reinterpret_cast<const unsigned char*>(image->pcData),image->mWidth);
        check(texture!=0,"Missing embedded diffuse texture");
        glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glGenBuffers(1,&ebo);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),nullptr,GL_DYNAMIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,indices.size()*sizeof(unsigned),indices.data(),GL_STATIC_DRAW);
        for(unsigned i=0;i<3;++i)glEnableVertexAttribArray(i);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,position)));
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,normal)));
        glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,uv)));
    }
    GLsizei count=0;
    ~Part(){glDeleteVertexArrays(1,&vao);glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ebo);glDeleteTextures(1,&texture);}
    void skin(const Pose& pose) {
        std::vector<float> sums(vertices.size(),0);
        for(unsigned i=0;i<source->mNumVertices;++i) {
            vertices[i]={glm::vec3(0),glm::vec3(0),source->mTextureCoords[0] ?
                glm::vec2(source->mTextureCoords[0][i].x,source->mTextureCoords[0][i].y) : glm::vec2(0)};
        }
        for(unsigned b=0;b<source->mNumBones;++b) {
            const auto bone=source->mBones[b];
            const auto found=pose.find(bone->mName.C_Str());
            check(found!=pose.end(),"Bone missing from pose hierarchy");
            const glm::mat4 skin=found->second*matrix(bone->mOffsetMatrix);
            const glm::mat3 normals=glm::transpose(glm::inverse(glm::mat3(skin)));
            for(unsigned w=0;w<bone->mNumWeights;++w) {
                auto weight=bone->mWeights[w]; auto& v=vertices[weight.mVertexId];
                v.position+=weight.mWeight*glm::vec3(skin*glm::vec4(vector(source->mVertices[weight.mVertexId]),1));
                v.normal+=weight.mWeight*(normals*vector(source->mNormals[weight.mVertexId]));
                sums[weight.mVertexId]+=weight.mWeight;
            }
        }
        for(unsigned i=0;i<vertices.size();++i) {
            check(sums[i]>0.0001f,"Unweighted FBX vertex");
            vertices[i].position/=sums[i];
            vertices[i].normal=glm::normalize(vertices[i].normal);
            check(std::isfinite(vertices[i].position.x)&&std::isfinite(vertices[i].position.y)&&
                  std::isfinite(vertices[i].position.z),"Nonfinite skinning result");
        }
        glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferSubData(GL_ARRAY_BUFFER,0,vertices.size()*sizeof(Vertex),vertices.data());
    }
    void draw()const {glBindTexture(GL_TEXTURE_2D,texture);glBindVertexArray(vao);glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);}
};
GLuint program() {
    const char* vertex=R"(#version 330 core
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec2 uv;
uniform mat4 model,view,projection; out vec3 normal; out vec2 tex;
void main(){normal=mat3(transpose(inverse(model)))*n;tex=uv;gl_Position=projection*view*model*vec4(p,1);})";
    const char* fragment=R"(#version 330 core
in vec3 normal;in vec2 tex;out vec4 color;uniform sampler2D diffuse;
void main(){vec4 c=texture(diffuse,tex);if(c.a<0.3)discard;
float l=0.45+0.55*max(dot(normalize(normal),normalize(vec3(1,2,3))),0);color=vec4(c.rgb*l,1);})";
    GLuint result=glCreateProgram();
    for(auto stage:std::array<std::pair<GLenum,const char*>,2>{{{GL_VERTEX_SHADER,vertex},{GL_FRAGMENT_SHADER,fragment}}}) {
        GLuint s=glCreateShader(stage.first);glShaderSource(s,1,&stage.second,nullptr);glCompileShader(s);
        GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);check(ok,"Demo shader compilation failed");
        glAttachShader(result,s);glDeleteShader(s);
    }
    glLinkProgram(result);GLint ok;glGetProgramiv(result,GL_LINK_STATUS,&ok);check(ok,"Demo shader link failed");return result;
}
void screenshot(const std::string& name,int w,int h) {
    std::vector<unsigned char> pixels(w*h*4);glReadPixels(0,0,w,h,GL_BGRA,GL_UNSIGNED_BYTE,pixels.data());
    std::array<unsigned char,54> header{};header[0]='B';header[1]='M';
    auto put=[&](int offset,unsigned value){for(int b=0;b<4;++b)header[offset+b]=(value>>(b*8))&255;};
    put(2,54+pixels.size());put(10,54);put(14,40);put(18,w);put(22,h);header[26]=1;header[28]=32;
    std::ofstream file(name,std::ios::binary);file.write(reinterpret_cast<char*>(header.data()),header.size());
    file.write(reinterpret_cast<char*>(pixels.data()),pixels.size());check(file.good(),"Screenshot write failed");
}
int run(bool smoke) {
    Clip idle("Idle.fbx"),walk("Female Start Walking.fbx"),running("Running.fbx");
    // These FBXs carry their own compatible skinned character. The original GLB
    // uses different joint names; no unverified cross-rig retargeting is done here.
    for(auto clip:{&walk,&running})for(auto& entry:clip->channels)
        check(idle.scene->mRootNode->FindNode(aiString(entry.first.c_str())),"Clip incompatible with FBX rig");
    std::vector<std::unique_ptr<Part>> parts;
    for(unsigned i=0;i<idle.scene->mNumMeshes;++i)parts.push_back(std::make_unique<Part>(idle.scene->mMeshes[i],idle.scene));
    auto inverseRoot=glm::inverse(matrix(idle.scene->mRootNode->mTransformation));
    Pose initial;evaluate(idle.scene->mRootNode,idle,0,glm::mat4(1),inverseRoot,false,initial);
    glm::vec3 lo(std::numeric_limits<float>::max()),hi(std::numeric_limits<float>::lowest());
    for(auto& part:parts){part->skin(initial);for(auto& v:part->vertices){lo=glm::min(lo,v.position);hi=glm::max(hi,v.position);}}
    check(hi.y-lo.y>0.001f,"Invalid character bounds");
    const float fit=1.7f/(hi.y-lo.y);
    const glm::mat4 normalization=glm::scale(glm::mat4(1),glm::vec3(fit))*
        glm::translate(glm::mat4(1),glm::vec3(-(lo.x+hi.x)/2,-lo.y,-(lo.z+hi.z)/2));
    GLuint shader=program();glUseProgram(shader);glEnable(GL_DEPTH_TEST);
    glUniform1i(glGetUniformLocation(shader,"diffuse"),0);
    glUniformMatrix4fv(glGetUniformLocation(shader,"view"),1,GL_FALSE,glm::value_ptr(
        glm::lookAt(glm::vec3(0,1.05f,3.5f),glm::vec3(0,0.85f,0),glm::vec3(0,1,0))));
    int state=0,selectedState=0,lastState=-1,frame=0;double clock=0,last=glfwGetTime();glm::vec3 position(0);
    glm::vec3 previousSample(0);std::array<double,4> movement{};int previousState=-1;
    float facing=0;
    const double renderStart=glfwGetTime();
    while(!glfwWindowShouldClose(glfwGetCurrentContext())) {
        auto window=glfwGetCurrentContext();glfwPollEvents();double now=glfwGetTime();
        float dt=smoke ? 1.f/30 : static_cast<float>(std::min(now-last,0.05));last=now;
        if(glfwGetKey(window,GLFW_KEY_ESCAPE))break;
        for(int k=0;k<4;++k)if(glfwGetKey(window,GLFW_KEY_1+k))selectedState=k;
        int requested=selectedState;
        glm::vec3 direction(0);
        direction.x=float(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS)-float(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS);
        direction.z=float(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS)-float(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS);
        bool moving=glm::length(direction)>0;
        if(moving){direction=glm::normalize(direction);position+=direction*dt;
            facing=std::atan2(direction.x,direction.z);requested=1;}
        if(glfwGetKey(window,GLFW_KEY_SPACE)==GLFW_PRESS)requested=2;
        if(smoke)requested=frame/30;
        state=requested;
        if(state!=lastState){clock=0;lastState=state;
            const char* names[]={"Idle (FBX)","Walk start (FBX, holds final pose)","Telekinesis (procedural)","Running (FBX)"};
            std::string title=std::string("Eleven | ")+names[state]+" | 1 Idle  2 Walk  3 Power  4 Run | WASD move | Esc exit";
            glfwSetWindowTitle(window,title.c_str());std::cout<<title<<"\n";}
        clock+=dt;
        const Clip& clip=state==1 ? walk : state==3 ? running : idle;
        Pose pose;evaluate(idle.scene->mRootNode,clip,clip.ticks(clock,state!=1),glm::mat4(1),inverseRoot,state==2,pose);
        for(auto& part:parts)part->skin(pose);
        const auto sampleVertex=parts.back()->vertices[0].position;
        if(state==previousState)movement[state]+=glm::length(sampleVertex-previousSample);
        previousSample=sampleVertex;previousState=state;
        int w,h;glfwGetFramebufferSize(window,&w,&h);
        if(w>0&&h>0){
            glViewport(0,0,w,h);glClearColor(0.055f,0.065f,0.09f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            const glm::mat4 projection=glm::perspective(glm::radians(40.f),float(w)/h,0.01f,100.f);
            const glm::mat4 model=glm::translate(glm::mat4(1),position)*
                glm::rotate(glm::mat4(1),facing,glm::vec3(0,1,0))*normalization;
            glUniformMatrix4fv(glGetUniformLocation(shader,"model"),1,GL_FALSE,glm::value_ptr(model));
            glUniformMatrix4fv(glGetUniformLocation(shader,"projection"),1,GL_FALSE,glm::value_ptr(projection));
            for(auto& part:parts)part->draw();
            if(smoke && frame%30==29)screenshot("state_"+std::to_string(state)+".bmp",w,h);
            check(glGetError()==GL_NO_ERROR,"OpenGL error in animation demo");glfwSwapBuffers(window);
        }
        ++frame;if(smoke&&frame==120)break;
    }
    if(smoke){for(int i=0;i<4;++i){check(movement[i]>0.001,"State did not produce skeletal motion");
        std::cout<<"PASS state "<<i<<" skeletal displacement="<<movement[i]<<"\n";}
        check(walk.ticks(100000,false)==walk.scene->mAnimations[0]->mDuration,"Walk start failed to clamp");
        std::cout<<"PASS 120 frames, four states, finite skinned vertices, OpenGL rendering\n";
        std::cout<<"Rendering: "<<frame/(glfwGetTime()-renderStart)<<" FPS (including smoke captures)\n";}
    glDeleteProgram(shader);return 0;
}
int main(int argc,char** argv) {
    const bool smoke=argc>1&&std::string(argv[1])=="--smoke";
    if(!glfwInit())return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_VISIBLE,smoke?GLFW_FALSE:GLFW_TRUE);
    GLFWwindow* window=glfwCreateWindow(900,700,"Eleven animation",nullptr,nullptr);
    if(!window){glfwTerminate();return 1;}
    glfwMakeContextCurrent(window);glfwSwapInterval(smoke?0:1);
    int result=1;
    try {check(gladLoadGL((GLADloadfunc)glfwGetProcAddress)!=0,"OpenGL loader failed");result=run(smoke);}
    catch(const std::exception& e){std::cerr<<e.what()<<"\n";}
    glfwDestroyWindow(window);glfwTerminate();return result;
}

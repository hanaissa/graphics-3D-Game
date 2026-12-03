#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <windows.h>
#include <assimp/cimport.h>
#include <assimp/scene.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../vendor/glfw/deps/stb_image_write.h"
#pragma GCC diagnostic pop
#include <cstring>
#include <filesystem>
#include <map>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "../../../src/camera/Camera.h"
#include <vector>
#include <fstream>
#include <iostream>
#include <chrono>
#include <cmath>
#include <stdexcept>
// Use the C ABI of the existing MSVC Assimp DLL from the GCC viewer.
template<class T> T symbol(HMODULE dll,const char* name){
    auto proc=GetProcAddress(dll,name);
    T fn;
    static_assert(sizeof(fn)==sizeof(proc));
    std::memcpy(&fn,&proc,sizeof(fn));
    return fn;
}
struct V {
    glm::vec3 p,n;
    glm::vec2 uv;
}
;
struct Mesh {
    GLuint vao,vbo,ebo;
    GLsizei count;
}
;
std::ofstream logFile(OUTPUT_DIR "/run.log");
void check(const char* s){
    GLenum e;
    while((e=glGetError())!=GL_NO_ERROR){
        logFile<<"GL ERROR "<<s<<" "<<e<<std::endl;
        throw std::runtime_error("OpenGL error");
    }
}
GLuint shader(GLenum type,const char* src){
    GLuint s=glCreateShader(type);
    glShaderSource(s,1,&src,nullptr);
    glCompileShader(s);
    int ok;
    glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char b[4096];
        glGetShaderInfoLog(s,4096,nullptr,b);
        throw std::runtime_error(b);
    }
    return s;
}
const char* vs=R"(#version 330 core
layout(location=0) in vec3 p;layout(location=1) in vec3 n;layout(location=2) in vec2 uv;
uniform mat4 vp;out vec3 P;out vec3 N;out vec2 U;
void main(){P=p;N=n;U=uv;gl_Position=vp*vec4(p,1);})";
const char* fs=R"(#version 330 core
in vec3 P;in vec3 N;in vec2 U;out vec4 color;
uniform vec3 kd;uniform vec3 ks;uniform float shininess;uniform sampler2D fabric;uniform sampler2D threads;uniform vec3 eye;uniform int ground;uniform int horror;uniform int normalOn;
void main(){vec3 n=normalize(N);vec3 base;
if(ground==1){vec2 q=abs(fract(P.xz*2+.5)-.5)/max(fwidth(P.xz*2),vec2(.001));float line=1-min(min(q.x,q.y),1);base=kd;}
else {base=texture(fabric,U).rgb;
if(normalOn==1){vec3 dp1=dFdx(P),dp2=dFdy(P);vec2 du1=dFdx(U),du2=dFdy(U);float det=du1.x*du2.y-du1.y*du2.x;
if(abs(det)>1e-9){vec3 t=normalize((dp1*du2.y-dp2*du1.y)/det);t=normalize(t-n*dot(n,t));vec3 b=normalize(cross(n,t))*sign(det);vec3 m=texture(threads,U).xyz*2-1;n=normalize(mat3(t,b,n)*m);}}}
vec3 l=normalize(vec3(-2,4,3)-P);vec3 v=normalize(eye-P);float diff=max(dot(n,l),0);float spec=pow(max(dot(n,normalize(l+v)),0),max(shininess,1.0));
vec3 lit=base*(.52+.65*diff)+ks*spec;
if(horror==1){vec3 r=normalize(vec3(2,1,-2)-P);lit=base*(vec3(.025,.045,.075)+vec3(.12,.22,.36)*diff+vec3(.4,.055,.025)*max(dot(n,r),0)) + ks*spec*.12;}
color=vec4(pow(max(lit,vec3(0)),vec3(1/2.2)),1);})";
Mesh upload(const std::vector<V>& v,const std::vector<unsigned>& ix){
    Mesh m{
    }
    ;
    m.count=ix.size();
    glGenVertexArrays(1,&m.vao);
    glBindVertexArray(m.vao);
    glGenBuffers(1,&m.vbo);
    glBindBuffer(GL_ARRAY_BUFFER,m.vbo);
    glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(V),v.data(),GL_STATIC_DRAW);
    glGenBuffers(1,&m.ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,m.ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,ix.size()*4,ix.data(),GL_STATIC_DRAW);
    for(int i=0;i<3;i++){
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,i==2?2:3,GL_FLOAT,GL_FALSE,sizeof(V),(void*)(i==0?0:i==1?sizeof(glm::vec3):2*sizeof(glm::vec3)));
    }
    return m;
}
GLuint texture(const char* name,bool srgb){
    int w,h,c;
    std::string path=name;
    unsigned char* p=stbi_load(path.c_str(),&w,&h,&c,4);
    if(!p)throw std::runtime_error("Texture load failed: "+path);
    logFile<<name<<" "<<w<<"x"<<h<<" channels="<<c<<std::endl;
    GLuint t;
    glGenTextures(1,&t);
    glBindTexture(GL_TEXTURE_2D,t);
    glTexImage2D(GL_TEXTURE_2D,0,srgb?GL_SRGB8_ALPHA8:GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);
    stbi_image_free(p);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    return t;
}

struct Part { Mesh mesh; GLuint diffuse; glm::vec3 color; };
std::vector<Part> parts;
std::map<std::string,GLuint> textures;
GLuint loadTexture(const std::filesystem::path& path) {
    auto name=path.lexically_normal().string();
    auto found=textures.find(name);if(found!=textures.end())return found->second;
    return textures[name]=texture(name.c_str(),true);
}
void addBox(glm::vec3 center,glm::vec3 size,glm::vec3 color,GLuint tex=0) {
    std::vector<V> v;std::vector<unsigned> ix;
    const glm::vec3 ns[]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    for(auto n:ns){
        glm::vec3 u=std::abs(n.y)>.5f?glm::vec3(1,0,0):glm::normalize(glm::cross(glm::vec3(0,1,0),n));
        auto w=glm::cross(n,u);unsigned start=v.size();
        for(auto uv:std::vector<glm::vec2>{{0,0},{1,0},{1,1},{0,1}}){
            auto p=center+size*(n*.5f+u*(uv.x-.5f)+w*(uv.y-.5f));v.push_back({p,n,{uv.x,1-uv.y}});
        }
        for(unsigned i:{0u,1u,2u,0u,2u,3u})ix.push_back(start+i);
    }
    parts.push_back({upload(v,ix),tex,color});
}
float az=25,el=48,dist=10.5f;int viewMode=0;bool dark=false;
void key(GLFWwindow* w,int k,int,int action,int){
    if(action!=GLFW_PRESS&&action!=GLFW_REPEAT)return;
    if(k==GLFW_KEY_ESCAPE)glfwSetWindowShouldClose(w,1);
    if(k==GLFW_KEY_1)viewMode=0;
    if(k==GLFW_KEY_2)viewMode=1;
    if(k==GLFW_KEY_3)viewMode=2;
    if(k==GLFW_KEY_R){az=25;el=48;dist=10.5f;viewMode=0;}
    if(k==GLFW_KEY_H&&action==GLFW_PRESS)dark=!dark;
    if(k==GLFW_KEY_LEFT)az-=5;
    if(k==GLFW_KEY_RIGHT)az+=5;
    if(k==GLFW_KEY_UP)el=glm::min(el+5,85.f);
    if(k==GLFW_KEY_DOWN)el=glm::max(el-5,8.f);
}
void scroll(GLFWwindow*,double,double y){dist=glm::clamp(dist-float(y)*.5f,4.f,18.f);}
void capture(const char* name,int w,int h){
    std::vector<unsigned char> pixels(w*h*3),flip(pixels.size());glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    for(int y=0;y<h;y++)std::memcpy(flip.data()+y*w*3,pixels.data()+(h-y-1)*w*3,w*3);
    auto path=std::string(OUTPUT_DIR)+"/screenshots/"+name+".png";
    if(!stbi_write_png(path.c_str(),w,h,3,flip.data(),w*3))throw std::runtime_error("Capture failed");
}
int main(int argc,char** argv){try{
    bool audit=argc>1&&std::string(argv[1])=="--audit";
    std::filesystem::create_directories(OUTPUT_DIR "/screenshots");
    if(!glfwInit())throw std::runtime_error("GLFW init failed");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    auto win=glfwCreateWindow(1200,1000,"Member 3 living room | 1 orbit | 2 top plan | 3 player | arrows orbit | scroll zoom | H horror | R reset | Esc",nullptr,nullptr);
    if(!win)throw std::runtime_error("Window failed");
    glfwMakeContextCurrent(win);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))throw std::runtime_error("GLAD failed");
    glfwSetKeyCallback(win,key);glfwSetScrollCallback(win,scroll);glfwSwapInterval(1);glEnable(GL_DEPTH_TEST);
    HMODULE dll=LoadLibraryA(ASSIMP_DLL);if(!dll)throw std::runtime_error("Assimp DLL failed");
    auto import=symbol<decltype(&aiImportFile)>(dll,"aiImportFile");auto release=symbol<decltype(&aiReleaseImport)>(dll,"aiReleaseImport");
    auto getTexture=symbol<decltype(&aiGetMaterialTexture)>(dll,"aiGetMaterialTexture");auto getColor=symbol<decltype(&aiGetMaterialColor)>(dll,"aiGetMaterialColor");
    if(!import||!release||!getTexture||!getColor)throw std::runtime_error("Assimp API missing");
    auto load=[&](const char* relative,glm::vec3 position,float angle,glm::vec3 scale){
        auto path=std::filesystem::path(ASSET_DIR)/relative;
        const auto* scene=import(path.string().c_str(),aiProcess_Triangulate|aiProcess_FlipUVs|aiProcess_GenSmoothNormals|aiProcess_JoinIdenticalVertices|aiProcess_PreTransformVertices|aiProcess_ValidateDataStructure);
        if(!scene)throw std::runtime_error("Import failed: "+path.string());
        auto model=glm::scale(glm::rotate(glm::translate(glm::mat4(1),position),glm::radians(angle),glm::vec3(0,1,0)),scale);
        auto normalMatrix=glm::transpose(glm::inverse(glm::mat3(model)));
        size_t triangles=0;
        for(unsigned j=0;j<scene->mNumMeshes;j++){
            auto m=scene->mMeshes[j];std::vector<V> v;std::vector<unsigned> ix;
            auto mat=scene->mMaterials[m->mMaterialIndex];aiString diffuse;GLuint tex=0;aiColor4D color(1,1,1,1);getColor(mat,AI_MATKEY_COLOR_DIFFUSE,&color);
            if(getTexture(mat,aiTextureType_DIFFUSE,0,&diffuse,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr)==AI_SUCCESS)tex=loadTexture(path.parent_path()/diffuse.C_Str());
            for(unsigned i=0;i<m->mNumVertices;i++){
                auto p=m->mVertices[i],n=m->mNormals[i];glm::vec2 uv(0);if(m->HasTextureCoords(0))uv={m->mTextureCoords[0][i].x,m->mTextureCoords[0][i].y};
                v.push_back({glm::vec3(model*glm::vec4(p.x,p.y,p.z,1)),glm::normalize(normalMatrix*glm::vec3(n.x,n.y,n.z)),uv});
            }
            for(unsigned i=0;i<m->mNumFaces;i++)for(unsigned k=0;k<3;k++)ix.push_back(m->mFaces[i].mIndices[k]);
            triangles+=ix.size()/3;parts.push_back({upload(v,ix),tex,{color.r,color.g,color.b}});
        }
        release(scene);logFile<<relative<<" triangles="<<triangles<<" position="<<position.x<<","<<position.y<<","<<position.z<<" yaw="<<angle<<std::endl;
    };
    load("sofa/game/Vintage_Striped_Sofa.obj",{0,0,-2.05f},0,{1,1,1});
    load("brown_lamp/Game_2K/Vintage_Brown_Lamp_Table.obj",{-2.35f,0,-2.05f},0,{1,1,1});
    load("telephone/game/Vintage_Rotary_Telephone.obj",{2.35f,0,-2.05f},0,{1,1,1});
    load("armchair/Vintage_Plaid_Armchair.obj",{-2.25f,0,0},90,{1,1,1});
    load("bookshelf/Game_2K/Vintage_Bookshelf.obj",{2.55f,0,0},-90,{1,1,1});
    load("carpet/Master_4K/Vintage_Braided_Carpet.obj",{0,.004f,0},0,{1.35f,1,1.35f});
    load("coffee_table/Game_2K/Vintage_Coffee_Table.obj",{0,.025f,-.2f},0,{1.45f,1,1.25f});
    load("television/Game_2K/Vintage_CRT_Television.obj",{0,0,2.55f},180,{1.25f,1,1});
    // Open-front dollhouse: full rear wall and low side rails keep the plan readable.
    addBox({0,-.065f,0},{6.2f,.12f,6.2f},{.46f,.34f,.22f});
    for(int i=0;i<20;i++)addBox({-2.945f+i*.31f,.001f,0},{.3f,.005f,6},{.47f+.015f*(i%3),.34f,.22f});
    addBox({0,1.35f,-3.05f},{6.2f,2.7f,.12f},{.68f,.61f,.49f});
    addBox({-3.05f,.13f,-.55f},{.12f,.26f,5},{.32f,.23f,.14f});
    addBox({3.05f,.13f,0},{.12f,.26f,6.2f},{.32f,.23f,.14f});
    addBox({.5f,.13f,3.05f},{5.1f,.26f,.12f},{.32f,.23f,.14f});
    addBox({0,.1f,-2.96f},{6,.16f,.06f},{.28f,.18f,.09f});
    addBox({0,2.03f,-2.97f},{3.6f,.9f,.035f},{1,1,1},loadTexture(OUTPUT_DIR "/alphabet.png"));
    glm::vec3 bulbColors[]={{1,.67f,.08f},{.85f,.08f,.06f},{.08f,.26f,.85f},{.1f,.65f,.22f}};
    for(int i=0;i<26;i++){
        float x=-1.8f+i*.144f;float y=1.46f+.08f*std::cos(i*.5f);
        addBox({x,y+.06f,-2.91f},{.148f,.012f,.012f},{.12f,.09f,.06f});
        addBox({x,y,-2.88f},{.045f,.065f,.045f},bulbColors[i%4]);
    }
    // Blue player marker in the clear space between coffee table and TV.
    addBox({0,.055f,1.05f},{.22f,.08f,.22f},{.12f,.32f,.85f});
    addBox({0,.055f,.84f},{.045f,.06f,.25f},{.12f,.32f,.85f});
    GLuint prog=glCreateProgram(),a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fs);glAttachShader(prog,a);glAttachShader(prog,b);glLinkProgram(prog);
    int ok;glGetProgramiv(prog,GL_LINK_STATUS,&ok);if(!ok)throw std::runtime_error("Shader link failed");glDeleteShader(a);glDeleteShader(b);glUseProgram(prog);
    glUniform1i(glGetUniformLocation(prog,"fabric"),0);glUniform1i(glGetUniformLocation(prog,"normalOn"),0);
    glUniform3f(glGetUniformLocation(prog,"ks"),.015f,.015f,.015f);glUniform1f(glGetUniformLocation(prog,"shininess"),8);
    int frame=0,shot=0;
    while(!glfwWindowShouldClose(win)){
        glfwPollEvents();if(audit)viewMode=shot;
        int w,h;glfwGetFramebufferSize(win,&w,&h);if(w==0||h==0){glfwWaitEventsTimeout(.05);continue;}
        glViewport(0,0,w,h);glClearColor(.065f,.075f,.085f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        float ar=glm::radians(az),er=glm::radians(el);glm::vec3 target(0,.5f,0),eye=target+dist*glm::vec3(sin(ar)*cos(er),sin(er),cos(ar)*cos(er));
        Camera camera(eye,-90,0);camera.lookAtTarget(target);
        if(viewMode==1){camera.setTopView({0,0,0},10);eye=camera.getPosition();}
        if(viewMode==2){eye={0,1.6f,1.5f};camera.setPosition(eye);camera.lookAtTarget({0,1,-2});}
        auto projection=viewMode==1?camera.getOrthographicMatrix(-3.6f*float(w)/h,3.6f*float(w)/h,-3.6f,3.6f,.03f,50):camera.getPerspectiveMatrix(45,float(w)/h,.03f,50);
        auto vp=projection*camera.getViewMatrix();glUniformMatrix4fv(glGetUniformLocation(prog,"vp"),1,GL_FALSE,glm::value_ptr(vp));glUniform3fv(glGetUniformLocation(prog,"eye"),1,glm::value_ptr(eye));glUniform1i(glGetUniformLocation(prog,"horror"),dark);
        for(auto& part:parts){glUniform1i(glGetUniformLocation(prog,"ground"),part.diffuse?0:1);glUniform3fv(glGetUniformLocation(prog,"kd"),1,glm::value_ptr(part.color));glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,part.diffuse);glBindVertexArray(part.mesh.vao);glDrawElements(GL_TRIANGLES,part.mesh.count,GL_UNSIGNED_INT,0);}
        check("living room frame");
        if(audit&&frame%15==14){const char* names[]={"overview","top","player"};capture(names[shot],w,h);if(++shot==3)glfwSetWindowShouldClose(win,1);}
        glfwSwapBuffers(win);frame++;
    }
    for(auto& part:parts){glDeleteVertexArrays(1,&part.mesh.vao);glDeleteBuffers(1,&part.mesh.vbo);glDeleteBuffers(1,&part.mesh.ebo);}for(auto pair:textures)glDeleteTextures(1,&pair.second);
    glDeleteProgram(prog);FreeLibrary(dll);glfwDestroyWindow(win);glfwTerminate();logFile<<"Success: "<<frame<<" frames, zero OpenGL errors\n";return 0;
}catch(const std::exception& e){logFile<<"FAIL "<<e.what()<<std::endl;std::cerr<<e.what()<<std::endl;return 1;}}


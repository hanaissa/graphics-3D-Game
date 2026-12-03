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
if(ground==1){vec2 q=abs(fract(P.xz*2+.5)-.5)/max(fwidth(P.xz*2),vec2(.001));float line=1-min(min(q.x,q.y),1);base=mix(vec3(.22),vec3(.33),line);}
else {base=texture(fabric,U).rgb;
if(normalOn==1){vec3 dp1=dFdx(P),dp2=dFdy(P);vec2 du1=dFdx(U),du2=dFdy(U);float det=du1.x*du2.y-du1.y*du2.x;
if(abs(det)>1e-9){vec3 t=normalize((dp1*du2.y-dp2*du1.y)/det);t=normalize(t-n*dot(n,t));vec3 b=normalize(cross(n,t))*sign(det);vec3 m=texture(threads,U).xyz*2-1;n=normalize(mat3(t,b,n)*m);}}}
vec3 l=normalize(vec3(-2,4,3)-P);vec3 v=normalize(eye-P);float diff=max(dot(n,l),0);float spec=pow(max(dot(n,normalize(l+v)),0),max(shininess,1.0));
vec3 lit=base*kd*(.32+.78*diff)+ks*spec;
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
    std::string path=std::string(ASSET_DIR)+"/"+name;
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
float az=35,el=20,dist=4.5;
bool dark=false,norm=true;
int preset=-1;
void key(GLFWwindow* w,int k,int,int action,int){
    if(action==GLFW_PRESS||action==GLFW_REPEAT){
        if(k==GLFW_KEY_RIGHT)az+=5;
        if(k==GLFW_KEY_LEFT)az-=5;
        if(k==GLFW_KEY_UP)el=glm::min(el+5,89.f);
        if(k==GLFW_KEY_DOWN)el=glm::max(el-5,-10.f);
    }
    if(action!=GLFW_PRESS)return;
    if(k==GLFW_KEY_ESCAPE)glfwSetWindowShouldClose(w,1);
    if(k==GLFW_KEY_H)dark=!dark;
    if(k==GLFW_KEY_N)norm=!norm;
    if(k==GLFW_KEY_R){
        az=35;
        el=20;
        dist=4.5;
    }
    if(k>=GLFW_KEY_1&&k<=GLFW_KEY_7)preset=k-GLFW_KEY_1;
}
void scroll(GLFWwindow*,double,double y){
    dist=glm::clamp(dist-float(y)*.25f,1.0f,12.0f);
}
void capture(const char* name,int w,int h){
    std::vector<unsigned char> p(w*h*3),flip(p.size());
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadBuffer(GL_BACK);
    glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,p.data());
    for(int y=0;y<h;y++)memcpy(flip.data()+y*w*3,p.data()+(h-y-1)*w*3,w*3);
    std::string path=std::string(OUTPUT_DIR)+"/screenshots/"+name+".png";
    if(!stbi_write_png(path.c_str(),w,h,3,flip.data(),w*3))throw std::runtime_error("Screenshot failed");
    check("screenshot readback");
    logFile<<"Captured "<<name<<std::endl;
}
int main(int argc,char** argv){
    try{
        bool audit=argc>1&&std::string(argv[1])=="--audit";
        if(!glfwInit())throw std::runtime_error("GLFW init failed");
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
        glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
        GLFWwindow* win=glfwCreateWindow(1280,900,"Sofa isolated test | arrows orbit | scroll zoom | 1-7 views | R reset | H horror | N normals | Esc",nullptr,nullptr);
        if(!win)throw std::runtime_error("Window failed");
        glfwMakeContextCurrent(win);
        if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))throw std::runtime_error("GLAD failed");
        glfwSwapInterval(1);
        glfwSetKeyCallback(win,key);
        glfwSetScrollCallback(win,scroll);
        glEnable(GL_DEPTH_TEST);
        logFile<<"GPU "<<glGetString(GL_RENDERER)<<"\nOpenGL "<<glGetString(GL_VERSION)<<std::endl;
        HMODULE dll=LoadLibraryA(ASSIMP_DLL);
        if(!dll)throw std::runtime_error("Assimp DLL failed "+std::to_string(GetLastError()));
        auto import=symbol<decltype(&aiImportFile)>(dll,"aiImportFile");
        auto release=symbol<decltype(&aiReleaseImport)>(dll,"aiReleaseImport");
        if(!import||!release)throw std::runtime_error("Assimp exports missing");
        const aiScene* scene=import(ASSET_DIR "/Vintage_Striped_Sofa.obj",aiProcess_Triangulate|aiProcess_FlipUVs|aiProcess_JoinIdenticalVertices|aiProcess_ValidateDataStructure);
        if(!scene)throw std::runtime_error("Assimp import failed");
        auto getTexture=symbol<decltype(&aiGetMaterialTexture)>(dll,"aiGetMaterialTexture");
        auto getColor=symbol<decltype(&aiGetMaterialColor)>(dll,"aiGetMaterialColor");
        auto getFloat=symbol<decltype(&aiGetMaterialFloatArray)>(dll,"aiGetMaterialFloatArray");
        if(!getTexture||!getColor||!getFloat)throw std::runtime_error("Material API missing");
        aiString diffusePath,normalPath;
        auto material=scene->mMaterials[scene->mMeshes[0]->mMaterialIndex];
        if(getTexture(material,aiTextureType_DIFFUSE,0,&diffusePath,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr)!=AI_SUCCESS||getTexture(material,aiTextureType_NORMALS,0,&normalPath,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr)!=AI_SUCCESS)throw std::runtime_error("MTL texture references missing");
        aiColor4D kd(1,1,1,1),ks(.015f,.015f,.015f,1);
        float shininess=4;
        unsigned one=1;
        getColor(material,AI_MATKEY_COLOR_DIFFUSE,&kd);
        getColor(material,AI_MATKEY_COLOR_SPECULAR,&ks);
        getFloat(material,AI_MATKEY_SHININESS,&shininess,&one);
        logFile<<"MTL diffuse="<<diffusePath.C_Str()<<" normal="<<normalPath.C_Str()<<" Ks="<<ks.r<<","<<ks.g<<","<<ks.b<<" Ns="<<shininess<<std::endl;
        std::vector<Mesh> meshes;
        glm::vec3 lo(1e9),hi(-1e9);
        size_t verts=0,tris=0,badN=0,badUV=0,degenerate=0;
        for(unsigned j=0;j<scene->mNumMeshes;j++){
            auto m=scene->mMeshes[j];
            if(m->mMaterialIndex!=scene->mMeshes[0]->mMaterialIndex)throw std::runtime_error("Viewer expects single used atlas material");
            if(!m->HasNormals()||!m->HasTextureCoords(0))throw std::runtime_error("Missing normals/UV");
            std::vector<V> v;
            std::vector<unsigned> ix;
            for(unsigned i=0;i<m->mNumVertices;i++){
                auto p=m->mVertices[i],n=m->mNormals[i],u=m->mTextureCoords[0][i];
                V x{
                    {
                        p.x,p.y,p.z
                    }
                    ,{
                        n.x,n.y,n.z
                    }
                    ,{
                        u.x,u.y
                    }
                }
                ;
                lo=glm::min(lo,x.p);
                hi=glm::max(hi,x.p);
                if(!std::isfinite(glm::length(x.n))||std::abs(glm::length(x.n)-1)>.02)badN++;
                if(!std::isfinite(u.x)||!std::isfinite(u.y))badUV++;
                v.push_back(x);
            }
            for(unsigned i=0;i<m->mNumFaces;i++){
                auto f=m->mFaces[i];
                if(f.mNumIndices!=3)throw std::runtime_error("Non triangle");
                for(unsigned k=0;k<3;k++)ix.push_back(f.mIndices[k]);
                if(glm::length(glm::cross(v[f.mIndices[1]].p-v[f.mIndices[0]].p,v[f.mIndices[2]].p-v[f.mIndices[0]].p))<1e-10)degenerate++;
            }
            verts+=v.size();
            tris+=ix.size()/3;
            meshes.push_back(upload(v,ix));
            logFile<<"Mesh "<<m->mName.C_Str()<<" vertices="<<v.size()<<" triangles="<<ix.size()/3<<" material="<<m->mMaterialIndex<<"\n";
        }
        logFile<<"TOTAL vertices="<<verts<<" triangles="<<tris<<" meshes="<<scene->mNumMeshes<<" materials="<<scene->mNumMaterials<<"\nBounds "<<lo.x<<","<<lo.y<<","<<lo.z<<" to "<<hi.x<<","<<hi.y<<","<<hi.z<<"\nDimensions "<<hi.x-lo.x<<","<<hi.y-lo.y<<","<<hi.z-lo.z<<"\nBad normals="<<badN<<" bad UV="<<badUV<<" degenerate="<<degenerate<<std::endl;
        release(scene);
        GLuint prog=glCreateProgram(),a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fs);
        glAttachShader(prog,a);
        glAttachShader(prog,b);
        glLinkProgram(prog);
        int ok;
        glGetProgramiv(prog,GL_LINK_STATUS,&ok);
        if(!ok)throw std::runtime_error("Shader link failed");
        glUseProgram(prog);
        glUniform3f(glGetUniformLocation(prog,"kd"),kd.r,kd.g,kd.b);
        glUniform3f(glGetUniformLocation(prog,"ks"),ks.r,ks.g,ks.b);
        glUniform1f(glGetUniformLocation(prog,"shininess"),shininess);
        GLuint tex=texture(diffusePath.C_Str(),true),normal=texture(normalPath.C_Str(),false);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,tex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D,normal);
        glUniform1i(glGetUniformLocation(prog,"fabric"),0);
        glUniform1i(glGetUniformLocation(prog,"threads"),1);
        Mesh floor=upload({
            {
                {
                    -5,-.002f,-5
                }
                ,{
                    0,1,0
                }
                ,{
                    0,0
                }
            }
            ,{
                {
                    5,-.002f,-5
                }
                ,{
                    0,1,0
                }
                ,{
                    0,0
                }
            }
            ,{
                {
                    5,-.002f,5
                }
                ,{
                    0,1,0
                }
                ,{
                    0,0
                }
            }
            ,{
                {
                    -5,-.002f,5
                }
                ,{
                    0,1,0
                }
                ,{
                    0,0
                }
            }
        }
        ,{
            0,2,1,0,3,2
        }
        );
        const char* names[]={
            "front","back","left","right","top","three_quarter","fabric_closeup","normal_lighting","horror_lighting"
        }
        ;
        float angles[]={
            0,180,-90,90,0,35,15,35,35
        }
        ;
        float elevations[]={
            8,8,8,8,89,20,12,20,20
        }
        ;
        int frame=0,shot=0;
        double start=glfwGetTime();
        while(!glfwWindowShouldClose(win)){
            glfwPollEvents();
            if(audit){
                int s=shot;
                az=angles[s];
                el=elevations[s];
                dist=s==6?1.65f:4.5f;
                dark=s==8;
            }
            else{
                if(preset>=0){
                    az=angles[preset];
                    el=elevations[preset];
                    dist=preset==6?1.65f:4.5f;
                    preset=-1;
                }
                el=glm::clamp(el,-10.f,89.f);
            }
            int w,h;
            glfwGetFramebufferSize(win,&w,&h);
            if(w==0||h==0)continue;
            glViewport(0,0,w,h);
            glClearColor(dark?.012f:.22f,dark?.018f:.23f,dark?.032f:.25f,1);
            glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
            glm::vec3 target(0,.54,0);
            if((audit&&shot==6)||dist<2)target={
                0,.64f,.15f
            }
            ;
            float ar=glm::radians(az),er=glm::radians(el);
            glm::vec3 eye=target+dist*glm::vec3(sin(ar)*cos(er),sin(er),cos(ar)*cos(er));
            Camera camera(eye,-90,0);
            camera.lookAtTarget(target);
            auto vp=camera.getPerspectiveMatrix(42,float(w)/h,.03,50)*camera.getViewMatrix();
            glUniformMatrix4fv(glGetUniformLocation(prog,"vp"),1,GL_FALSE,glm::value_ptr(vp));
            glUniform3fv(glGetUniformLocation(prog,"eye"),1,glm::value_ptr(eye));
            glUniform1i(glGetUniformLocation(prog,"horror"),dark);
            glUniform1i(glGetUniformLocation(prog,"normalOn"),norm);
            glUniform1i(glGetUniformLocation(prog,"ground"),1);
            glBindVertexArray(floor.vao);
            glDrawElements(GL_TRIANGLES,floor.count,GL_UNSIGNED_INT,0);
            glUniform1i(glGetUniformLocation(prog,"ground"),0);
            for(auto m:meshes){
                glBindVertexArray(m.vao);
                glDrawElements(GL_TRIANGLES,m.count,GL_UNSIGNED_INT,0);
            }
            check("frame");
            if(audit&&frame%20==19){
                capture(names[shot],w,h);
                shot++;
                if(shot==9)glfwSetWindowShouldClose(win,1);
            }
            glfwSwapBuffers(win);
            frame++;
        }
        logFile<<"Frames="<<frame<<" elapsed="<<glfwGetTime()-start<<" seconds; GL errors=0; exit=success\n";
        glfwDestroyWindow(win);
        glfwTerminate();
        return 0;
    }
    catch(const std::exception& e){
        logFile<<"FAIL "<<e.what()<<std::endl;
        std::cerr<<e.what();
        return 1;
    }
}


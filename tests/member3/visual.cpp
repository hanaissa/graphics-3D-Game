// Temporary member 3 harness. Camera math is supplied only by the real Camera.cpp.
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Vertex { glm::vec3 position, color; };
struct Mesh {
    GLuint vao=0, vbo=0; GLsizei count=0; GLenum primitive;
    Mesh(const std::vector<Vertex>& data, GLenum kind): count(static_cast<GLsizei>(data.size())), primitive(kind) {
        glGenVertexArrays(1,&vao); glGenBuffers(1,&vbo);
        glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(data.size()*sizeof(Vertex)),data.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,position)));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,color)));
        glEnableVertexAttribArray(1);
    }
    ~Mesh(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
    Mesh(const Mesh&)=delete;
    void draw()const{glBindVertexArray(vao);glDrawArrays(primitive,0,count);}
};
GLuint shader(GLenum type,const char* source) {
    GLuint s=glCreateShader(type); glShaderSource(s,1,&source,nullptr); glCompileShader(s);
    GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[2048];glGetShaderInfoLog(s,sizeof(log),nullptr,log);throw std::runtime_error(log);}
    return s;
}
GLuint program() {
    const char* vs=R"(#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 color;
uniform mat4 mvp;
uniform vec3 tint;
out vec3 vertexColor;
void main(){gl_Position=mvp*vec4(position,1);vertexColor=color*tint;}
)";
    const char* fs=R"(#version 330 core
in vec3 vertexColor;
out vec4 fragment;
void main(){fragment=vec4(vertexColor,1);}
)";
    GLuint v=shader(GL_VERTEX_SHADER,vs), f=shader(GL_FRAGMENT_SHADER,fs), p=glCreateProgram();
    glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);
    glDeleteShader(v);glDeleteShader(f);
    GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){char log[2048];glGetProgramInfoLog(p,sizeof(log),nullptr,log);throw std::runtime_error(log);}
    return p;
}
std::vector<Vertex> cube() {
    const glm::vec3 corners[]={{-0.5f,-0.5f,-0.5f},{0.5f,-0.5f,-0.5f},{0.5f,0.5f,-0.5f},{-0.5f,0.5f,-0.5f},
        {-0.5f,-0.5f,0.5f},{0.5f,-0.5f,0.5f},{0.5f,0.5f,0.5f},{-0.5f,0.5f,0.5f}};
    const int faces[][6]={{0,1,2,0,2,3},{4,6,5,4,7,6},{0,4,5,0,5,1},{3,2,6,3,6,7},{1,5,6,1,6,2},{0,3,7,0,7,4}};
    const float shades[]={0.65f,0.9f,0.45f,1,0.8f,0.55f};
    std::vector<Vertex> data;
    for(int f=0;f<6;++f) for(int i:faces[f]) data.push_back({corners[i],glm::vec3(shades[f])});
    return data;
}
std::vector<Vertex> grid() {
    std::vector<Vertex> v;
    for(int i=-12;i<=12;++i) {
        glm::vec3 color(i%5==0 ? 0.48f : 0.29f);
        v.push_back({{float(i),0.012f,-12},color});v.push_back({{float(i),0.012f,12},color});
        v.push_back({{-12,0.012f,float(i)},color});v.push_back({{12,0.012f,float(i)},color});
    }
    return v;
}
std::vector<Vertex> axes() {
    std::vector<Vertex> v;
    auto line=[&](glm::vec3 a,glm::vec3 b,glm::vec3 color){v.push_back({a,color});v.push_back({b,color});};
    line({0,0.04f,0},{5,0.04f,0},{1,0.15f,0.15f});
    line({0,0.04f,0},{0,5,0},{0.2f,1,0.2f});
    line({0,0.04f,0},{0,0.04f,5},{0.2f,0.5f,1});
    // Arrowheads and geometric X/Y/Z labels at the positive endpoints.
    line({5,0.04f,0},{4.6f,0.04f,0.25f},{1,0,0});line({5,0.04f,0},{4.6f,0.04f,-0.25f},{1,0,0});
    line({5.2f,0.05f,-0.2f},{5.6f,0.05f,0.2f},{1,0,0});line({5.2f,0.05f,0.2f},{5.6f,0.05f,-0.2f},{1,0,0});
    line({0,5,0},{0.25f,4.6f,0},{0,1,0});line({0,5,0},{-0.25f,4.6f,0},{0,1,0});
    line({-0.2f,5.6f,0},{0,5.4f,0},{0,1,0});line({0.2f,5.6f,0},{0,5.4f,0},{0,1,0});line({0,5.4f,0},{0,5.15f,0},{0,1,0});
    line({0,0.04f,5},{0.25f,0.04f,4.6f},{0,0.4f,1});line({0,0.04f,5},{-0.25f,0.04f,4.6f},{0,0.4f,1});
    line({-0.2f,0.05f,5.2f},{0.2f,0.05f,5.2f},{0,0.4f,1});line({0.2f,0.05f,5.2f},{-0.2f,0.05f,5.6f},{0,0.4f,1});line({-0.2f,0.05f,5.6f},{0.2f,0.05f,5.6f},{0,0.4f,1});
    return v;
}
// GL framebuffer dump for --smoke. BMP rows match OpenGL's bottom-up convention.
void capture(const std::string& path,int width,int height) {
    int stride=(width*3+3)&~3;std::vector<unsigned char> pixels(stride*height);
    glPixelStorei(GL_PACK_ALIGNMENT,4);glReadBuffer(GL_BACK);
    glReadPixels(0,0,width,height,GL_BGR,GL_UNSIGNED_BYTE,pixels.data());
    std::ofstream file(path,std::ios::binary);
    auto word=[&](unsigned value,int bytes){for(int i=0;i<bytes;++i)file.put(static_cast<char>((value>>(8*i))&255));};
    file.write("BM",2);word(54+static_cast<unsigned>(pixels.size()),4);word(0,4);word(54,4);word(40,4);
    word(width,4);word(height,4);word(1,2);word(24,2);word(0,4);word(static_cast<unsigned>(pixels.size()),4);
    word(2835,4);word(2835,4);word(0,4);word(0,4);
    file.write(reinterpret_cast<const char*>(pixels.data()),static_cast<std::streamsize>(pixels.size()));
    if(!file) throw std::runtime_error("Cannot write smoke capture: "+path);
}
int run(GLFWwindow* window,bool smoke,bool edgeSmoke) {
    GLuint p=program();glUseProgram(p);
    GLint matrix=glGetUniformLocation(p,"mvp"),tint=glGetUniformLocation(p,"tint");
    Mesh box(cube(),GL_TRIANGLES), lines(grid(),GL_LINES), xyz(axes(),GL_LINES);
    Mesh ground({{{-12,0,-12},{0.13f,0.16f,0.19f}},{{12,0,-12},{0.13f,0.16f,0.19f}},{{12,0,12},{0.13f,0.16f,0.19f}},
                 {{-12,0,-12},{0.13f,0.16f,0.19f}},{{12,0,12},{0.13f,0.16f,0.19f}},{{-12,0,12},{0.13f,0.16f,0.19f}}},GL_TRIANGLES);
    Mesh arrow({{{0,0.04f,-2.5f},{1,1,0}},{{-0.4f,0.04f,-1.3f},{1,1,0}},{{0.4f,0.04f,-1.3f},{1,1,0}}},GL_TRIANGLES);
    glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
    glm::vec3 player(0,0,6), facing(0,0,-1), center(0,1,0), focus(-3,1,-3);
    Camera navigation({0,1.6f,6},-90,-12), camera=navigation;
    int mode=2;bool ortho=false,shake=false;
    const char* names[]={"","First person","Third person","Top","Front","Side","Object focus"};
    std::array<bool,GLFW_KEY_LAST+1> held{};
    auto pressed=[&](int key){bool down=glfwGetKey(window,key)==GLFW_PRESS;bool edge=down&&!held[key];held[key]=down;return edge;};
    auto select=[&](int next){
        mode=next;ortho=mode>=3&&mode<=5;
        if(mode==3)camera.setTopView(center,18);
        if(mode==4)camera.setFrontView(center,19);
        if(mode==5)camera.setSideView(center,19);
        if(mode==6)camera.lookAtTarget(focus);
    };
    std::cout<<"Axes: X red, Y green, Z blue. Yellow player arrow points forward.\n"
        <<"WASD world-space movement; arrows rotate; 1..5 views; E focus magenta cube; H shake; P projection; R reset; ESC quit.\n"
        <<"1/2 restore saved navigation. Arrows in fixed views exercise raw Camera rotation (including top-view discontinuity).\n";
    double last=glfwGetTime();int frames=0;bool glFailure=false;
    std::ofstream audit(std::string(AUDIT_DIR)+(edgeSmoke?"/logs/edge.csv":smoke?"/logs/smoke.csv":"/logs/interactive.csv"));
    audit<<"frame,time,dt,mode,ortho,shake,replay,step,keys,width,height,px,py,pz,cx,cy,cz,dx,dy,dz,ux,uy,uz,rx,ry,rz,finite,focusX,focusY,projX,projY\n";
    audit<<std::setprecision(9);
    int shot=0,replayStep=-1; double stageStart=0;
    std::array<int,9> replayKeys={GLFW_KEY_W,GLFW_KEY_A,GLFW_KEY_S,GLFW_KEY_D,GLFW_KEY_RIGHT,GLFW_KEY_LEFT,GLFW_KEY_UP,GLFW_KEY_DOWN,GLFW_KEY_W};
    const int monitored[]={GLFW_KEY_W,GLFW_KEY_A,GLFW_KEY_S,GLFW_KEY_D,GLFW_KEY_RIGHT,GLFW_KEY_LEFT,GLFW_KEY_UP,GLFW_KEY_DOWN};
    std::array<bool,GLFW_KEY_LAST+1> physical{};
    auto keyDown=[&](int key){return physical[key] || (replayStep>=0 && (key==replayKeys[replayStep%9] || (replayStep%9==8&&key==GLFW_KEY_RIGHT)));};
    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();double now=glfwGetTime();float dt=static_cast<float>(std::min(now-last,0.1));last=now;
        for(int key:monitored)physical[key]=glfwGetKey(window,key)==GLFW_PRESS;
        bool snapshot=pressed(GLFW_KEY_F8);
        if(pressed(GLFW_KEY_F6)){replayStep=0;stageStart=now;player={0,0,6};navigation=Camera({0,1.6f,6},-90,-12);camera=navigation;select(1);snapshot=true;}
        if(replayStep>=0 && now-stageStart>(replayStep%9==8?2.0:0.6)) {
            snapshot=true;++replayStep;stageStart=now;
            if(replayStep>=54)replayStep=-1;
            else if(replayStep%9==0){player={0,0,6};navigation=Camera({0,1.6f,6},-90,-12);camera=navigation;select(replayStep/9+1);}
        }
        if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS)glfwSetWindowShouldClose(window,GLFW_TRUE);
        if(pressed(GLFW_KEY_R)) {
            player={0,0,6};facing={0,0,-1};navigation=Camera({0,1.6f,6},-90,-12);camera=navigation;
            mode=2;ortho=false;shake=false;
        }
        for(int i=1;i<=5;++i)if(pressed(GLFW_KEY_0+i))select(i);
        if(pressed(GLFW_KEY_E))select(6);
        if(pressed(GLFW_KEY_H))shake=!shake;
        if(pressed(GLFW_KEY_P))ortho=!ortho;
        if(smoke && frames%3==0) {
            if(!edgeSmoke)select(frames/3+1);
            else {
                int stage=frames/3;camera=Camera({0,10,0},-90,0);mode=6;ortho=true;
                camera.lookAtTarget({stage<2?0.0f:0.001f,0,0});
                if(stage%2)camera.rotate(0,0);
            }
        }
        glm::vec3 travel(0);
        if(keyDown(GLFW_KEY_W))travel.z-=1;
        if(keyDown(GLFW_KEY_S))travel.z+=1;
        if(keyDown(GLFW_KEY_A))travel.x-=1;
        if(keyDown(GLFW_KEY_D))travel.x+=1;
        if(glm::length(travel)>0){facing=glm::normalize(travel);player+=facing*4.0f*dt;}
        Camera& rotating=(mode<=2 ? navigation : camera);
        if(keyDown(GLFW_KEY_RIGHT))rotating.rotateRight(70,dt);
        if(keyDown(GLFW_KEY_LEFT))rotating.rotateLeft(70,dt);
        if(keyDown(GLFW_KEY_UP))rotating.rotateUp(70,dt);
        if(keyDown(GLFW_KEY_DOWN))rotating.rotateDown(70,dt);
        navigation.updateFirstPerson(player,1.6f);
        if(mode==1)camera=navigation;
        if(mode==2) {
            camera=navigation;
            auto direction=navigation.getNormalizedDirection();glm::vec3 horizontal(direction.x,0,direction.z);
            float horizontalLength=glm::length(horizontal);
            // Use the navigation direction to orbit the temporary player via the real follow API.
            camera.updateThirdPerson(player,6*horizontalLength,1.2f-6*direction.y,1.2f,horizontal/horizontalLength);
        }
        // A fresh copy every frame prevents shake accumulation and preserves the unshaken target.
        Camera rendered=camera;
        if(shake) {
            glm::vec3 target=camera.getTarget()+camera.calculateShakeOffset(static_cast<float>(now),18,0.08f);
            rendered.setPosition(camera.getPosition()+camera.calculateShakeOffset(static_cast<float>(now),18,0.08f));
            rendered.lookAtTarget(target);
        }
        int width,height;glfwGetFramebufferSize(window,&width,&height);
        if(width==0||height==0) {glfwWaitEventsTimeout(0.05);continue;}
        glViewport(0,0,width,height);glClearColor(0.035f,0.05f,0.08f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        float aspect=float(width)/height;
        glm::mat4 projection=ortho ? rendered.getOrthographicMatrix(-10*aspect,10*aspect,-10,10,0.1f,100) : rendered.getPerspectiveMatrix(60,aspect,0.1f,100);
        glm::mat4 vp=projection*rendered.getViewMatrix();
        auto draw=[&](const Mesh& mesh,glm::vec3 position,glm::vec3 scale,glm::vec3 color){
            glm::mat4 model=glm::scale(glm::translate(glm::mat4(1),position),scale);
            glm::mat4 mvp=vp*model;glUniformMatrix4fv(matrix,1,GL_FALSE,glm::value_ptr(mvp));glUniform3fv(tint,1,glm::value_ptr(color));mesh.draw();
        };
        draw(ground,{0,0,0},{1,1,1},{1,1,1});draw(lines,{0,0,0},{1,1,1},{1,1,1});draw(xyz,{0,0,0},{1,1,1},{1,1,1});
        draw(box,focus,{2,2,2},{1,0.15f,0.75f});
        draw(box,{3,0.75f,-2},{1.5f,1.5f,1.5f},{1,0.4f,0.1f});
        draw(box,{1,2.5f,-7},{2,5,2},{0.1f,0.85f,0.9f});
        draw(box,{-5,3,-7},{1,1,1},{0.6f,0.4f,1});
        draw(box,{5,0.5f,3},{1,1,1},{0.35f,0.95f,0.3f});
        draw(box,player+glm::vec3(0,0.6f,0),{0.65f,1.2f,0.65f},{0.95f,0.95f,0.95f});
        draw(box,player+glm::vec3(0,0.8f,0)+facing*0.45f,{0.2f,0.2f,0.2f},{1,1,0});
        glm::mat4 arrowModel=glm::translate(glm::mat4(1),player+glm::vec3(0,1.35f,0));
        arrowModel=glm::rotate(arrowModel,std::atan2(-facing.x,-facing.z),glm::vec3(0,1,0));
        glm::mat4 arrowMvp=vp*arrowModel;glUniformMatrix4fv(matrix,1,GL_FALSE,glm::value_ptr(arrowMvp));glUniform3f(tint,1,1,1);arrow.draw();
        std::string title=std::string("Camera test | ")+names[mode]+(ortho ? " | ORTHO" : " | PERSPECTIVE")+(shake?" | SHAKE":"")+
            " | WASD move | arrows rotate | 1..5 views | E focus | H shake | P projection | R reset | ESC";
        glfwSetWindowTitle(window,title.c_str());
        auto cp=camera.getPosition(),dir=camera.getNormalizedDirection(),up=camera.getUp(),rp=rendered.getPosition();
        bool allFinite=true;auto view=rendered.getViewMatrix();
        for(int a=0;a<4;a++)for(int b=0;b<4;b++)allFinite&=std::isfinite(vp[a][b])&&std::isfinite(view[a][b]);
        auto focusClip=vp*glm::vec4(focus,1); int mask=0;
        for(int k=0;k<8;k++)if(keyDown(monitored[k]))mask|=1<<k;
        audit<<frames<<','<<now<<','<<dt<<','<<mode<<','<<ortho<<','<<shake<<','<<(replayStep>=0)<<','<<replayStep<<','<<mask<<','<<width<<','<<height
          <<','<<player.x<<','<<player.y<<','<<player.z<<','<<cp.x<<','<<cp.y<<','<<cp.z<<','<<dir.x<<','<<dir.y<<','<<dir.z
          <<','<<up.x<<','<<up.y<<','<<up.z<<','<<rp.x<<','<<rp.y<<','<<rp.z<<','<<allFinite<<','<<focusClip.x/focusClip.w<<','<<focusClip.y/focusClip.w<<','<<projection[0][0]<<','<<projection[1][1]<<'\n';
        if(snapshot){std::string name=std::string(AUDIT_DIR)+"/screenshots/shot-"+std::to_string(++shot)+"-mode-"+std::to_string(mode)+".bmp";capture(name,width,height);audit.flush();std::cout<<"CAPTURE "<<name<<" frame="<<frames<<" replayStep="<<replayStep<<std::endl;}
        if(smoke&&frames%3==2)capture(edgeSmoke ? std::string(AUDIT_DIR)+"/screenshots/edge-"+std::to_string(frames/3+1)+".bmp" : std::string(TEST_OUTPUT_DIR)+"/smoke-"+std::to_string(mode)+".bmp",width,height);
        GLenum error=glGetError();if(error!=GL_NO_ERROR){std::cerr<<"OpenGL error "<<error<<'\n';glFailure=true;}
        glfwSwapBuffers(window);++frames;
        if(smoke&&frames==(edgeSmoke?12:18))break;
    }
    glDeleteProgram(p);
    if(smoke)std::cout<<"Smoke: rendered "<<(edgeSmoke?"four vertical-edge stages":"six modes")<<"; GL errors="<<glFailure<<'\n';
    return glFailure ? 1 : 0;
}
int main(int argc,char** argv) {
    bool edgeSmoke=argc>1&&std::string(argv[1])=="--edge-smoke";
    bool smoke=edgeSmoke||(argc>1&&std::string(argv[1])=="--smoke");
    glfwSetErrorCallback([](int code,const char* message){std::cerr<<"GLFW "<<code<<": "<<message<<'\n';});
    if(!glfwInit())return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    if(smoke)glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    GLFWwindow* window=glfwCreateWindow(1280,800,"Member 3 Camera test",nullptr,nullptr);
    if(!window){glfwTerminate();return 1;}glfwMakeContextCurrent(window);glfwSwapInterval(smoke?0:1);
    glfwSetInputMode(window,GLFW_STICKY_KEYS,GLFW_TRUE);
    if(!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))||!GLAD_GL_VERSION_3_3){
        std::cerr<<"OpenGL 3.3 loader failed\n";glfwDestroyWindow(window);glfwTerminate();return 1;
    }
    std::cout<<"OpenGL "<<glGetString(GL_VERSION)<<" | "<<glGetString(GL_RENDERER)<<'\n';
    int result=1;try{result=run(window,smoke,edgeSmoke);}catch(const std::exception& e){std::cerr<<e.what()<<'\n';}
    glfwDestroyWindow(window);glfwTerminate();return result;
}

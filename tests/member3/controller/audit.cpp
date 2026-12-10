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

#include "CameraController.h"
#include <filesystem>

using namespace stranger_things;
int passed=0,failed=0;
std::ofstream results;
void check(bool ok,const std::string& name){(ok?passed:failed)++;results<<(ok?"PASS ":"FAIL ")<<name<<"\n";}
float diff(glm::vec3 a,glm::vec3 b){return glm::length(a-b);}
float diff(glm::mat4 a,glm::mat4 b){float d=0;for(int i=0;i<4;i++)for(int j=0;j<4;j++)d=std::max(d,std::abs(a[i][j]-b[i][j]));return d;}
bool valid(glm::mat4 m){for(int i=0;i<4;i++)for(int j=0;j<4;j++)if(!std::isfinite(m[i][j]))return false;return std::abs(glm::determinant(m)-1)<0.001f;}
struct State{glm::vec3 p,t,u;glm::mat4 v;CameraMode mode;};
State state(Camera& c,CameraController& k){return {c.getPosition(),c.getTarget(),c.getUp(),c.getViewMatrix(),k.getCameraMode()};}
const char* names[]={"first","third","top","front","side"};
glm::vec3 player(0,0,6), facing(0,0,-1), center(0,1,0), object(-3,1,-3);
void numerical(){
 Camera c({2,3,4},-90,-12);CameraController k(c);
 check(k.getCameraMode()==CameraMode::ThirdPerson,"default third person");
 k.restoreCamera();check(diff(c.getPosition(),{2,3,4})==0,"restore without focus no-op");
 for(int i=0;i<5;i++){
  std::string n=names[i];k.setCameraMode(CameraMode(i));k.update(player,facing,center);
  check(k.getCameraMode()==CameraMode(i),n+" selected");check(valid(c.getViewMatrix()),n+" valid view");
  glm::vec3 expected[]={player+glm::vec3(0,1.7f,0),player-facing*3.f+glm::vec3(0,1.8f,0),center+glm::vec3(0,15,0),center+glm::vec3(0,0,15),center+glm::vec3(15,0,0)};
  check(diff(c.getPosition(),expected[i])<1e-5,n+" position");
  auto a=state(c,k);k.update(player+glm::vec3(2,0,3),{1,0,0},center);
  if(i>=2)check(diff(c.getViewMatrix(),a.v)<1e-5,n+" stationary with moving player");
  else check(diff(c.getPosition(),i==0?player+glm::vec3(2,1.7f,3):player+glm::vec3(-1,1.8f,3))<1e-5,n+" follows player/direction");
  a=state(c,k);k.rotateCamera(30,10);check(i==0?diff(c.getViewMatrix(),a.v)>0.01:diff(c.getViewMatrix(),a.v)==0,n+" rotation policy");
  k.update(player,facing,center);a=state(c,k);k.focusOnObject(c.getPosition(), object);
  check(diff(c.getTarget(),object)<1e-5,n+" focuses object");auto focused=state(c,k);
  for(int j=0;j<100;j++)k.update({float(j),0,0},{1,0,0},center);
  check(diff(c.getViewMatrix(),focused.v)==0,n+" focus survives updates");
  k.rotateCamera(90,30);k.setCameraMode(CameraMode((i+1)%5));k.toggleCameraMode();
  check(diff(c.getViewMatrix(),focused.v)==0&&k.getCameraMode()==a.mode,n+" focus blocks rotation and mode changes");
  k.focusOnObject(c.getPosition(), {8,4,1});check(diff(c.getTarget(),object)<1e-5,n+" repeated focus ignored");k.restoreCamera();
  check(diff(c.getPosition(),a.p)<1e-5,n+" restore position");check(diff(c.getTarget(),a.t)<1e-5,n+" restore target");check(diff(c.getUp(),a.u)<1e-5,n+" restore up");check(diff(c.getViewMatrix(),a.v)<1e-5,n+" restore matrix");check(k.getCameraMode()==a.mode,n+" restore mode");
  a=state(c,k);k.focusOnObject(c.getPosition(), c.getPosition());check(valid(c.getViewMatrix())&&diff(c.getViewMatrix(),a.v)<1e-5,n+" coincident focus finite no-op");k.restoreCamera();check(diff(c.getViewMatrix(),a.v)<1e-5,n+" coincident focus restores");
 }
 for(int a=0;a<5;a++)for(int b=0;b<5;b++){k.setCameraMode(CameraMode(a));k.update(player,facing,center);k.setCameraMode(CameraMode(b));k.update(player,facing,center);check(k.getCameraMode()==CameraMode(b)&&valid(c.getViewMatrix()),"transition "+std::to_string(a)+"->"+std::to_string(b));}
 k.setCameraMode(CameraMode::ThirdPerson);k.toggleCameraMode();check(k.getCameraMode()==CameraMode::FirstPerson,"toggle third to first");k.toggleCameraMode();check(k.getCameraMode()==CameraMode::ThirdPerson,"toggle first to third");
 auto s=state(c,k);bool bounded=true,unchanged=true;auto off=k.applyCameraShake(true,0,12,.08f);bool varying=false;
 for(int j=0;j<20000;j++){float t=j/60.f;auto v=k.applyCameraShake(true,t,12,.08f);bounded &= std::isfinite(v.x)&&glm::length(v)<=.08001f;varying |=diff(v,off)>.01f;unchanged &=diff(c.getPosition(),s.p)==0;}
 check(bounded,"shake bounded by intensity (vector magnitude)");check(varying,"shake time dependent");check(unchanged&&diff(c.getViewMatrix(),s.v)==0,"20000 shakes no mutation or accumulation");check(diff(k.applyCameraShake(false,1,12,.08f),{})==0,"disabled shake immediately zero");
 bool stable=true,drift=true;
 for(int j=0;j<50000;j++){int mode=j%5;k.setCameraMode(CameraMode(mode));k.update(player,facing,center);auto a=state(c,k);for(int z=0;z<3;z++)k.update(player,facing,center);stable &=valid(c.getViewMatrix());drift &=diff(c.getViewMatrix(),a.v)<1e-5;if(j%17==0){k.focusOnObject(c.getPosition(), object);k.update(player,facing,center);k.restoreCamera();stable &= valid(c.getViewMatrix());drift &=diff(c.getViewMatrix(),a.v)<1e-5;}}
 check(stable,"200000 updates 50000 switches finite rigid matrices");check(drift,"stability no drift or unexpected rotation including restoration");
 Camera baseline({0,0,0},-90,0),restored({0,0,0},-90,0);CameraController kb(baseline),kr(restored);
 kb.setCameraMode(CameraMode::Top);kr.setCameraMode(CameraMode::Top);kb.update(player,facing,center);kr.update(player,facing,center);kr.focusOnObject(restored.getPosition(), object);kr.restoreCamera();
 kb.setCameraMode(CameraMode::FirstPerson);kr.setCameraMode(CameraMode::FirstPerson);kb.update(player,facing,center);kr.update(player,facing,center);kb.rotateCamera(0,1);kr.rotateCamera(0,1);
 check(diff(baseline.getViewMatrix(),restored.getViewMatrix())<1e-5,"top restore preserves subsequent first-person rotation (hidden yaw)");
 results<<"TOP_ROTATION matrix_delta="<<diff(baseline.getViewMatrix(),restored.getViewMatrix())<<" up_delta="<<diff(baseline.getUp(),restored.getUp())<<"\n";
 // A valid top-down camera can carry roll; controller promises restoration of prior state.
 k.setCameraMode(CameraMode::Top);k.update(player,facing,center);c.setOrientation(25,-89);s=state(c,k);k.focusOnObject(c.getPosition(), object);k.restoreCamera();check(diff(c.getUp(),s.u)<1e-5,"custom orientation restore up");
}
#include "projection_checks.h"
int main(int argc,char** argv){
 bool captureAll=argc>1&&std::string(argv[1])=="--capture";
 std::filesystem::create_directories("screenshots");results.open("results.txt");numerical();projectionChecks();
 if(!glfwInit()){results<<"HARNESS ERROR glfwInit\n";return 2;}
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 GLFWwindow* w=glfwCreateWindow(960,600,"CameraController audit",nullptr,nullptr);if(!w){results<<"HARNESS ERROR window\n";return 2;}glfwMakeContextCurrent(w);
 if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){results<<"HARNESS ERROR GL loader\n";return 2;}
 results<<"GL "<<glGetString(GL_VERSION)<<" / "<<glGetString(GL_RENDERER)<<"\n";
 {
 GLuint p=program();glUseProgram(p);GLint matrix=glGetUniformLocation(p,"mvp"),tint=glGetUniformLocation(p,"tint");Mesh box(cube(),GL_TRIANGLES),lines(grid(),GL_LINES),xyz(axes(),GL_LINES);glEnable(GL_DEPTH_TEST);
 Camera c({0,2,6},-90,-12);CameraController k(c);int mode=1;bool horror=false,focus=false;std::array<bool,GLFW_KEY_LAST+1> held{};
 auto pressed=[&](int key){bool down=glfwGetKey(w,key)==GLFW_PRESS;bool edge=down&&!held[key];held[key]=down;return edge;};
 auto draw=[&](int width,int height,float time){glViewport(0,0,width,height);glClearColor(.04f,.06f,.09f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);auto shake=k.applyCameraShake(horror,time,12,.08f);auto view=c.getViewMatrix()*glm::translate(glm::mat4(1),-shake);auto pv=k.getProjectionMatrix(float(width)/height,{24,3,24})*view;auto render=[&](Mesh& mesh,glm::mat4 model,glm::vec3 color){auto m=pv*model;glUniformMatrix4fv(matrix,1,GL_FALSE,glm::value_ptr(m));glUniform3fv(tint,1,glm::value_ptr(color));mesh.draw();};render(lines,glm::mat4(1),{1,1,1});render(xyz,glm::mat4(1),{1,1,1});auto marker=[&](glm::vec3 pos,glm::vec3 color,glm::vec3 scale){render(box,glm::scale(glm::translate(glm::mat4(1),pos),scale),color);};if(k.getCameraMode()!=CameraMode::FirstPerson)marker(player+glm::vec3(0,.8f,0),{1,1,0},{.6f,1.6f,.6f});marker(object,{1,.1f,1},{1,2,1});marker({5,1,-5},{.1f,1,1},{2,2,2});marker({-7,1,5},{1,.3f,.1f},{2,2,2});glFinish();};
 std::ofstream matrices("matrices.csv");matrices<<"mode,stage";for(int j=0;j<16;j++)matrices<<",m"<<j;matrices<<"\n";
 if(captureAll){for(int i=0;i<5;i++){k.setCameraMode(CameraMode(i));k.update(player,facing,center);auto before=state(c,k);std::vector<unsigned char> pixelsBefore;for(int stage=0;stage<4;stage++){if(stage==1)k.focusOnObject(c.getPosition(), object);if(stage==2)k.restoreCamera();horror=stage==3;draw(960,600,.17f);auto v=c.getViewMatrix();matrices<<names[i]<<","<<stage;for(int col=0;col<4;col++)for(int row=0;row<4;row++)matrices<<","<<std::setprecision(9)<<v[col][row];matrices<<"\n";std::vector<unsigned char> px(960*600*3);glReadPixels(0,0,960,600,GL_RGB,GL_UNSIGNED_BYTE,px.data());if(stage==0)pixelsBefore=px;if(stage==2){check(px==pixelsBefore,std::string(names[i])+" screenshot identical after restore");check(diff(v,before.v)<1e-5,std::string(names[i])+" visual matrix identical after restore");}capture("screenshots/"+std::string(names[i])+"_"+std::to_string(stage)+".bmp",960,600);glfwSwapBuffers(w);glfwPollEvents();}}
 horror=false;center={0,1.5f,0};for(auto size:std::vector<glm::ivec2>{{960,600},{600,600},{600,960}}){glfwSetWindowSize(w,size.x,size.y);glfwPollEvents();int width,height;glfwGetFramebufferSize(w,&width,&height);for(int i=0;i<5;i++){k.setCameraMode(CameraMode(i));k.update(player,facing,center);draw(width,height,0);capture("screenshots/"+std::string(names[i])+"_"+std::to_string(width)+"x"+std::to_string(height)+".bmp",width,height);auto pv=k.getProjectionMatrix(float(width)/height,{24,3,24})*c.getViewMatrix();int inside=0;for(float x:{-12.f,12.f})for(float y:{0.f,3.f})for(float z:{-12.f,12.f}){auto q=pv*glm::vec4(x,y,z,1);if(q.w>0&&std::abs(q.x)<=q.w&&std::abs(q.y)<=q.w&&std::abs(q.z)<=q.w)inside++;}results<<"FRAMING "<<names[i]<<" "<<width<<"x"<<height<<" corners "<<inside<<"/8 (controller projection, scene bounds +/-12, y=0..3)\n";glfwSwapBuffers(w);}}
  Camera control({0,0,0},-90,0);CameraController kc(control);kc.setCameraMode(CameraMode::Top);kc.update(player,facing,center);
 k.setCameraMode(CameraMode::Top);k.update(player,facing,center);k.focusOnObject(c.getPosition(), object);k.restoreCamera();kc.setCameraMode(CameraMode::FirstPerson);k.setCameraMode(CameraMode::FirstPerson);kc.update(player,facing,center);k.update(player,facing,center);kc.rotateCamera(0,1);k.rotateCamera(0,1);
 auto bad=c;c=control;draw(1200,400,0);capture("screenshots/roll_control.bmp",1200,400);c=bad;draw(1200,400,0);capture("screenshots/roll_after_restore.bmp",1200,400);
 bool glok=true;for(int j=0;j<3000;j++){k.setCameraMode(CameraMode(j%5));k.update(player,facing,center);draw(1200,400,j/60.f);glok &=glGetError()==GL_NO_ERROR;if(j%100==0)glfwPollEvents();}check(glok,"3000 OpenGL frames no errors");
 }else{while(!glfwWindowShouldClose(w)){glfwPollEvents();for(int i=0;i<5;i++)if(pressed(GLFW_KEY_1+i)){mode=i;k.setCameraMode(CameraMode(i));}if(pressed(GLFW_KEY_E)){if(focus)k.restoreCamera();else k.focusOnObject(c.getPosition(), object);focus=!focus;}if(pressed(GLFW_KEY_H))horror=!horror;if(glfwGetKey(w,GLFW_KEY_ESCAPE))break;float dt=.05f;if(glfwGetKey(w,GLFW_KEY_W))player.z-=dt;if(glfwGetKey(w,GLFW_KEY_S))player.z+=dt;if(glfwGetKey(w,GLFW_KEY_A))player.x-=dt;if(glfwGetKey(w,GLFW_KEY_D))player.x+=dt;k.rotateCamera((glfwGetKey(w,GLFW_KEY_RIGHT)-glfwGetKey(w,GLFW_KEY_LEFT))*.5f,(glfwGetKey(w,GLFW_KEY_UP)-glfwGetKey(w,GLFW_KEY_DOWN))*.5f);k.update(player,facing,center);int width,height;glfwGetFramebufferSize(w,&width,&height);if(height>0)draw(width,height,float(glfwGetTime()));glfwSwapBuffers(w);}(void)mode;}
 glDeleteProgram(p);
 }
 glfwDestroyWindow(w);glfwTerminate();results<<"TOTAL passed="<<passed<<" failed="<<failed<<"\n";std::cout<<"passed="<<passed<<" failed="<<failed<<"\n";return failed?1:0;
}





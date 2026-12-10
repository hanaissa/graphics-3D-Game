// Reuse the camera harness geometry, framebuffer capture and numerical helpers.
#define main controllerHarnessMain
#include "../controller/audit.cpp"
#undef main
#include "../../../src/interface/CameraViewPanel.h"
void panelNumerical(){
 Camera c({0,2,6},-90,-12);CameraController k(c);CameraViewPanel panel(k);
 for(int m=0;m<5;m++){
  k.setCameraMode(CameraMode(m));
  for(int key='1';key<='4';key++)check(panel.isSelected(key)==(key==(m<2?'1':'0'+m)),std::string(names[m])+" selection key "+char(key));
  check(!panel.isSelected('x'),std::string(names[m])+" unknown key not selected");
  for(int key='1';key<='4';key++){
   k.setCameraMode(CameraMode(m));panel.handleInput(key);
   int expected=key=='1'?(m==0?1:m==1?0:1):key-'0';
   check(k.getCameraMode()==CameraMode(expected),std::string(names[m])+" input "+char(key));
  }
  k.setCameraMode(CameraMode(m));panel.handleInput('x');check(k.getCameraMode()==CameraMode(m),std::string(names[m])+" unknown input ignored");
  k.update(player,facing,center);k.focusOnObject(c.getPosition(), object);
  for(int key='1';key<='4';key++){panel.handleInput(key);check(k.getCameraMode()==CameraMode(m),std::string(names[m])+" focused input blocked "+char(key));}
  k.restoreCamera();check(k.getCameraMode()==CameraMode(m),std::string(names[m])+" mode restored");
 }
}
std::vector<unsigned char> pixels(int w,int h){std::vector<unsigned char> p(w*h*3);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,p.data());return p;}
int main(int argc,char**argv){
 bool numeric=argc>1&&std::string(argv[1])=="--numerical";
 results.open(numeric?"numerical-results.txt":"visual-results.txt");panelNumerical();
 if(numeric){results<<"TOTAL passed="<<passed<<" failed="<<failed<<"\n";return failed?1:0;}
 std::filesystem::create_directories("screenshots");
 if(!glfwInit())return 2;
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 GLFWwindow*w=glfwCreateWindow(960,600,"CameraViewPanel audit",nullptr,nullptr);if(!w)return 2;glfwMakeContextCurrent(w);
 if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))return 2;
 results<<"GL "<<glGetString(GL_VERSION)<<" / "<<glGetString(GL_RENDERER)<<"\n";
 {
 Camera c({0,2,6},-90,-12);CameraController k(c);CameraViewPanel panel(k);
 GLuint scene=program();Mesh box(cube(),GL_TRIANGLES),lines(grid(),GL_LINES),xyz(axes(),GL_LINES);
 int width=960,height=600;glfwGetFramebufferSize(w,&width,&height);glViewport(0,0,width,height);
 auto clear=[&](){glClearColor(.04f,.06f,.09f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);};
 clear();auto blank=pixels(width,height);panel.render();check(pixels(width,height)==blank,"render before initialize no-op");panel.cleanup();panel.cleanup();check(glGetError()==GL_NO_ERROR,"cleanup before initialize and repeated cleanup safe");
 glUseProgram(scene);glBindVertexArray(box.vao);glBindBuffer(GL_ARRAY_BUFFER,box.vbo);
 panel.initialize();GLuint panelVAO=0,panelVBO=0;for(GLuint id=1;id<64;id++){if(glIsVertexArray(id)&&id!=box.vao&&id!=lines.vao&&id!=xyz.vao)panelVAO=id;if(glIsBuffer(id)&&id!=box.vbo&&id!=lines.vbo&&id!=xyz.vbo)panelVBO=id;}check(panelVAO!=0&&panelVBO!=0,"initialize allocates VAO and VBO");GLint binding;glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&binding);check(GLuint(binding)==box.vao,"initialize preserves VAO binding");glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&binding);check(GLuint(binding)==box.vbo,"initialize preserves array buffer binding");
 check(glGetError()==GL_NO_ERROR,"initialize no OpenGL errors");
 panel.render();glGetIntegerv(GL_CURRENT_PROGRAM,&binding);GLuint panelProgram=0;for(GLuint id=1;id<64;id++)if(glIsProgram(id)&&id!=scene)panelProgram=id;check(panelProgram!=0&&glIsProgram(panelProgram),"initialize produces valid shader program");
 clear();panel.render();auto initial=pixels(width,height);panel.initialize();clear();panel.render();check(pixels(width,height)==initial,"repeated initialize renders identical output");
 for(int m=0;m<5;m++){
  k.setCameraMode(CameraMode(m));k.update(player,facing,{0,1.5f,0});clear();panel.render();auto p=pixels(width,height);
  for(int b=0;b<4;b++){
   float centers[]={-.7f,-.23f,.23f,.7f};int minx=width,maxx=-1,miny=height,maxy=-1;bool colorOK=true;int count=0;
   int er=(b==(m<2?0:m-1))?153:38,eg=(b==(m<2?0:m-1))?26:38;
   for(int y=0;y<height;y++)for(int x=0;x<width;x++){
    int at=(y*width+x)*3;
    if(std::abs(p[at]-er)<=1&&std::abs(p[at+1]-eg)<=1&&std::abs(p[at+2]-eg)<=1 && std::abs((2.f*(x+.5f)/width-1)-centers[b])<.23f){minx=std::min(minx,x);maxx=std::max(maxx,x);miny=std::min(miny,y);maxy=std::max(maxy,y);count++;}
   }
   int cx=int((centers[b]+1)*width/2),cy=int(.1f*height);int at=(cy*width+cx)*3;
   colorOK=std::abs(p[at]-er)<=1&&std::abs(p[at+1]-eg)<=1&&std::abs(p[at+2]-eg)<=1;
   check(colorOK,std::string(names[m])+" button "+std::to_string(b+1)+" highlight color");
   check(count>0&&std::abs(minx-(centers[b]-.2f+1)*width/2)<1.1f&&std::abs(maxx+1-(centers[b]+.2f+1)*width/2)<1.1f&&std::abs(miny-.055f*height)<1.1f&&std::abs(maxy+1-.145f*height)<1.1f,std::string(names[m])+" button "+std::to_string(b+1)+" bounds");
  }
  glEnable(GL_DEPTH_TEST);clear();glUseProgram(scene);
  auto pv=k.getProjectionMatrix(float(width)/height,{24,3,24})*c.getViewMatrix();
  auto draw=[&](Mesh& mesh,glm::mat4 model,glm::vec3 color){auto mat=pv*model;glUniformMatrix4fv(glGetUniformLocation(scene,"mvp"),1,GL_FALSE,glm::value_ptr(mat));glUniform3fv(glGetUniformLocation(scene,"tint"),1,glm::value_ptr(color));mesh.draw();};
  draw(lines,glm::mat4(1),{1,1,1});draw(xyz,glm::mat4(1),{1,1,1});
  for(auto pos:std::vector<glm::vec3>{object,{5,1,-5},{-7,1,5}})draw(box,glm::scale(glm::translate(glm::mat4(1),pos),glm::vec3(2)),{1,.2f,.7f});
  panel.render();capture(std::string("screenshots/")+names[m]+".bmp",width,height);glfwSwapBuffers(w);glfwPollEvents();
 }
 for(bool depth:{false,true}){
  if(depth)glEnable(GL_DEPTH_TEST);else glDisable(GL_DEPTH_TEST);
  glUseProgram(scene);glBindVertexArray(box.vao);glBindBuffer(GL_ARRAY_BUFFER,box.vbo);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
  GLint viewport[4];glGetIntegerv(GL_VIEWPORT,viewport);panel.render();
  check(bool(glIsEnabled(GL_DEPTH_TEST))==depth,"render preserves depth "+std::to_string(depth));
  glGetIntegerv(GL_CURRENT_PROGRAM,&binding);check(GLuint(binding)==scene,"render preserves program "+std::to_string(depth));
  glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&binding);check(GLuint(binding)==box.vao,"render preserves VAO "+std::to_string(depth));
  glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&binding);check(GLuint(binding)==box.vbo,"render preserves array buffer "+std::to_string(depth));
  GLint after[4];glGetIntegerv(GL_VIEWPORT,after);check(std::equal(viewport,viewport+4,after),"render preserves viewport "+std::to_string(depth));
  check(glIsEnabled(GL_BLEND),"render preserves blend enable "+std::to_string(depth));
 }
 glDisable(GL_BLEND);glUseProgram(0);panel.cleanup();check(!glIsProgram(panelProgram),"cleanup deletes shader program");check(!glIsVertexArray(panelVAO)&&!glIsBuffer(panelVBO),"cleanup deletes VAO and VBO");
 clear();panel.render();check(pixels(width,height)==blank,"render after cleanup no-op");panel.cleanup();check(glGetError()==GL_NO_ERROR,"cleanup twice no OpenGL errors");
 panel.initialize();k.setCameraMode(CameraMode::ThirdPerson);clear();panel.render();check(pixels(width,height)==initial,"reinitialize reproduces original framebuffer");
 bool cycles=true;for(int i=0;i<100;i++){glUseProgram(0);panel.cleanup();panel.initialize();panel.render();cycles &=glGetError()==GL_NO_ERROR;}check(cycles,"100 cleanup initialize render cycles no errors");glUseProgram(0);panel.cleanup();glDeleteProgram(scene);
 }
 glfwDestroyWindow(w);glfwTerminate();results<<"TOTAL passed="<<passed<<" failed="<<failed<<"\n";std::cout<<"passed="<<passed<<" failed="<<failed<<"\n";return failed?1:0;
}



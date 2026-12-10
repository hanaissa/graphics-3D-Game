// Reuse the camera harness geometry, framebuffer capture and numerical helpers.
#define main controllerHarnessMain
#include "../controller/audit.cpp"
#undef main
#include "../../../src/interface/CameraViewPanel.h"
#include <stb_image.h>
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
 results.open(numeric?"numerical-results.txt":"visual-results.txt");
 if(!glfwInit())return 2;
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 GLFWwindow*w=glfwCreateWindow(960,600,"CameraViewPanel audit",nullptr,nullptr);if(!w)return 2;glfwMakeContextCurrent(w);
 if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))return 2;
 panelNumerical();
 if(numeric){results<<"TOTAL passed="<<passed<<" failed="<<failed<<"\n";glfwDestroyWindow(w);glfwTerminate();return failed?1:0;}
 std::filesystem::create_directories("screenshots");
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
 // Capture each selection against the same background for image tint checks.
 std::array<std::vector<unsigned char>,5> buttonViews;
 for(int m=0;m<5;m++){
  k.setCameraMode(CameraMode(m));clear();panel.render();buttonViews[m]=pixels(width,height);
 }
 // Expected visible bounds come from the authored PNG alpha, not a solid quad.
 struct ArtworkBounds{int minx,miny,maxx,maxy,w,h;std::vector<unsigned char> alpha;};
 std::array<ArtworkBounds,4> artwork;
 const char* images[]={"player.png","top.png","front.png","side.png"};
 for(int b=0;b<4;b++){
  int w,h,channels;auto image=stbi_load((std::string(PROJECT_ROOT)+"/assets/interface/camera/"+images[b]).c_str(),&w,&h,&channels,4);
  if(!image)throw std::runtime_error("Cannot read button artwork");
  ArtworkBounds a{w,h,-1,-1,w,h,{}};
  a.alpha.resize(w*h);for(int i=0;i<w*h;i++)a.alpha[i]=image[i*4+3];
  for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(image[(y*w+x)*4+3]>16){a.minx=std::min(a.minx,x);a.maxx=std::max(a.maxx,x);a.miny=std::min(a.miny,y);a.maxy=std::max(a.maxy,y);}
  stbi_image_free(image);artwork[b]=a;
 }
 for(int m=0;m<5;m++){
  k.setCameraMode(CameraMode(m));k.update(player,facing,{0,1.5f,0});clear();panel.render();auto p=pixels(width,height);
  for(int b=0;b<4;b++){
   // At 960x600 the current 3:1 artwork quads are 101.25x33.75 pixels.
   float cx=293.25f+124.5f*b,cy=30.f,qw=101.25f,qh=33.75f;
   int minx=width,maxx=-1,miny=height,maxy=-1,count=0,highlightPixels=0;bool colorOK=true;
   const auto& lit=buttonViews[b==0?0:b+1];
   const auto& dim=buttonViews[b==0?2:0];
   bool selected=b==(m<2?0:m-1);
   for(int y=0;y<height;y++)for(int x=int(cx-qw/2)-2;x<=int(cx+qw/2)+2;x++){
    int at=(y*width+x)*3,change=0;
    for(int channel=0;channel<3;channel++){
     change=std::max(change,std::abs(int(p[at+channel])-int(blank[at+channel])));
     if(int(lit[at+channel])-int(dim[at+channel])>8){
      highlightPixels++;
      int expected=selected?lit[at+channel]:dim[at+channel];
      colorOK &=std::abs(int(p[at+channel])-expected)<=1;
      // Unselected artwork is tinted to 72%, retaining the same alpha blend.
      const auto& image=artwork[b];
      float tx=((x+.5f-(cx-qw/2))/qw)*image.w-.5f;
      float ty=(1-(y+.5f-(cy-qh/2))/qh)*image.h-.5f;
      int x0=int(std::floor(tx)),y0=int(std::floor(ty));
      float fx=tx-x0,fy=ty-y0;
      auto alpha=[&](int sx,int sy){return image.alpha[std::clamp(sy,0,image.h-1)*image.w+std::clamp(sx,0,image.w-1)]/255.f;};
      float opacity=(1-fy)*((1-fx)*alpha(x0,y0)+fx*alpha(x0+1,y0))
          +fy*((1-fx)*alpha(x0,y0+1)+fx*alpha(x0+1,y0+1));
      float expectedDim=.72f*lit[at+channel]+.28f*blank[at+channel]*(1-opacity);
      colorOK &=std::abs(dim[at+channel]-expectedDim)<=2;
     }
    }
    if(change>3){minx=std::min(minx,x);maxx=std::max(maxx,x);miny=std::min(miny,y);maxy=std::max(maxy,y);count++;}
   }
   check(colorOK&&highlightPixels>20,std::string(names[m])+" button "+std::to_string(b+1)+" artwork highlight");
   const auto& a=artwork[b];
   float left=cx-qw/2+qw*a.minx/a.w,right=cx-qw/2+qw*(a.maxx+1)/a.w;
   float bottom=cy+qh/2-qh*(a.maxy+1)/a.h,top=cy+qh/2-qh*a.miny/a.h;
   check(count>0&&std::abs(minx-left)<2&&std::abs(maxx+1-right)<2&&std::abs(miny-bottom)<2&&std::abs(maxy+1-top)<2,std::string(names[m])+" button "+std::to_string(b+1)+" artwork bounds");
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



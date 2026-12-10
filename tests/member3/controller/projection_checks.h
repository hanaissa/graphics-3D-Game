// Tests only: independent clip-space and matrix contract checks.
#include <limits>
bool finiteProjection(glm::mat4 m){for(int c=0;c<4;c++)for(int r=0;r<4;r++)if(!std::isfinite(m[c][r]))return false;return true;}
bool clipInside(glm::vec4 q){return q.w>0 && std::abs(q.x)<=q.w+1e-4f && std::abs(q.y)<=q.w+1e-4f && std::abs(q.z)<=q.w+1e-4f;}
void projectionChecks(){
 int startPass=passed,startFail=failed;
 Camera c({0,2,6},-90,-12);CameraController k(c);
 const float aspects[]={1.6f,1.f,.625f};
 const glm::vec3 sizes[]={{24,3,24},{6,10,4},{4,2,28}};
 for(int mode=0;mode<5;mode++)for(float aspect:aspects){
  k.setCameraMode(CameraMode(mode));k.update(player,facing,{0,1.5f,0});
  std::string n=std::string("projection ")+names[mode]+" aspect="+std::to_string(aspect);
  auto before=state(c,k);auto p=k.getProjectionMatrix(aspect,{24,3,24});
  check(finiteProjection(p),n+" finite");
  check(std::abs(p[1][1]/p[0][0]-aspect)<1e-5f,n+" preserves pixel aspect");
  if(mode<2)check(diff(p,glm::perspective(glm::radians(45.f),aspect,.1f,100.f))<1e-6f,n+" 45-degree perspective");
  else {
   check(p[3][3]==1 && p[2][3]==0,n+" orthographic");
   for(auto size:sizes){auto mat=k.getProjectionMatrix(aspect,size);bool inside=true;
    for(float x:{-1.f,1.f})for(float y:{-1.f,1.f})for(float z:{-1.f,1.f})inside &=clipInside(mat*c.getViewMatrix()*glm::vec4(glm::vec3(0,1.5f,0)+size*glm::vec3(x,y,z)*.5f,1));
    check(inside,n+" all 8 scene corners size="+std::to_string(size.x)+","+std::to_string(size.y)+","+std::to_string(size.z));
    float w=mode==4?size.z:size.x,h=mode==2?size.z:size.y;
    check(2/mat[0][0]>=w*1.1f-1e-4f && 2/mat[1][1]>=h*1.1f-1e-4f,n+" 10 percent framing margin");
   }
  }
  auto depth=[&](float d){auto q=p*glm::vec4(0,0,-d,1);return q.z/q.w;};
  check(std::abs(depth(.1f)+1)<1e-4f && std::abs(depth(100.f)-1)<1e-4f,n+" near=.1 far=100 endpoints");
  check(depth(.05f)<-1 && depth(101.f)>1,n+" rejects outside clipping planes");
  k.focusOnObject(c.getPosition(), object);auto focused=k.getProjectionMatrix(aspect,{24,3,24});
  check(diff(focused,glm::perspective(glm::radians(45.f),aspect,.1f,100.f))<1e-6f,n+" focus perspective");
  auto q=focused*c.getViewMatrix()*glm::vec4(object,1);check(std::abs(q.x/q.w)<1e-5f && std::abs(q.y/q.w)<1e-5f && clipInside(q),n+" focused target centered and visible");
  k.setCameraMode(CameraMode((mode+1)%5));k.update({50,0,0},facing,center);
  check(diff(focused,k.getProjectionMatrix(aspect,{24,3,24}))==0,n+" focus projection stable under blocked changes");
  k.restoreCamera();check(diff(p,k.getProjectionMatrix(aspect,{24,3,24}))==0 && diff(before.v,c.getViewMatrix())==0,n+" restores projection and view");
 }
 // Invalid aspect and active orthographic dimensions must throw std::invalid_argument.
 float nan=std::numeric_limits<float>::quiet_NaN(),inf=std::numeric_limits<float>::infinity();
 for(int mode=0;mode<5;mode++){
  k.setCameraMode(CameraMode(mode));
  for(float aspect:{0.f,-1.f,nan,inf}){bool rejected=false;glm::mat4 p(0);try{p=k.getProjectionMatrix(aspect,{24,3,24});}catch(const std::invalid_argument&){rejected=true;}catch(...){rejected=false;}
   check(rejected,std::string("invalid_argument ")+names[mode]+" aspect="+std::to_string(aspect));}
  for(auto size:std::vector<glm::vec3>{{0,0,0},{-24,-3,-24},{nan,nan,nan},{inf,inf,inf}}){bool rejected=false;glm::mat4 p(0);try{p=k.getProjectionMatrix(1.6f,size);}catch(const std::invalid_argument&){rejected=true;}catch(...){rejected=false;}
   check(mode>=2 ? rejected : (!rejected && finiteProjection(p)&&p[0][0]>0&&p[1][1]>0&&std::abs(glm::determinant(p))>1e-10f),std::string(mode>=2 ? "invalid_argument " : "perspective ignores scene size ")+names[mode]+" size="+std::to_string(size.x));}
 }
 results<<"PROJECTION_TOTAL passed="<<passed-startPass<<" failed="<<failed-startFail<<"\n";
}


#include "Camera.h"
#include <cmath>
#include <iostream>
#include <limits>
int pass=0,fail=0;
bool finite(glm::vec3 v){return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);}
bool finite(glm::mat4 m){for(int i=0;i<4;i++)for(int j=0;j<4;j++)if(!std::isfinite(m[i][j]))return false;return true;}
bool near(glm::vec3 a,glm::vec3 b,float e=0.002f){return glm::length(a-b)<e;}
bool valid(const Camera& c){return finite(c.getViewMatrix())&&finite(c.getUp())&&finite(c.getNormalizedDirection())&&std::abs(glm::length(c.getUp())-1)<0.002f&&std::abs(glm::dot(c.getUp(),c.getNormalizedDirection()))<0.002f;}
void test(const char* name,bool ok){std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';ok?++pass:++fail;}
int main(){
 Camera c({0,2,8},-73,-13),saved=c;
 bool stable=true;
 for(int i=0;i<1000;i++){
  c.setTopView({0,1,0},18);stable&=valid(c);
  c.setFrontView({0,1,0},19);stable&=valid(c);
  c.setSideView({0,1,0},19);stable&=valid(c);
  c.lookAtTarget({-3,1,-3});stable&=valid(c);
  c=saved;c.updateFirstPerson({float(i%10),0,6},1.6f);stable&=valid(c)&&near(c.getNormalizedDirection(),saved.getNormalizedDirection());
 }
 test("1000 cycles fixed views/focus/saved navigation finite",stable);
 for(float h:{0.0f,-1.0f,-100.0f}){c=saved;c.setTopView({0,0,0},h);test("nonpositive top height preserves pose",near(c.getPosition(),saved.getPosition())&&near(c.getTarget(),saved.getTarget())&&valid(c));}
 for(float sign:{-1.0f,1.0f}){
  for(float x:{0.0f,0.000001f,0.0001f,0.01f}){
   c=Camera({0,0,0},-90,0);c.lookAtTarget({x,sign,0});
   test("exact/nearly vertical look has finite orthonormal basis",valid(c));
   auto d=c.getNormalizedDirection(),u=c.getUp();c.rotate(0,0);
   std::cout<<"DETAIL vertical x="<<x<<" sign="<<sign<<" dirDot="<<glm::dot(d,c.getNormalizedDirection())<<" upDot="<<glm::dot(u,c.getUp())<<'\n';
   test("vertical look to zero rotation preserves roll within 2 degrees",glm::dot(u,c.getUp())>std::cos(glm::radians(2.0f)));
  }
 }
 c=Camera({0,0,0},-90,0);c.lookAtTarget({0,1,0});c.setPosition({0,0,0});
 auto u=c.getUp();c.rotateRight(60,0.001f);
 test("exact vertical look to tiny yaw has no roll flip",glm::dot(u,c.getUp())>0.99f);
 bool angles=true;
 for(int yaw=-170;yaw<=170;yaw+=17)for(int pitch=-80;pitch<=80;pitch+=10){
  c=Camera({0,0,0},float(yaw),float(pitch));auto d=c.getNormalizedDirection();c.lookAtTarget(d*10.0f);c.rotate(0,0);angles&=near(d,c.getNormalizedDirection())&&valid(c);
 }
 test("357 nonvertical yaw/pitch roundtrips",angles);
 test("parallel right finite zero fallback",finite(c.calculateRight({0,1,0},{0,1,0}))&&near(c.calculateRight({0,1,0},{0,1,0}),{0,0,0}));
 test("parallel up finite zero fallback",finite(c.calculateUp({0,0,-1},{0,0,-1})));
 test("nearly parallel right finite",finite(c.calculateRight({0.0000001f,1,0},{0,1,0})));
 bool drift=true; c=Camera({0,0,0},-90,0);c.updateThirdPerson({1,0,2},6,3,1,{0,0,-1});auto pos=c.getPosition(),tar=c.getTarget();
 for(int i=0;i<100000;i++){c.updateThirdPerson({1,0,2},6,3,1,{0,0,-1});drift&=near(pos,c.getPosition())&&near(tar,c.getTarget())&&valid(c);}
 test("100000 stationary third person updates no drift",drift);
 bool move=true;
 for(int i=0;i<1000;i++){glm::vec3 p(float(i)*0.01f,0,6);c.updateThirdPerson(p,6,3,1,{0,0,-1});move&=near(c.getPosition()-p,{0,3,6})&&valid(c);}
 test("moving third person constant normalized offset",move);
 c.updateThirdPerson({0,0,0},6,3,1,{0,0,-2});
 test("nonunit third person finite and scales caller vector",near(c.getPosition(),{0,3,12})&&valid(c));
 c.updateThirdPerson({0,0,0},6,3,1,{0,0,0});test("zero third person direction finite vertical follow",near(c.getPosition(),{0,3,0})&&valid(c));
 bool shake=true;c=saved;pos=c.getPosition();
 for(int i=0;i<=216000;i++){float t=float(i)*0.1f;auto offset=c.calculateShakeOffset(t,18,0.08f);Camera rendered=c;rendered.setPosition(pos+offset);rendered.lookAtTarget(c.getTarget()+offset);shake&=finite(offset)&&glm::length(offset)<0.0801f&&near(c.getPosition(),pos)&&valid(rendered);}
 test("six simulated hours shake bounded, finite, no base displacement",shake);
 Camera reference({0,2,8},-90,-10);reference.rotateRight(30,10);
 for(int fps:{30,60,144,240}){c=Camera({0,2,8},-90,-10);for(int i=0;i<fps*10;i++)c.rotateRight(30,1.0f/fps);test("10 seconds rotation at simulated FPS matches reference",near(c.getNormalizedDirection(),reference.getNormalizedDirection()));}
 // Invalid inputs are diagnostics, not silently reclassified as valid API contracts.
 c=saved;c.setPosition({std::numeric_limits<float>::infinity(),0,0});std::cout<<"INPUT-CONTRACT infinity position finiteView="<<finite(c.getViewMatrix())<<'\n';
 c=saved;std::cout<<"INPUT-CONTRACT zero aspect finiteProjection="<<finite(c.getPerspectiveMatrix(60,0,0.1f,100))<<'\n';
 c=Camera({100000000,100000000,100000000},-90,0);std::cout<<"RANGE-LIMIT position 1e8 finiteView="<<finite(c.getViewMatrix())<<'\n';
 std::cout<<pass<<" passed, "<<fail<<" failed\n";return fail?1:0;
}

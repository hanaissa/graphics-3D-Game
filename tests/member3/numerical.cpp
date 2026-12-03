#include "Camera.h"
#include <cmath>
#include <iostream>
#include <string>

namespace {
int passed = 0, failed = 0;
bool near(float a, float b, float e = 0.0002f) { return std::abs(a-b) < e; }
bool near(glm::vec3 a, glm::vec3 b, float e = 0.0002f) { return glm::length(a-b) < e; }
bool finite(glm::vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
bool finite(glm::mat4 m) {
    for (int c=0;c<4;++c) for (int r=0;r<4;++r) if (!std::isfinite(m[c][r])) return false;
    return true;
}
bool basis(const Camera& c) {
    return finite(c.getViewMatrix()) && near(glm::length(c.getNormalizedDirection()),1) &&
        near(glm::length(c.getUp()),1) && near(glm::dot(c.getNormalizedDirection(),c.getUp()),0);
}
void check(const std::string& name, bool result) {
    std::cout << (result ? "PASS " : "FAIL ") << name << '\n';
    result ? ++passed : ++failed;
}
}
int main() {
    Camera c({0,0,0},-90,0);
    check("constructor direction and orthonormal view", near(c.getNormalizedDirection(),{0,0,-1}) && basis(c));
    check("direction/right/up helpers on valid input", near(c.calculateDirection(-90,0),{0,0,-1}) && near(c.calculateRight({0,0,-1},{0,1,0}),{1,0,0}) && near(c.calculateUp({1,0,0},{0,0,-1}),{0,1,0}));
    c.setPosition({2,3,4});
    check("setPosition preserves heading", near(c.getTarget(),{2,3,3}));
    c.updateFirstPerson({1,0,2},1.6f);
    check("first person eye height", near(c.getPosition(),{1,1.6f,2}) && basis(c));
    c.updateThirdPerson({1,0,2},6,3,1,{0,0,-1});
    check("third person placement and target", near(c.getPosition(),{1,3,8}) && near(c.getTarget(),{1,1,2}) && basis(c));
    c.setFrontView({0,1,0},10);
    check("front view", near(c.getPosition(),{0,1,10}) && near(c.getNormalizedDirection(),{0,0,-1}) && basis(c));
    c.setSideView({0,1,0},10);
    check("side view", near(c.getPosition(),{10,1,0}) && near(c.getNormalizedDirection(),{-1,0,0}) && basis(c));
    c.setTopView({0,1,0},10);
    check("top view finite vertical basis", near(c.getPosition(),{0,11,0}) && near(c.getNormalizedDirection(),{0,-1,0}) && basis(c));
    c.setOrientation(-90,0);
    c.rotateRight(60,0.5f); c.rotateLeft(60,0.5f);
    c.rotateUp(60,0.5f); c.rotateDown(60,0.5f);
    check("four time based rotation helpers", near(c.getNormalizedDirection(),{0,0,-1}));
    Camera a({0,0,0},-90,0), b=a;
    a.rotateRight(60,1); for(int i=0;i<100;++i) b.rotateRight(60,0.01f);
    check("rotation independent of time partition", near(a.getNormalizedDirection(),b.getNormalizedDirection()));
    c.setOrientation(-90,1000);
    check("pitch clamp", basis(c) && c.getNormalizedDirection().y < 1 && c.getNormalizedDirection().y > 0.99f);
    c.setOrientation(-90,0);
    c.lookAtTarget(c.getPosition()+glm::vec3(3,2,-4));
    check("lookAtTarget points at object", near(c.getNormalizedDirection(),glm::normalize(glm::vec3(3,2,-4))) && basis(c));
    auto before=c.getNormalizedDirection(); c.rotate(0,0);
    check("lookAtTarget synchronizes navigation angles", near(c.getNormalizedDirection(),before));
    before=c.getTarget(); c.lookAtTarget(c.getPosition());
    check("coincident lookAtTarget safely preserves target", near(c.getTarget(),before) && basis(c));
    for(float sign : {-1.0f,1.0f}) {
        c.lookAtTarget(c.getPosition()+glm::vec3(0,sign*10,0));
        check(sign<0 ? "parallel downward look target" : "parallel upward look target", basis(c));
    }
    c.setOrientation(-90,0); c.setTopView({0,0,0},10);
    c.rotateRight(60,0.01f);
    check("top view to raw rotation continuity (less than 2 degrees)",
          glm::dot(c.getNormalizedDirection(),glm::vec3(0,-1,0)) > std::cos(glm::radians(2.0f)));
    c.setOrientation(-90,0); c.setFrontView({0,0,0},10); c.rotateRight(60,0.01f);
    check("front view to rotation continuity", glm::dot(c.getNormalizedDirection(),glm::vec3(0,0,-1)) > 0.999f);
    c.setSideView({0,0,0},10); c.rotateRight(60,0.01f);
    check("side view to rotation continuity", glm::dot(c.getNormalizedDirection(),glm::vec3(-1,0,0)) > 0.999f);
    auto p=c.getPerspectiveMatrix(90,2,1,11);
    auto ndc=[&](glm::vec4 v){auto q=p*v;return glm::vec3(q)/q.w;};
    check("perspective scales and clipping planes", finite(p) && near(p[0][0],0.5f) && near(p[1][1],1) && near(ndc({0,0,-1,1}).z,-1) && near(ndc({0,0,-11,1}).z,1));
    auto o=c.getOrthographicMatrix(-4,4,-2,2,1,11);
    check("orthographic extents and clipping planes", finite(o) && near(glm::vec3(o*glm::vec4(-4,-2,-1,1)),{-1,-1,-1}) && near(glm::vec3(o*glm::vec4(4,2,-11,1)),{1,1,1}));
    auto base=c.getPosition();auto offset=c.calculateShakeOffset(1.25f,12,0.1f);
    check("shake total time deterministic, bounded, does not mutate position", near(offset,c.calculateShakeOffset(1.25f,12,0.1f)) && near(glm::length(offset),0.1f) && near(offset.z,0) && near(c.getPosition(),base));
    Camera shaken=c; shaken.setPosition(base+offset);
    check("shake reset without accumulated displacement", near(c.getPosition(),base) && near(shaken.getPosition()-base,offset));
    check("calculateRight zero input finite", finite(c.calculateRight({0,0,0},{0,1,0})));
    check("calculateRight parallel input finite", finite(c.calculateRight({0,1,0},{0,1,0})));
    check("calculateUp zero input finite", finite(c.calculateUp({0,0,0},{0,0,-1})));
    Camera zero({0,0,0},-90,0);
    auto zeroPosition=zero.getPosition(), zeroTarget=zero.getTarget(), zeroUp=zero.getUp();
    zero.setTopView({0,0,0},0);
    check("zero height top view preserves previous valid state", near(zero.getPosition(),zeroPosition) && near(zero.getTarget(),zeroTarget) && near(zero.getUp(),zeroUp) && basis(zero));
    check("zero height top view finite", finite(zero.getViewMatrix()));
    Camera frontZero({0,0,0},-90,0); frontZero.setFrontView({0,0,0},0);
    check("zero distance front view finite", basis(frontZero));
    Camera sideZero({0,0,0},-90,0); sideZero.setSideView({0,0,0},0);
    check("zero distance side view finite", basis(sideZero));
    Camera thirdZero({0,0,0},-90,0); thirdZero.updateThirdPerson({0,0,0},0,1,1,{0,0,0});
    check("coincident third person target finite", basis(thirdZero));
    Camera saved({0,1.6f,3},-70,-10); c=saved; c.setTopView({0,0,0},10); c=saved; c.updateFirstPerson({2,0,2},1.6f);
    check("harness saved navigation restore", near(c.getNormalizedDirection(),saved.getNormalizedDirection()) && basis(c));
    Camera nonunit({0,0,0},-90,0); nonunit.updateThirdPerson({0,0,0},6,3,1,{0,0,-2});
    std::cout << "NOTE non-unit playerFront produces horizontal distance " << nonunit.getPosition().z << " for requested 6 (caller must normalize).\n";
    std::cout << passed << " passed, " << failed << " failed\n";
    return failed ? 1 : 0;
}

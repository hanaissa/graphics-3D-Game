#include "Model.h"
#include "lighting/LightingManager.h"
#include "lighting/AlphabetLightController.h"
#include <GLFW/glfw3.h>
#include "Camera.h"
#include <glm/gtc/matrix_transform.hpp>
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../../member3/vendor/glfw/deps/stb_image_write.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <iterator>
#include <limits>

constexpr int W=900,H=900;
Camera camera({2.0f,1.3f,3.3f},-90,0);
int mode=4;
bool farPoint=false,spotAway=false;
float outerAngle=18;
float coneFeather=4;
bool secondPoint=false;
glm::vec3 specularEyeOffset(0);
const char* modeName(){const char* names[]={"OFF","DIRECTIONAL","POINT","SPOT","COMBINED","TEXTURE"};return names[mode];}
void resetCamera(){camera.setPosition({2.0f,1.3f,3.3f});camera.lookAtTarget({0,.8f,0});}
void key(GLFWwindow* window,int k,int,int action,int){
    if(action!=GLFW_PRESS)return;
    if(k==GLFW_KEY_ESCAPE)glfwSetWindowShouldClose(window,1);
    if(k>=GLFW_KEY_0&&k<=GLFW_KEY_5)mode=k-GLFW_KEY_0;
    if(k==GLFW_KEY_P)farPoint=!farPoint;
    if(k==GLFW_KEY_F)spotAway=!spotAway;
    if(k==GLFW_KEY_LEFT_BRACKET)outerAngle=std::max(7.f,outerAngle-2);
    if(k==GLFW_KEY_RIGHT_BRACKET)outerAngle=std::min(35.f,outerAngle+2);
    if(k==GLFW_KEY_R){resetCamera();mode=4;farPoint=false;spotAway=false;outerAngle=18;}
}
void input(GLFWwindow* w,float dt){
    if(glfwGetKey(w,GLFW_KEY_LEFT)==GLFW_PRESS)camera.rotateLeft(45,dt);
    if(glfwGetKey(w,GLFW_KEY_RIGHT)==GLFW_PRESS)camera.rotateRight(45,dt);
    if(glfwGetKey(w,GLFW_KEY_UP)==GLFW_PRESS)camera.rotateUp(45,dt);
    if(glfwGetKey(w,GLFW_KEY_DOWN)==GLFW_PRESS)camera.rotateDown(45,dt);
    auto front=camera.getNormalizedDirection();auto right=glm::normalize(glm::cross(front,glm::vec3(0,1,0)));
    glm::vec3 delta(0);
    if(glfwGetKey(w,GLFW_KEY_W)==GLFW_PRESS)delta+=front;
    if(glfwGetKey(w,GLFW_KEY_S)==GLFW_PRESS)delta-=front;
    if(glfwGetKey(w,GLFW_KEY_D)==GLFW_PRESS)delta+=right;
    if(glfwGetKey(w,GLFW_KEY_A)==GLFW_PRESS)delta-=right;
    if(glfwGetKey(w,GLFW_KEY_E)==GLFW_PRESS)delta.y+=1;
    if(glfwGetKey(w,GLFW_KEY_Q)==GLFW_PRESS)delta.y-=1;
    if(glm::length(delta)>0)camera.setPosition(camera.getPosition()+glm::normalize(delta)*dt*1.4f);
}
void checkGL(){GLenum e=glGetError();if(e!=GL_NO_ERROR)throw std::runtime_error("OpenGL error "+std::to_string(e));}
using stranger_things::Light;
using stranger_things::LightingManager;

void lights(const stranger_things::ShaderProgram& shader, glm::vec3 direction)
{
    LightingManager lighting;
    Light directional;
    directional.enabled = mode == 1 || mode == 4;
    directional.direction = direction;
    directional.ambient = glm::vec3(.07f);
    directional.diffuse = glm::vec3(.55f);
    lighting.setDirectionalLight(directional);

    Light point;
    point.enabled = mode == 2 || mode == 4;
    point.position = {0, .85f, farPoint ? 4.f : .8f};
    point.ambient = glm::vec3(0);
    point.diffuse = {1.2f, 1.05f, .85f};
    point.linear = .35f;
    point.quadratic = .44f;
    lighting.addPointLight(point);
    if (secondPoint) {
        point.position = {.6f, 1.3f, 1.f};
        point.diffuse = {.15f, .25f, .55f};
        point.specular = glm::vec3(0);
        lighting.addPointLight(point);
    }

    Light spot;
    spot.enabled = mode == 3 || mode == 4;
    spot.position = {0, .85f, 1.8f};
    spot.direction = spotAway ? glm::vec3(1, 0, 0) : glm::vec3(0, 0, -1);
    spot.ambient = glm::vec3(0);
    spot.diffuse = glm::vec3(1);
    spot.specular = glm::vec3(.5f);
    spot.innerAngleDegrees = outerAngle - coneFeather;
    spot.outerAngleDegrees = outerAngle;
    lighting.setSpotLight(spot);
    lighting.upload(shader);
    shader.setBool("textureOnly", mode == 5);
}
std::vector<unsigned char> render(const stranger_things::ShaderProgram& s,const Model& model,int width,int height,glm::vec3 direction={-.5f,-.7f,-1.f},bool transformed=false,bool readback=true, const LightingManager* overrideLights=nullptr){
    glViewport(0,0,width,height);glClearColor(.025f,.03f,.045f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    s.use();
    if (overrideLights) { overrideLights->upload(s); s.setBool("textureOnly", false); }
    else { lights(s,direction); }
    s.setVec3("viewPos",camera.getPosition()+specularEyeOffset);s.setMat4("view",camera.getViewMatrix());
    s.setMat4("projection",camera.getPerspectiveMatrix(40,float(width)/height,.05f,100));
    auto transform=glm::mat4(1);
    if(transformed)transform=glm::scale(glm::rotate(transform,.4f,glm::vec3(0,1,0)),glm::vec3(.8f,1.1f,.65f));
    s.setMat4("model",transform);model.Draw(s);checkGL();
    if(!readback)return {};
    std::vector<unsigned char> pixels(size_t(width)*height*3);
    glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());checkGL();return pixels;
}
void save(const std::string& name,const std::vector<unsigned char>& pixels,int w,int h){
    std::vector<unsigned char> flipped(pixels.size());
    for(int y=0;y<h;y++)std::memcpy(flipped.data()+size_t(y)*w*3,pixels.data()+size_t(h-y-1)*w*3,size_t(w)*3);
    auto path=std::string(OUTPUT_DIR)+"/"+name+".png";
    if(!stbi_write_png(path.c_str(),w,h,3,flipped.data(),w*3))throw std::runtime_error("Capture failed: "+path);
}
double difference(const std::vector<unsigned char>& a,const std::vector<unsigned char>& b){
    double sum=0;for(size_t i=0;i<a.size();i++)sum+=std::abs(int(a[i])-int(b[i]));return sum/a.size();
}
double energy(const std::vector<unsigned char>& lit,const std::vector<unsigned char>& off){
    double sum=0;for(size_t i=0;i<lit.size();i++)sum+=std::max(0,int(lit[i])-int(off[i]));return sum/lit.size();
}
size_t coverage(const std::vector<unsigned char>& lit,const std::vector<unsigned char>& off){
    size_t count=0;for(size_t i=0;i<lit.size();i+=3)if(int(lit[i])+lit[i+1]+lit[i+2]>int(off[i])+off[i+1]+off[i+2]+15)count++;return count;
}
void require(bool value,const char* description){std::cout<<(value?"PASS ":"FAIL ")<<description<<'\n';if(!value)throw std::runtime_error(description);}
void audit(const stranger_things::ShaderProgram& shader,Model& model){
    shader.use();
    GLint program = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    require(program != 0, "production shader program bound");
    shader.setBool("dirEnabled", true);
    shader.setInt("material.texture_diffuse1", 2);
    shader.setFloat("material.shininess", 19.f);
    shader.setVec3("viewPos", {1.f, 2.f, 3.f});
    glm::mat4 matrix(1.f);
    matrix[3][0] = 4.f;
    shader.setMat4("model", matrix);
    GLint enabled = 0, sampler = 0;
    GLfloat shine = 0, eye[3]{}, transform[16]{};
    glGetUniformiv(program, glGetUniformLocation(program, "dirEnabled"), &enabled);
    glGetUniformiv(program, glGetUniformLocation(program, "material.texture_diffuse1"), &sampler);
    glGetUniformfv(program, glGetUniformLocation(program, "material.shininess"), &shine);
    glGetUniformfv(program, glGetUniformLocation(program, "viewPos"), eye);
    glGetUniformfv(program, glGetUniformLocation(program, "model"), transform);
    require(enabled == 1 && sampler == 2 && shine == 19.f &&
            eye[0] == 1.f && eye[1] == 2.f && eye[2] == 3.f &&
            std::equal(transform, transform + 16, &matrix[0][0]), "five uniform setters read back correctly");

    const std::string vertex = std::string(SHADER_DIR) + "/world.vert";
    const std::string invalid = std::string(OUTPUT_DIR) + "/invalid.frag";
    const std::string mismatch = std::string(OUTPUT_DIR) + "/mismatch.frag";
    std::ofstream(invalid) << "#version 330 core\ninvalid GLSL\n";
    std::ofstream(mismatch) << "#version 330 core\nin vec4 FragPos; out vec4 color; void main(){color=FragPos;}\n";
    const auto rejects = [&](const std::string& path, const std::string& expected) {
        try {
            stranger_things::ShaderProgram rejected(vertex, path);
        } catch (const std::runtime_error& error) {
            require(std::string(error.what()).find(expected) != std::string::npos, expected.c_str());
            return;
        }
        require(false, expected.c_str());
    };
    rejects(vertex + ".missing", "Cannot read shader file");
    rejects(invalid, "Shader compilation failed");
    rejects(mismatch, "Shader linking failed");

    GLint temporary = 0;
    {
        stranger_things::ShaderProgram disposable(vertex, std::string(SHADER_DIR) + "/world.frag");
        disposable.use();
        glGetIntegerv(GL_CURRENT_PROGRAM, &temporary);
        shader.use();
    }
    require(!glIsProgram(temporary), "program released with the context alive");
    checkGL();
    auto capture=[&](const char* name){auto p=render(shader,model,W,H);save(name,p,W,H);return p;};
    mode=0;auto off=capture("00_off");mode=5;auto texture=capture("01_diffuse_texture");require(energy(texture,off)>1,"imported diffuse texture contributes visible pixels");
    LightingManager updates;
    const auto managerFrame = [&] {
        return render(shader, model, W, H, {0, -1, 0}, false, true, &updates);
    };
    require(difference(managerFrame(), off) == 0, "new manager disables all lights");
    Light light;
    light.position = {0, .85f, .8f};
    light.ambient = glm::vec3(0);
    light.diffuse = {.8f, .2f, .1f};
    for (std::size_t i = 0; i < LightingManager::MaxPointLights; ++i) {
        light.enabled = i == LightingManager::MaxPointLights - 1;
        require(updates.addPointLight(light), "point slot accepted");
    }
    require(!updates.addPointLight(light) &&
            !updates.updatePointLight(LightingManager::MaxPointLights, light),
            "point capacity and update bounds enforced");
    auto original = managerFrame();
    GLint bound = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &bound);
    GLint count = 0;
    glGetUniformiv(bound, glGetUniformLocation(bound,"pointLightCount"), &count);
    require(count == 1 && energy(original, off) > 0, "last enabled point compacts into first shader slot");
    for (std::size_t i = 0; i < LightingManager::MaxPointLights; ++i)
        require(updates.updatePointLight(i, light), "enable stored point");
    updates.upload(shader);
    glGetUniformiv(bound, glGetUniformLocation(bound, "pointLightCount"), &count);
    require(count == 16, "all 16 enabled points upload");
    for (std::size_t i = 0; i + 1 < LightingManager::MaxPointLights; ++i) {
        Light disabled = light;
        disabled.enabled = false;
        updates.updatePointLight(i, disabled);
    }
    light.intensity = .25f;
    require(updates.updatePointLight(15, light), "existing point updated");
    auto dimmed = managerFrame();
    require(energy(dimmed,off) < energy(original,off)*.4, "intensity changes illumination");
    light.intensity = 1.f;
    require(updates.updatePointLight(15, light), "point intensity restored");
    require(difference(managerFrame(),original)==0, "intensity does not compound base color");
    light.diffuse = {.1f, .2f, .8f};
    require(updates.updatePointLight(15, light), "point color updated");
    auto recolored = managerFrame();
    require(difference(recolored,original)>.2, "dynamic color changes framebuffer");
    save("20_manager_dimmed",dimmed,W,H);
    save("21_manager_recolored",recolored,W,H);
    light.enabled = false;
    updates.updatePointLight(15, light);
    require(difference(managerFrame(),off)==0, "disabling the last point removes stale illumination");
    light.enabled = true;
    updates.updatePointLight(15, light);
    managerFrame();
    updates.clearPointLights();
    require(difference(managerFrame(),off)==0 && !updates.updatePointLight(0,light),
            "clearing points resets count and stored indices");
    require(updates.addPointLight(light), "clear frees point slots");
    updates.clearPointLights();

    light.direction = glm::vec3(0);
    light.constant = -1.f;
    light.linear = -1.f;
    light.quadratic = -1.f;
    light.innerAngleDegrees = 10.f;
    light.outerAngleDegrees = 20.f;
    updates.setSpotLight(light);
    updates.upload(shader);
    const auto readFloat = [bound](const char* name) {
        GLfloat value = 0;
        glGetUniformfv(bound, glGetUniformLocation(bound,name), &value);
        return value;
    };
    require(std::abs(readFloat("spotLight.cutOff")-std::cos(glm::radians(10.f)))<.00001f &&
            std::abs(readFloat("spotLight.outerCutOff")-std::cos(glm::radians(20.f)))<.00001f,
            "spot cone degrees upload as cosines");
    GLfloat ray[3]{};
    glGetUniformfv(bound, glGetUniformLocation(bound,"spotLight.direction"), ray);
    require(ray[0]==0 && ray[1]==-1 && ray[2]==0 &&
            readFloat("spotLight.constant")>0 && readFloat("spotLight.linear")==0 &&
            readFloat("spotLight.quadratic")==0, "invalid direction and attenuation sanitized");
    light.innerAngleDegrees = 80.f;
    light.outerAngleDegrees = 15.f;
    updates.setSpotLight(light);
    updates.upload(shader);
    require(readFloat("spotLight.cutOff")>readFloat("spotLight.outerCutOff"),
            "reversed spotlight cone corrected");
    mode=1;auto directional=capture("02_directional");auto other=render(shader,model,W,H,{.8f,-.2f,1});save("03_directional_reversed",other,W,H);
    require(difference(directional,other)>.2,"directional shading responds to direction");
    mode=0;require(difference(capture("23_directional_disabled"),off)==0,"directional disable clears illumination");
    mode=2;farPoint=false;auto nearImage=capture("04_point_near");farPoint=true;auto farImage=capture("05_point_far");
    double nearEnergy=energy(nearImage,off),farEnergy=energy(farImage,off);
    std::cout<<"Point energy near="<<nearEnergy<<" far="<<farEnergy<<'\n';require(nearEnergy>farEnergy*1.5,"point source becomes dimmer with distance");
    farPoint=false;
    auto point=capture("16_single_point");
    secondPoint=true;
    auto twoPoints=capture("17_two_points");
    require(energy(twoPoints,off)>energy(point,off)+.1,"second point light adds illumination");
    secondPoint=false;
    mode=3;spotAway=false;outerAngle=18;auto spot=capture("06_spot_centered");spotAway=true;auto away=capture("07_spot_away");
    require(energy(spot,off)>1&&difference(away,off)<.01,"spotlight illuminates only inside its directed cone");
    spotAway=false;
    coneFeather=.1f;
    auto hardEdge=capture("18_spot_hard_edge");
    coneFeather=4.f;
    require(energy(hardEdge,off)>energy(spot,off)+.1,"soft cone attenuates the edge with the same outer cutoff");
    outerAngle=9;auto narrow=capture("08_spot_narrow");outerAngle=28;auto wide=capture("09_spot_wide");
    size_t narrowCount=coverage(narrow,off),wideCount=coverage(wide,off);
    std::cout<<"Spot coverage narrow="<<narrowCount<<" wide="<<wideCount<<'\n';require(wideCount>narrowCount*1.2,"spot outer cutoff controls illuminated area");
    mode=0;require(difference(capture("22_lights_disabled"),off)==0,"disabling the spot after drawing clears illumination");
    mode=4;farPoint=false;outerAngle=18;auto combined=capture("10_combined");
    double sumError=0;
    for(size_t i=0;i<combined.size();++i){
        int expected=std::min(255,int(directional[i])+point[i]+spot[i]-2*int(off[i]));
        sumError+=std::abs(int(combined[i])-expected);
    }
    require(sumError/combined.size()<.5,"combined frame matches sum of isolated lights");
    bool noSpec=true;for(const auto& mesh:model.meshes)noSpec=noSpec&&mesh.specular==0;require(noSpec,"bookshelf MTL has no specular texture");
    GLuint white;glGenTextures(1,&white);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,white);
    unsigned char pixel[]={255,255,255,255};glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    for(auto& mesh:model.meshes)mesh.specular=white;
    auto withSpec=capture("11_specular_positive_control");require(difference(withSpec,combined)>.001,"synthetic specular-map draw has a visible effect");
    specularEyeOffset = {-5.f, 1.f, 0.f};
    auto shiftedEye=capture("19_specular_shifted_eye");
    require(difference(shiftedEye,withSpec)>.001,"specular changes with eye position at fixed geometry");
    for(auto& mesh:model.meshes)mesh.specular=0;
    // The immediately preceding draw had a white specular map bound and flag set.
    auto afterSpec=capture("12_no_specular_after_mapped_draw");glDeleteTextures(1,&white);
    require(difference(afterSpec,combined)==0,"mapless draw cannot inherit previous specular texture or flag");
    specularEyeOffset = glm::vec3(0);
    auto transformed=render(shader,model,W,H,{-.5f,-.7f,-1},true);save("13_transformed_normals",transformed,W,H);
    require(difference(transformed,combined)>.2,"rotated nonuniform model transform renders with normal matrix");
    camera.rotateRight(20,.5f);auto moved=capture("14_camera_rotated");require(difference(moved,combined)>.2,"existing Camera rotation changes the rendered view");
    resetCamera();auto restored=capture("15_camera_reset");require(difference(restored,combined)==0,"camera reset restores the original render");
    checkGL();std::cout<<"AUDIT PASS (independent viewer only; TEAM-004B production acceptance still open)\n";
}

using stranger_things::AlphabetLightController;
using Bulb = AlphabetLightController::Bulb;

struct WallControls {
    int selected = 0;
    AlphabetLightController* controller = nullptr;
    bool point = true;
    bool fill = true;
    bool transformed = false;
};

glm::mat4 wallTransform(bool transformed)
{
    if (!transformed) return glm::mat4(1);
    auto model = glm::translate(glm::mat4(1), {.32f, .12f, -.45f});
    model = glm::rotate(model, glm::radians(23.f), {0, 1, 0});
    return glm::scale(model, {.82f, .91f, 1.22f});
}

std::vector<unsigned char> drawWall(const stranger_things::ShaderProgram& shader,
    Model& wall, const AlphabetLightController& controller, const WallControls& controls,
    int width, int height,
    bool readback, bool emission = true, bool textureOnly = false,
    const LightingManager* environment = nullptr)
{
    const auto model = wallTransform(controls.transformed);
    LightingManager lighting;
    Light fill;
    fill.enabled = controls.fill;
    fill.direction = {-.25f, -.3f, -1};
    fill.ambient = glm::vec3(.33f);
    fill.diffuse = glm::vec3(.32f);
    if (environment) lighting = *environment;
    else lighting.setDirectionalLight(fill);
    if (controls.point) {
        auto point = controller.activePointLight(model);
        if (point) {
            point->intensity = 2.f;
            point->linear = 4.f;
            point->quadratic = 32.f;
            if (!lighting.addPointLight(*point))
                throw std::runtime_error("Selected bulb light slot unavailable");
        }
    }

    glViewport(0, 0, width, height);
    glClearColor(.025f, .03f, .045f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader.use();
    lighting.upload(shader);
    shader.setBool("textureOnly", textureOnly);
    shader.setMat4("model", model);
    shader.setMat4("view", camera.getViewMatrix());
    shader.setMat4("projection", camera.getPerspectiveMatrix(42.f, float(width)/height, .05f, 100.f));
    shader.setVec3("viewPos", camera.getPosition());

    Mesh* selected = nullptr;
    for (auto& mesh : wall.meshes) {
        const auto properties = controller.emissionFor(mesh.materialName);
        mesh.emissionColor = properties.color;
        mesh.emissionIntensity = 0;
        if (emission) mesh.emissionIntensity = properties.intensity;
        if (properties.intensity > 0) selected = &mesh;
    }
    // Draw the active lens first to exercise emission reset on later meshes.
    if (selected) selected->Draw(shader);
    for (const auto& mesh : wall.meshes) {
        if (&mesh != selected) mesh.Draw(shader);
    }
    glBindVertexArray(0);
    checkGL();
    if (!readback) return {};
    std::vector<unsigned char> pixels(size_t(width) * height * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadBuffer(GL_BACK);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    checkGL();
    return pixels;
}

glm::vec2 bulbPixel(const Bulb& bulb, bool transformed)
{
    const glm::vec4 clip = camera.getPerspectiveMatrix(42.f, float(W)/H, .05f, 100.f) *
        camera.getViewMatrix() * wallTransform(transformed) * glm::vec4(bulb.position, 1);
    return (glm::vec2(clip) / clip.w * .5f + .5f) * glm::vec2(W, H);
}


void auditPlayback(AlphabetLightController& controller, const std::filesystem::path& mapPath)
{
    const AlphabetLightController::Timing timing{.5, .125, .375, false};
    const auto expect = [&](char letter, const char* label) {
        if (letter) require(controller.activeLetter() == letter, label);
        else require(!controller.activeLetter() &&
                     !controller.activePointLight(glm::mat4(1)), label);
    };
    require(controller.startMessage("  ru n  ", timing), "accept ASCII letters and spaces");
    expect('R', "message starts on first letter");
    controller.update(.5);
    expect(0, "letter gap starts at boundary");
    controller.update(.125);
    expect('U', "second letter after letter gap");
    controller.update(.5);
    controller.update(.125);
    expect(0, "space replaces letter gap with longer word gap");
    controller.update(.25);
    expect('N', "third letter after word gap");
    controller.update(.5);
    expect(0, "message completion extinguishes emission and point");
    require(!controller.isPlaying(), "non-repeating message stops");

    require(controller.startMessage("AA", timing), "repeated letter message starts");
    controller.update(.5);
    expect(0, "repeated letters have an off interval");
    controller.update(.125);
    expect('A', "repeated letter relights");
    require(controller.replay(), "replay restarts saved message");
    for (int frame = 0; frame < 10; ++frame) controller.update(.0625);
    expect('A', "split updates reach the same phase as a .625 second update");
    controller.update(.4375);
    expect('A', "split updates retain remaining illumination time");
    controller.update(.0625);
    expect(0, "split updates complete at the same boundary");

    require(controller.startMessage("RUN", timing), "RUN fixture starts");
    controller.update(1.375);
    expect('N', "large delta crosses multiple phases and lands on N");
    controller.update(1e12);
    expect(0, "huge delta completes non-repeating playback");
    auto repeating = timing;
    repeating.repeat = true;
    require(controller.startMessage("AB", repeating), "repeat mode starts");
    controller.update(1.125);
    expect(0, "repeat has an off gap after the last letter");
    controller.update(.375);
    expect('A', "repeat returns to first letter");
    controller.update(1500000000.625);
    expect('B', "large repeating delta preserves cycle remainder");
    controller.update(-1);
    controller.update(std::numeric_limits<double>::quiet_NaN());
    expect('B', "invalid frame deltas are ignored");
    require(!controller.startMessage("A!B", timing) &&
            !controller.startMessage("   ", timing) &&
            !controller.startMessage("AB", {.5, 0, .375, false}) &&
            !controller.activateLetter('7'), "invalid messages, timing and manual keys rejected");
    expect('B', "rejected requests preserve playback");
    controller.stop();
    expect(0, "stop clears active bulb and point light");
    require(!controller.isPlaying() && controller.replay(), "stopped message can be replayed");
    expect('A', "replay starts from first letter");
    require(controller.activateLetter('z') && !controller.isPlaying(), "manual activation cancels playback");
    expect('Z', "manual activation supports lowercase");
    require(controller.emissionFor("Alphabet_Wall").intensity == 0 &&
            controller.emissionFor("Lens_A").intensity == 0 &&
            controller.emissionFor("Lens_Z").intensity > 0,
            "non-bulb and unselected materials stay non-emissive");
    controller.stop();

    std::ifstream valid(mapPath);
    const std::string json((std::istreambuf_iterator<char>(valid)), {});
    const auto rejectsMap = [](std::string_view name, const std::string& data) {
        const auto path = std::filesystem::path(OUTPUT_DIR) / name;
        {
            std::ofstream file(path);
            file.exceptions(std::ios::failbit | std::ios::badbit);
            file << data;
        }
        try {
            AlphabetLightController invalid(path);
        } catch (const std::runtime_error&) {
            return true;
        }
        return false;
    };
    auto duplicate = json;
    const auto b = duplicate.find("\"letter\": \"B\"");
    require(b != std::string::npos, "found B record for invalid-map fixtures");
    auto duplicateRecord = duplicate.substr(b, duplicate.find('}', b) - b);
    duplicate.replace(b, duplicateRecord.size(), "\"letter\": \"A\",\n"
        "      \"mesh\": \"Bulb_A\",\n      \"material\": \"Lens_A\",\n"
        "      \"color\": \"amber\",\n      \"linear_RGB\": [1, 0, 0],\n"
        "      \"position_m\": [0, 0, 0]\n    ");
    auto mismatch = json;
    mismatch.replace(mismatch.find("Lens_B"), 6, "Lens_A");
    require(rejectsMap("alphabet_truncated.json", json.substr(0, json.size()/2)) &&
            rejectsMap("alphabet_duplicate.json", duplicate) &&
            rejectsMap("alphabet_mismatch.json", mismatch) &&
            rejectsMap("alphabet_trailing.json", json + "garbage"),
            "rejects truncated, duplicate, mismatched and malformed maps");
}

void auditStoryMessages(AlphabetLightController& controller)
{
    const auto verify = [&](std::string_view message) {
        controller.update(.001);
        bool wordBreak = false;
        for (std::size_t i = 0; i < message.size(); ++i) {
            if (message[i] == ' ') {
                wordBreak = true;
                continue;
            }
            if (i != 0) {
                // The previous letter advanced .001 seconds into its off interval.
                double gap = .3;
                if (wordBreak) gap = 1.2;
                controller.update(gap - .002);
                require(!controller.activeLetter(), "story gap still off just before its boundary");
                controller.update(.002);
            }
            require(controller.activeLetter() == message[i], "expected story letter");
            controller.update(.798);
            require(controller.activeLetter() == message[i], "story letter still lit just before .8 seconds");
            controller.update(.002);
            require(!controller.activeLetter(), "story letter extinguished after .8 seconds");
            wordBreak = false;
        }
        require(!controller.isPlaying(), "story message completes without repeating");
    };

    require(controller.playHelp(), "direct HELP starts");
    verify("HELP");
    require(controller.playRun(), "direct RUN starts");
    verify("RUN");
    require(controller.playByersCastle(), "direct BYERS CASTLE starts");
    verify("BYERS CASTLE");

    require(controller.playNextMessage(), "sequence begins with HELP after direct calls");
    verify("HELP");
    require(controller.playNextMessage(), "sequence advances to RUN");
    verify("RUN");
    require(controller.playNextMessage(), "sequence advances to BYERS CASTLE");
    require(!controller.playNextMessage() && controller.activeLetter() == 'B',
            "exhausted sequence leaves the final message playing");
    verify("BYERS CASTLE");
    require(!controller.playNextMessage() && !controller.activeLetter(),
            "sequence stays exhausted after final message");
    controller.resetMessageSequence();
    require(controller.playNextMessage() && controller.activeLetter() == 'H',
            "explicit reset rewinds sequence to HELP");
    controller.resetMessageSequence();
    require(!controller.activeLetter() && !controller.isPlaying(),
            "sequence reset clears playback");
}

void auditWall(const stranger_things::ShaderProgram& shader, Model& wall,
               AlphabetLightController& controller)
{
    WallControls controls;
    const auto& bulbs = controller.bulbs();
    const auto frame = [&](bool emission = true, bool textureOnly = false) {
        return drawWall(shader, wall, controller, controls, W, H, true, emission, textureOnly);
    };
    for (const auto& bulb : bulbs) {
        require(std::count_if(wall.meshes.begin(), wall.meshes.end(), [&](const Mesh& mesh) {
            return mesh.materialName == bulb.material;
        }) == 1, bulb.material.c_str());
    }
    controls.fill = false;
    controls.point = false;
    controller.stop();
    const auto dark = frame();

    std::vector<bool> occupied(size_t(W) * H);
    for (int letter = 0; letter < 26; ++letter) {
        controller.activateLetter(static_cast<char>('A' + letter));
        const auto pixels = frame();
        const auto center = bulbPixel(bulbs[letter], false);
        int changed = 0;
        for (size_t p = 0; p < occupied.size(); ++p) {
            const size_t i = p * 3;
            if (pixels[i] == dark[i] && pixels[i+1] == dark[i+1] && pixels[i+2] == dark[i+2]) continue;
            if (occupied[p] || glm::distance(center, glm::vec2(p % W, p / W)) > 26.f)
                throw std::runtime_error("Emission leaked outside selected lens " + bulbs[letter].material);
            occupied[p] = true;
            ++changed;
        }
        require(changed > 8, ("isolated emission with all lights off: " + bulbs[letter].material).c_str());
        if (letter == 0) save("alphabet_A_emission_only", pixels, W, H);
    }
    const auto textureActive = frame(true, true);
    controller.stop();
    require(difference(textureActive, frame(true, true)) == 0, "texture-only mode ignores emission");
    controls.fill = true;
    const auto fillOnly = frame();
    save("alphabet_all_off", fillOnly, W, H);

    controls.point = true;
    controller.activateLetter('A');
    save("alphabet_A_active", frame(), W, H);
    controller.activateLetter('Z');
    save("alphabet_Z_active", frame(), W, H);

    require(controller.playHelp(), "framebuffer HELP started");
    save("alphabet_story_HELP_H", frame(), W, H);
    require(controller.playByersCastle(), "framebuffer BYERS CASTLE started");
    save("alphabet_story_BYERS_CASTLE_B", frame(), W, H);
    controller.update(5.5);
    require(!controller.activeLetter(), "BYERS CASTLE reaches its word gap");
    save("alphabet_story_BYERS_CASTLE_gap", frame(), W, H);
    controller.update(1.0);
    require(controller.activeLetter() == 'C', "BYERS CASTLE resumes with C");
    save("alphabet_story_BYERS_CASTLE_C", frame(), W, H);
    require(controller.playRun(), "framebuffer RUN started");
    save("alphabet_RUN_1_R", frame(), W, H);
    controller.update(.801);
    require(!controller.activeLetter(), "framebuffer sequence reaches off interval");
    require(difference(frame(), fillOnly) == 0, "framebuffer off interval match");
    save("alphabet_RUN_gap", frame(), W, H);
    controller.update(.3);
    require(controller.activeLetter() == 'U', "framebuffer sequence U");
    save("alphabet_RUN_2_U", frame(), W, H);
    controller.update(1.1);
    require(controller.activeLetter() == 'N', "framebuffer sequence N");
    save("alphabet_RUN_3_N", frame(), W, H);

    LightingManager environment;
    Light environmentalPoint;
    environmentalPoint.position = {-1, 2, 1};
    require(environment.addPointLight(environmentalPoint), "reserve environmental point");
    drawWall(shader, wall, controller, controls, W, H, false, true, false, &environment);
    GLint program = 0, count = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &program);
    const GLint countLocation = glGetUniformLocation(program, "pointLightCount");
    glGetUniformiv(program, countLocation, &count);
    require(count == 2, "one bulb point added alongside environmental point");
    float position[3]{};
    glGetUniformfv(program, glGetUniformLocation(program, "pointLights[0].position"), position);
    require(glm::vec3(position[0],position[1],position[2]) == environmentalPoint.position,
            "environmental point position preserved");
    controller.stop();
    drawWall(shader, wall, controller, controls, W, H, false, true, false, &environment);
    glGetUniformiv(program, countLocation, &count);
    require(count == 1, "stopping removes only the bulb point");
    controller.activateLetter('M');

    // Compare with emission suppressed to isolate illumination on the wall itself.
    controls.fill = false;
    for (bool transformed : {false, true}) {
        controls.transformed = transformed;
        controls.point = false;
        const auto off = frame(false);
        controls.point = true;
        const auto spill = frame(false);
        GLint program = 0;
        glGetIntegerv(GL_CURRENT_PROGRAM, &program);
        float actual[3]{};
        glGetUniformfv(program, glGetUniformLocation(program, "pointLights[0].position"), actual);
        const auto expected = glm::vec3(wallTransform(transformed) * glm::vec4(bulbs[12].position, 1));
        require(glm::distance(glm::vec3(actual[0], actual[1], actual[2]), expected) < .0001f,
                "point position follows the rendered model matrix");

        const auto center = bulbPixel(bulbs[12], transformed);
        int litWallPixels = 0;
        // The ring excludes lens pixels and measures nearby wall spill.
        for (size_t p = 0; p < occupied.size(); ++p) {
            const float radius = glm::distance(center, glm::vec2(p % W, p / W));
            const size_t i = p * 3;
            if (radius > 15.f && radius < 55.f &&
                int(spill[i])+spill[i+1]+spill[i+2] > int(off[i])+off[i+1]+off[i+2]+15)
                ++litWallPixels;
        }
        std::cout << "Point spill pixels near M: " << litWallPixels << '\n';
        require(litWallPixels > 100, "selected bulb point light illuminates nearby wall outside the lens");
        if (transformed) {
            save("alphabet_M_transformed_spill", spill, W, H);
            controls.fill = true;
            save("alphabet_M_transformed", frame(), W, H);
        }
    }
    std::cout << "ALPHABET AUDIT PASS\n";
}

void inspectWall(GLFWwindow* window, const stranger_things::ShaderProgram& shader, Model& wall,
                 AlphabetLightController& controller)
{
    WallControls controls;
    controls.controller = &controller;
    glfwSetWindowUserPointer(window, &controls);
    glfwSetKeyCallback(window, [](GLFWwindow* w, int key, int, int action, int) {
        if (action != GLFW_PRESS) return;
        auto& state = *static_cast<WallControls*>(glfwGetWindowUserPointer(w));
        if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(w, 1);
        if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z) {
            state.selected = key - GLFW_KEY_A;
            if (state.controller->activeLetter())
                state.controller->activateLetter(static_cast<char>('A' + state.selected));
            else
                state.controller->stop();
        }
        if (key == GLFW_KEY_SPACE) {
            if (state.controller->activeLetter()) state.controller->stop();
            else state.controller->activateLetter(static_cast<char>('A' + state.selected));
        }
        if (key == GLFW_KEY_ENTER) state.controller->playNextMessage();
        if (key == GLFW_KEY_0) state.controller->resetMessageSequence();
        if (key == GLFW_KEY_BACKSPACE) state.controller->stop();
        if (key == GLFW_KEY_1) state.point = !state.point;
        if (key == GLFW_KEY_2) state.fill = !state.fill;
        if (key == GLFW_KEY_3) state.transformed = !state.transformed;
    });
    double previous = glfwGetTime();
    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        controller.update(now - previous);
        previous = now;
        glfwPollEvents();
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        if (width == 0 || height == 0) {
            glfwWaitEventsTimeout(.05);
            continue;
        }
        drawWall(shader, wall, controller, controls, width, height, false);
        const auto title = std::string("Alphabet wall | ") + controller.activeLetter().value_or(char('A' + controls.selected)) +
            (controller.activeLetter() ? " ON" : " OFF") +
            " | A-Z select | Space toggle | Enter next story | 0 reset story | Backspace stop | 1 spill | 2 fill | 3 transform";
        glfwSetWindowTitle(window, title.c_str());
        glfwSwapBuffers(window);
    }
    glfwSetWindowUserPointer(window, nullptr);
}

int main(int argc,char** argv){
    const std::string option = argc == 2 ? argv[1] : "";
    const bool alphabet = option == "--alphabet" || option == "--alphabet-audit";
    const bool batch = option == "--audit" || option == "--alphabet-audit";
    std::filesystem::create_directories(OUTPUT_DIR);
    std::ofstream log(std::string(OUTPUT_DIR)+(alphabet ? "/alphabet.log" : "/run.log"));auto* old=std::cout.rdbuf(log.rdbuf());
    GLFWwindow* window=nullptr;bool initialized=false;int result=0;
    try{
        if(!glfwInit())throw std::runtime_error("GLFW init failed");
        initialized=true;
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
        if(batch)glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
        window=glfwCreateWindow(W,H,"Bookshelf lighting test",nullptr,nullptr);if(!window)throw std::runtime_error("OpenGL 3.3 context creation failed");
        glfwMakeContextCurrent(window);if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))throw std::runtime_error("GLAD load failed");
        std::cout<<"GL_VERSION "<<glGetString(GL_VERSION)<<" / "<<glGetString(GL_RENDERER)<<'\n';
        glfwSwapInterval(batch?0:1);glEnable(GL_DEPTH_TEST);glDisable(GL_DITHER);glfwSetKeyCallback(window,key);resetCamera();
        {
            stranger_things::ShaderProgram shader(std::string(SHADER_DIR)+"/world.vert",std::string(SHADER_DIR)+"/world.frag");
            if (alphabet) {
                const std::filesystem::path assets(ALPHABET_DIR);
                Model wall(assets / "Byers_Alphabet_Lights.obj");
                const auto mapPath = assets / "Bulb_Map.json";
                AlphabetLightController controller(mapPath, 1.8f);
                camera.setPosition({0, 1.36f, 5.6f});
                camera.lookAtTarget({0, 1.31f, 0});
                if (batch) { auditPlayback(controller, mapPath); auditStoryMessages(controller); auditWall(shader, wall, controller); }
                else inspectWall(window, shader, wall, controller);
            } else {
                Model model(std::filesystem::path(ASSET_DIR)/"Wooden_Bookshelf.obj");
                if(batch)audit(shader,model);
                else{
                    double previous=glfwGetTime();
                    while(!glfwWindowShouldClose(window)){
                        glfwPollEvents();double now=glfwGetTime();float dt=float(std::min(now-previous,.1));previous=now;input(window,dt);
                        int w,h;glfwGetFramebufferSize(window,&w,&h);if(w==0||h==0){glfwWaitEventsTimeout(.05);continue;}
                        render(shader,model,w,h,{-.5f,-.7f,-1.f},false,false);
                        std::string title=std::string("Bookshelf | ")+modeName()+" | 0 off 1 dir 2 point 3 spot 4 all 5 texture | P near/far | F cone aim | [ ] width | WASD/QE arrows | R reset";
                        glfwSetWindowTitle(window,title.c_str());glfwSwapBuffers(window);
                    }
                }
            }
        }
    }catch(const std::exception& error){std::cout<<"ERROR "<<error.what()<<'\n';result=1;}
    if(window)glfwDestroyWindow(window);
    if(initialized)glfwTerminate();
    std::cout.flush();std::cout.rdbuf(old);std::cout<<(alphabet ? "Alphabet" : "Bookshelf")<<" test "<<(result?"FAILED":"finished")<<"; log: " OUTPUT_DIR<<(alphabet ? "/alphabet.log\n" : "/run.log\n");return result;
}

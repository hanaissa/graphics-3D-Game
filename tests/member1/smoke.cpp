#include "engine/FrameTime.h"
#include "common/Transform.h"
#include "graphics/Renderer.h"
#include "graphics/Model3D.h"
#include "lighting/ShaderProgram.h"
#include "scenes/SceneManager.h"
#include "camera/CameraController.h"
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <set>
#include <algorithm>
#include <cctype>

namespace stranger_things {
namespace {
void require(bool value, const char* message)
{
    if (!value) throw std::runtime_error(message);
}

void saveBitmap(const std::filesystem::path& path, const std::vector<unsigned char>& rgb,
                int width, int height)
{
    // OpenGL reads bottom-up, which matches the BMP row order.
    unsigned int rowSize = (width * 3 + 3) & ~3;
    unsigned int size = 54 + rowSize * height;
    unsigned char header[54] = {'B','M'};
    auto put = [&](int at, unsigned int value) {
        for (int byte = 0; byte < 4; ++byte) header[at + byte] = (value >> (byte*8)) & 255;
    };
    put(2,size); put(10,54); put(14,40); put(18,width); put(22,height);
    header[26] = 1; header[28] = 24;
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(header),54);
    std::vector<unsigned char> row(rowSize);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int source = (y*width+x)*3;
            row[x*3] = rgb[source+2];
            row[x*3+1] = rgb[source+1];
            row[x*3+2] = rgb[source];
        }
        file.write(reinterpret_cast<const char*>(row.data()),rowSize);
    }
    require(file.good(), "Cannot save smoke-test screenshot");
}
}

int runMember1SmokeTest()
{
    FrameTime clock(10.0);
    clock.update(10.016);
    require(std::abs(clock.deltaTime - 0.016f) < 0.00001f, "Frame timing failed");
    clock.update(20.0);
    require(clock.deltaTime <= 0.1f, "Long-frame timing clamp failed");
    Transform transform;
    transform.position = {1,2,3};
    transform.scale = {2,3,4};
    glm::vec4 point = transform.getModelMatrix() * glm::vec4(1,1,1,1);
    require(glm::length(glm::vec3(point) - glm::vec3(3,5,7)) < 0.00001f,
            "Transform order failed");

    ShaderProgram shader(PROJECT_ROOT "/shaders/world.vert", PROJECT_ROOT "/shaders/world.frag");
    SceneManager scenes;
    scenes.load();
    Environment environment;
    Renderer renderer;
    FrameTime time(0.0);
    Camera camera({0,7,11},-90,-30);
    CameraController controller(camera);
    std::filesystem::path evidence = std::filesystem::current_path() / "member1-evidence";
    std::filesystem::create_directories(evidence);
    const int width = 1280, height = 720;
    glViewport(0,0,width,height);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    std::set<std::string> loadedModels;
    for (int index = 0; index < 2; ++index) {
        scenes.switchScene(index);
        Scene& scene = scenes.getActiveScene();
        require(scene.objects.size() >= 2, "A scene must contain at least two models");
        for (const WorldObject& object : scene.objects) {
            loadedModels.insert(std::filesystem::path(object.model->sourcePath).filename().string());
            require(!object.model->meshes.empty(), "Missing imported meshes");
            if (object.name == "Eleven" || object.name == "Will Byers") {
                glm::vec3 size = object.model->maxBounds - object.model->minBounds;
                require(size.y > size.x && size.y > size.z, "Character imported on its side");
            }
            // STL and solid-colored bulbs have no image maps in their source files.
            if (object.name != "Will Byers" && object.name != "Ceiling string lights")
                require(!object.model->textures_loaded.empty(), "Textured model has no loaded textures");
            for (const Mesh& mesh : object.model->meshes) {
                require(!mesh.vertices.empty() && !mesh.indices.empty(), "Imported mesh has no geometry");
                for (const Texture& texture : mesh.textures)
                    require(glIsTexture(texture.id), "Material refers to an invalid texture");
            }
        }
        glm::vec3 clamped = scene.bounds.clampPosition({100,0,-100});
        require(clamped.x < scene.bounds.maxX && clamped.z > scene.bounds.minZ,
                "Scene boundary restriction failed");
        glm::vec3 center = scene.getObjectCenter(0);
        glm::vec3 eye = center + glm::vec3(0,0,2);
        require(scene.findInteractiveObject(eye,{0,0,-1}) == 0, "Nearby interaction failed");
        require(scene.findInteractiveObject(eye,{0,0,1}) == -1, "Behind-camera interaction accepted");
        require(scene.findInteractiveObject(center+glm::vec3(0,0,10),{0,0,-1}) == -1,
                "Distant interaction accepted");
        Transform start = scene.objects[0].transform;
        require(scene.interact(0), "Cannot start interaction");
        require(!scene.interact(0), "Duplicate interaction accepted");
        time.deltaTime = 0.1f;
        for (int frame = 0; frame < 10; ++frame) scene.update(time);
        require(scene.isAnimating(), "Animation ended too early");
        glm::vec3 halfway = scene.objects[0].transform.position;
        glm::vec3 halfwayRotation = scene.objects[0].transform.rotation;
        scene.resetAnimations();
        scene.interact(0);
        time.deltaTime = 1.0f/60.0f;
        for (int frame = 0; frame < 60; ++frame) scene.update(time);
        require(glm::length(scene.objects[0].transform.position-halfway) < 0.0001f &&
                glm::length(scene.objects[0].transform.rotation-halfwayRotation) < 0.001f,
                "Animation depends on frame rate");
        for (int frame = 0; frame < 65; ++frame) scene.update(time);
        require(!scene.isAnimating(), "Animation never completed");
        require(glm::length(scene.objects[0].transform.position-start.position) < 0.00001f &&
                glm::length(scene.objects[0].transform.rotation-start.rotation) < 0.00001f,
                "Animation did not reset");

        camera.setPosition(index == 0 ? glm::vec3(0,6.5f,9.5f) : glm::vec3(0,7,11));
        camera.lookAtTarget({0,0.5f,-1});
        glm::mat4 projection = camera.getPerspectiveMatrix(45.0f,float(width)/height,0.1f,100.0f);
        std::vector<unsigned char> normal;
        for (int horror = 0; horror < 3; ++horror) {
            bool enabled = horror == 1;
            time.elapsedTime = 1.25f;
            renderer.clear(scene.backgroundColor);
            renderer.draw(scene,shader,environment,time,enabled,camera.getViewMatrix(),
                          projection,camera.getPosition());
            glFinish();
            require(glGetError() == GL_NO_ERROR, "OpenGL error while drawing a scene");
            std::vector<unsigned char> pixels(width*height*3);
            glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
            if (horror == 0) normal = pixels;
            if (horror == 1) require(pixels != normal, "Horror mode has no visible effect");
            if (horror == 2) require(pixels == normal, "Normal rendering was not restored");
            if (horror < 2)
                saveBitmap(evidence / ("scene"+std::to_string(index+1)+(enabled?"-horror.bmp":"-normal.bmp")),
                           pixels,width,height);
        }
        // Also inspect the view seen immediately after entering each scene.
        Camera spawnCamera(scene.spawnPosition + glm::vec3(0,1.7f,0), scene.spawnYaw, -12.0f);
        renderer.clear(scene.backgroundColor);
        renderer.draw(scene,shader,environment,time,false,spawnCamera.getViewMatrix(),
                      projection,spawnCamera.getPosition());
        glFinish();
        require(glGetError() == GL_NO_ERROR, "OpenGL error from the starting view");
        std::vector<unsigned char> startingView(width*height*3);
        glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,startingView.data());
        saveBitmap(evidence / ("scene"+std::to_string(index+1)+"-starting-view.bmp"),
                   startingView,width,height);
        require(scene.interact(0), "Cannot restart interaction");
        scenes.horrorMode = true;
        require(scenes.switchScene(1-index), "Scene switching during interaction failed");
        require(!scene.isAnimating(), "Leaving scene kept an interaction running");
        require(scenes.horrorMode, "Scene switching lost horror state");
        scenes.switchScene(index);
        require(glm::length(scene.objects[0].transform.position-start.position) < 0.00001f,
                "Returning to a scene lost its reset transform");
    }
    // All model files must be represented; master/game copies share a filename.
    std::set<std::string> availableModels;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(PROJECT_ROOT "/assets")) {
        if (!entry.is_regular_file()) continue;
        std::string extension = entry.path().extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (extension == ".obj" || extension == ".fbx" || extension == ".gltf" ||
            extension == ".glb" || extension == ".stl")
            availableModels.insert(entry.path().filename().string());
    }
    require(loadedModels == availableModels, "Some available models were not added to the scenes");
    std::cout << "Loaded all " << loadedModels.size() << " distinct model assets.\n";
    require(!scenes.switchScene(-1) && !scenes.switchScene(2), "Invalid scene accepted");
    for (CameraMode mode : {CameraMode::FirstPerson,CameraMode::ThirdPerson,
                           CameraMode::Top,CameraMode::Front,CameraMode::Side}) {
        controller.setCameraMode(mode);
        controller.update({0,0,3},{0,0,-1},{0,1,0});
        glm::mat4 view = camera.getViewMatrix();
        controller.focusOnObject({1,1,-2});
        controller.restoreCamera();
        glm::mat4 restored = camera.getViewMatrix();
        require(controller.getCameraMode() == mode, "Interaction camera mode was not restored");
        for (int column=0; column<4; ++column)
            for (int row=0; row<4; ++row)
                require(std::abs(view[column][row]-restored[column][row]) < 0.00001f,
                        "Interaction camera view was not restored");
        for (int column=0; column<4; ++column)
            for (int row=0; row<4; ++row)
                require(std::isfinite(view[column][row]), "Camera integration produced invalid matrix");
    }
    std::cout << "PASS: model textures, transforms, timing, boundaries, interaction eligibility,\n"
              << "animation timing/reset, scene switching, camera modes, horror restore and GL errors.\n"
              << "Screenshots: " << evidence.string() << '\n';
    return 0;
}
}

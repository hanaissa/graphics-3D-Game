#include "engine/FrameTime.h"
#include "common/Transform.h"
#include "graphics/Renderer.h"
#include "graphics/Model3D.h"
#include "lighting/ShaderProgram.h"
#include "scenes/SceneManager.h"
#include "camera/CameraController.h"
#include "navigation/PlayerController.h"
#include "interactions/InteractionManager.h"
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

void checkBookshelf(Scene& scene, const ShaderProgram& shader, Renderer& renderer,
                    const Environment& environment, const std::filesystem::path& evidence)
{
    WorldObject* shelf = nullptr;
    std::vector<bool> visible;
    for (WorldObject& object : scene.objects) {
        visible.push_back(object.visible);
        if (object.name == "Vintage bookshelf") shelf = &object;
        object.visible = object.name == "Vintage bookshelf";
    }
    require(shelf && shelf->interaction, "Bookshelf is not interactive");
    std::size_t bookTriangles = 0;
    for (const Mesh& mesh : shelf->model->meshes)
        if (mesh.name.rfind("FallingBook",0) == 0) bookTriangles += mesh.indices.size()/3;
    require(bookTriangles > 0 && bookTriangles < 2000, "A single book was not separated from the bookshelf");

    Camera camera(shelf->interaction->getCameraWorldPosition(),0,0);
    camera.lookAtTarget(shelf->interaction->getCameraWorldTarget());
    CameraController controller(camera);
    InteractionManager interactions(controller);
    interactions.setObjects(scene.getInteractiveObjects());
    glm::vec3 front = glm::vec3(glm::rotate(glm::mat4(1),glm::radians(shelf->transform.rotation.y),
                                         glm::vec3(0,1,0)) * glm::vec4(0,0,1,0));
    Player player(shelf->transform.position+front*1.5f,
                  glm::degrees(std::atan2(-front.z,-front.x)));
    require(interactions.findNearestInteractable(player) == shelf->interaction.get(),
            "Player cannot interact with bookshelf from its front");
    FrameTime time(0);
    auto capture = [&](const char* name) {
        renderer.clear(scene.backgroundColor);
        renderer.draw(scene,shader,environment,time,false,camera.getViewMatrix(),
                      camera.getPerspectiveMatrix(45,1280.0f/720,0.1f,100),camera.getPosition());
        glFinish();
        require(glGetError() == GL_NO_ERROR, "Bookshelf animation has an OpenGL error");
        std::vector<unsigned char> pixels(1280*720*3);
        glReadPixels(0,0,1280,720,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
        saveBitmap(evidence / name,pixels,1280,720);
        return pixels;
    };
    glm::mat4 cabinet = shelf->interaction->getMeshMatrix("Walnut_Carcass_Wood");
    auto before = capture("bookshelf-before.bmp");
    require(interactions.tryInteract(player), "Bookshelf interaction did not start");
    for (int i=0; i<8; ++i) interactions.update(0.1f);
    interactions.update(0.05f);
    require(capture("bookshelf-falling.bmp") != before, "Falling book does not change the framebuffer");
    for (int i=0; i<5; ++i) interactions.update(0.1f);
    require(shelf->interaction->getMeshMatrix("Walnut_Carcass_Wood") == cabinet,
            "The whole bookshelf moved instead of one book");
    float bottom = 1000, top = -1000;
    for (const Mesh& mesh : shelf->model->meshes) {
        if (mesh.name.rfind("FallingBook",0) != 0) continue;
        glm::mat4 model = glm::translate(shelf->interaction->getMeshMatrix(mesh.name),shelf->modelOffset);
        for (unsigned int index : mesh.indices) {
            float y = (model * glm::vec4(mesh.vertices[index].Position,1)).y;
            bottom = std::min(bottom,y);
            top = std::max(top,y);
        }
    }
    require(bottom >= 0 && bottom < 0.03f && top < 0.08f, "Book did not land flat on the floor");
    require(capture("bookshelf-landed.bmp") != before, "Landed book is not visible");
    for (int i=0; i<7; ++i) interactions.update(0.1f);
    require(!interactions.isBusy(), "Bookshelf interaction did not finish");
    require(capture("bookshelf-reset.bmp") == before, "Book did not return to its original shelf position");
    require(interactions.tryInteract(player), "Bookshelf interaction cannot be repeated");
    interactions.update(0.4f);
    interactions.cancelInteraction();
    require(capture("bookshelf-cancelled.bmp") == before, "Cancelled book interaction did not reset");
    for (std::size_t i=0; i<visible.size(); ++i) scene.objects[i].visible = visible[i];
    std::cout << "PASS bookshelf: one book falls, lands flat, resets and can be triggered again\n";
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
    InteractionManager interactions(controller);
    Model3D* playerModel = nullptr;
    Transform playerCorrection;
    for (WorldObject& object : scenes.getActiveScene().objects) {
        if (object.name == "Eleven") {
            playerModel = object.model.get();
            playerCorrection.scale = object.transform.scale;
            playerCorrection.position = object.modelOffset * object.transform.scale;
            object.visible = false; // The application reuses this model for the player.
        }
    }
    require(playerModel != nullptr, "Player model is unavailable");
    std::filesystem::path evidence = std::filesystem::current_path() / "member1-evidence";
    std::filesystem::create_directories(evidence);
    const int width = 1280, height = 720;
    glViewport(0,0,width,height);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    std::set<std::string> loadedModels;
    for (int index = 0; index < 2; ++index) {
        scenes.switchScene(index);
        Scene& scene = scenes.getActiveScene();
        interactions.onSceneChanged(scene.getInteractiveObjects());
        Player player(scene.spawnPosition, scene.spawnYaw);
        player.setModel(playerModel, playerCorrection);
        PlayerController movement(player);
        movement.setBounds(scene.bounds);
        require(scene.objects.size() >= 2, "A scene must contain at least two models");
        for (const WorldObject& object : scene.objects) {
            loadedModels.insert(std::filesystem::path(object.model->sourcePath).filename().string());
            require(!object.model->meshes.empty(), "Missing imported meshes");
            if (object.name == "Vintage BMX bicycle")
                require(object.interaction && object.interaction->hasMultipleAnimationTypes(),
                        "Bicycle normal animation was disabled by its horror setting");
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
        MovementInput keys;
        keys.forward = true;
        player.respawn(scene.spawnPosition, scene.spawnYaw);
        glm::vec3 startPosition = player.getPosition();
        movement.update(keys, 0.1f);
        require(std::abs(glm::length(player.getPosition()-startPosition)-0.3f) < 0.00001f,
                "Shared player movement has the wrong speed");
        player.respawn({scene.bounds.maxX-0.31f,0,0},0);
        movement.update(keys,0.1f);
        require(scene.bounds.contains(player.getPosition(),player.getRadius()), "Player left scene bounds");
        auto obstacles = scene.getObstacles();
        require(!obstacles.empty(), "Scene did not provide collision obstacles");
        const Obstacle& obstacle = obstacles.front();
        player.respawn({(obstacle.minX+obstacle.maxX)*0.5f,0,
                        obstacle.maxZ+player.getRadius()+0.01f},-90);
        movement.setObstacles(obstacles);
        startPosition = player.getPosition();
        movement.update(keys,0.1f);
        require(glm::length(player.getPosition()-startPosition) < 0.00001f,
                "Player walked into a scene object");

        auto interactiveObjects = scene.getInteractiveObjects();
        require(!interactiveObjects.empty(), "Scene has no interactive object");
        InteractiveObject* target = interactiveObjects.front();
        require(target->hasMultipleAnimationTypes(), "Member 1 object needs its corresponding animations");
        player.respawn(target->getPosition()+glm::vec3(0,0,1.5f),-90);
        require(interactions.findNearestInteractable(player) == target, "Nearby interaction failed");
        player.setYaw(90);
        require(!target->canInteract(player.getPosition(),player.getFront()), "Behind-player interaction accepted");
        player.respawn(target->getPosition()+glm::vec3(0,0,10),-90);
        require(interactions.findNearestInteractable(player) == nullptr, "Distant interaction accepted");
        player.respawn(target->getPosition()+glm::vec3(0,0,1.5f),-90);
        glm::mat4 original = target->getMeshMatrix("");
        require(interactions.tryInteract(player), "Cannot start interaction");
        require(!interactions.tryInteract(player), "Duplicate interaction accepted");
        movement.setEnabled(!interactions.isBusy());
        startPosition = player.getPosition();
        movement.update(keys,0.1f);
        require(player.getPosition() == startPosition, "Player moved during interaction");
        for (int frame=0; frame<10; ++frame) interactions.update(0.1f);
        require(interactions.isBusy(), "Animation ended too early");
        glm::mat4 halfway = target->getMeshMatrix("");
        interactions.cancelInteraction();
        interactions.tryInteract(player);
        for (int frame=0; frame<60; ++frame) interactions.update(1.0f/60.0f);
        glm::mat4 secondHalfway = target->getMeshMatrix("");
        for (int column=0; column<4; ++column)
            for (int row=0; row<4; ++row)
                require(std::abs(halfway[column][row]-secondHalfway[column][row]) < 0.001f,
                        "Interaction animation depends on frame rate");
        for (int frame=0; frame<100; ++frame) interactions.update(1.0f/60.0f);
        require(!interactions.isBusy(), "Animation never completed");
        glm::mat4 reset = target->getMeshMatrix("");
        for (int column=0; column<4; ++column)
            for (int row=0; row<4; ++row)
                require(std::abs(original[column][row]-reset[column][row]) < 0.00001f,
                        "Animation did not reset");
        movement.setEnabled(true);
        target->setHorrorMode(true);
        target->update(0.125f);
        glm::mat4 haunted = target->getMeshMatrix("");
        bool horrorAnimated = false;
        for (const WorldObject& object : scene.objects)
            if (object.interaction.get() == target) horrorAnimated = object.horrorAnimated;
        require(horrorAnimated ? haunted != original : haunted == original,
                "Object did not respect its horror animation setting");
        target->setHorrorMode(false);
        require(target->getMeshMatrix("") == original, "Horror animation did not reset");

        camera.setPosition(index == 0 ? glm::vec3(0,6.5f,9.5f) : glm::vec3(0,7,11));
        camera.lookAtTarget({0,0.5f,-1});
        glm::mat4 projection = camera.getPerspectiveMatrix(45.0f,float(width)/height,0.1f,100.0f);
        std::vector<unsigned char> normal;
        for (int horror = 0; horror < 3; ++horror) {
            bool enabled = horror == 1;
            interactions.setHorrorMode(enabled);
            if (enabled) interactions.update(0.125f);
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
        // Verify the player drawing function adds visible geometry, then hides cleanly.
        // Keep the test player visible above the room's front wall in this overview.
        player.respawn(index == 0 ? glm::vec3(1,0,-1.3f) : scene.spawnPosition,scene.spawnYaw);
        renderer.clear(scene.backgroundColor);
        renderer.draw(scene,shader,environment,time,false,camera.getViewMatrix(),
                      projection,camera.getPosition());
        player.draw(shader);
        glFinish();
        require(glGetError() == GL_NO_ERROR, "Player rendering produced an OpenGL error");
        std::vector<unsigned char> withPlayer(width*height*3);
        glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,withPlayer.data());
        require(withPlayer != normal, "Player model is not being drawn");
        saveBitmap(evidence / ("scene"+std::to_string(index+1)+"-player.bmp"),withPlayer,width,height);
        player.setVisible(false);
        renderer.clear(scene.backgroundColor);
        renderer.draw(scene,shader,environment,time,false,camera.getViewMatrix(),
                      projection,camera.getPosition());
        player.draw(shader);
        glFinish();
        glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,withPlayer.data());
        require(withPlayer == normal, "Hidden player still changes the framebuffer");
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
        if (index == 0) checkBookshelf(scene,shader,renderer,environment,evidence);
        player.respawn(target->getPosition()+glm::vec3(0,0,1.5f),-90);
        require(interactions.tryInteract(player), "Cannot restart interaction");
        scenes.horrorMode = true;
        require(scenes.switchScene(1-index), "Scene switching during interaction failed");
        interactions.onSceneChanged(scenes.getActiveScene().getInteractiveObjects());
        require(!interactions.isBusy(), "Leaving scene kept an interaction running");
        require(scenes.horrorMode, "Scene switching lost horror state");
        scenes.switchScene(index);
        interactions.onSceneChanged(scenes.getActiveScene().getInteractiveObjects());
        reset = target->getMeshMatrix("");
        for (int column=0; column<4; ++column)
            for (int row=0; row<4; ++row)
                require(std::abs(original[column][row]-reset[column][row]) < 0.00001f,
                        "Scene switching did not reset the object");
    }
    // All model files must be represented; master/game copies share a filename.
    std::set<std::string> availableModels;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(PROJECT_ROOT "/assets")) {
        if (!entry.is_regular_file()) continue;
        // Animation clips and the superseded print model are not scene props.
        if (entry.path().parent_path().filename() == "animations" ||
            entry.path().filename() == "stranger-things-will-byers.stl" ||
            entry.path().filename() == "Wooden_Bookshelf.obj") continue;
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
        controller.focusOnObject({1,1,0}, {1,1,-2});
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
              << "player drawing/movement/collision, shared interactions, scene switching, camera restore and GL errors.\n"
              << "Screenshots: " << evidence.string() << '\n';
    return 0;
}
}


namespace stranger_things {
int runProductionLightingAudit()
{
    ShaderProgram shader(PROJECT_ROOT "/shaders/world.vert", PROJECT_ROOT "/shaders/world.frag");
    SceneManager scenes;
    scenes.load();
    Environment environment;
    Renderer renderer;
    FrameTime time(0);
    constexpr int width = 1280, height = 720;
    glViewport(0,0,width,height);
    glPixelStorei(GL_PACK_ALIGNMENT,1);
    const auto evidence = std::filesystem::current_path() / "lighting-evidence";
    std::filesystem::create_directories(evidence);
    Camera camera({0,2,3},-90,-12);
    const auto difference = [](const auto& a, const auto& b) {
        double value = 0;
        for (std::size_t i=0; i<a.size(); ++i) value += std::abs(int(a[i])-int(b[i]));
        return value / a.size();
    };
    const auto capture = [&](Scene& scene, const std::string& name) {
        renderer.clear(scene.backgroundColor);
        renderer.draw(scene,shader,environment,time,false,camera.getViewMatrix(),
            camera.getPerspectiveMatrix(45,float(width)/height,0.1f,100),camera.getPosition());
        glFinish();
        require(glGetError() == GL_NO_ERROR, "Production lighting GL error");
        std::vector<unsigned char> pixels(width*height*3);
        glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
        if (!name.empty()) saveBitmap(evidence / (name+".bmp"),pixels,width,height);
        return pixels;
    };
    const auto disable = [](LightingManager& manager) {
        Light off; off.enabled = false;
        manager.setDirectionalLight(off); manager.setSpotLight(off);
        for (std::size_t i=0; i<manager.pointLightCount(); ++i) manager.updatePointLight(i,off);
    };
    for (int index=0; index<2; ++index) {
        scenes.switchScene(index);
        Scene& scene = scenes.getActiveScene();
        camera = Camera(scene.spawnPosition+glm::vec3(0,1.7f,0),scene.spawnYaw,-12);
        const auto baseline = scene.lighting();
        const auto count = baseline.pointLightCount();
        require(count == (index == 0 ? 4u : 3u), "Unexpected reserved point count");
        require(baseline.directionalLight().enabled && baseline.spotLight().enabled,
                "Missing scene light types");
        auto normal = capture(scene,"scene"+std::to_string(index+1)+"_normal");
        disable(scene.lighting());
        const auto dark = capture(scene,"");
        scene.lighting().setDirectionalLight(baseline.directionalLight());
        require(difference(capture(scene,"scene"+std::to_string(index+1)+"_directional"),dark) > .05,
                "Directional light has no visible scene contribution");
        disable(scene.lighting());
        scene.lighting().updatePointLight(0,baseline.pointLight(0));
        require(difference(capture(scene,"scene"+std::to_string(index+1)+"_point"),dark) > .05,
                "Environmental point has no visible scene contribution");
        Light changed = baseline.pointLight(0);
        changed.diffuse = {0.1f,1.0f,0.2f}; changed.intensity *= 0.2f;
        const auto original = capture(scene,"");
        scene.lighting().updatePointLight(0,changed);
        require(difference(capture(scene,"scene"+std::to_string(index+1)+"_dynamic_point"),original) > .01,
                "Dynamic color/intensity did not reach production framebuffer");
        disable(scene.lighting());
        scene.lighting().setSpotLight(baseline.spotLight());
        require(difference(capture(scene,"scene"+std::to_string(index+1)+"_spot"),dark) > .05,
                "Spotlight has no visible scene contribution");
        if (index == 1) {
            const auto expected = camera.getNormalizedDirection();
            require(glm::distance(scene.lighting().spotLight().position,camera.getPosition())<.0001f &&
                    glm::distance(scene.lighting().spotLight().direction,expected)<.0001f,
                    "Flashlight does not follow final camera");
        }
        scene.lighting() = baseline;
        time.deltaTime = 1.0f/60;
        for (int frame=0; frame<120; ++frame) {
            scene.update(time);
            scene.updateLighting(time,false,camera.getPosition(),camera.getNormalizedDirection());
        }
        require(scene.lighting().pointLightCount() == count, "Persistent updates appended duplicate lights");
        require(difference(capture(scene,""),normal)==0, "Normal frame drifted across persistent updates");
        std::cout << "PASS scene " << index+1 << ": all three types, dynamic changes, stable slots and textures rendered\n";
    }
    scenes.switchScene(0);
    auto& room = dynamic_cast<Scene1&>(scenes.getActiveScene());
    auto& alphabet = room.alphabet();
    const auto baseline = room.lighting();
    const auto slot = room.alphabetPointSlot();
    const auto wallIndex = room.alphabetObjectIndex();
    auto& wall = room.objects.at(wallIndex);
    glm::vec3 wallSize = (wall.model->maxBounds - wall.model->minBounds) * wall.transform.scale;
    require(std::abs(wallSize.x-room.bounds.width()) < 0.001f &&
            std::abs(wallSize.y-3.0f) < 0.001f,
            "Alphabet artwork does not cover the full back wall");
    camera = Camera({0,1.6f,2.8f},-90,0);
    // Test every lens without furniture occlusion; restore visibility for game captures.
    std::vector<bool> visibility;
    for (auto& object : room.objects) { visibility.push_back(object.visible); object.visible = &object == &wall; }
    disable(room.lighting());
    alphabet.stop();
    const auto wallOff = capture(room,"");
    for (char letter='A'; letter<='Z'; ++letter) {
        const auto& bulb = alphabet.bulbs()[letter-'A'];
        require(std::count_if(wall.model->meshes.begin(),wall.model->meshes.end(),
            [&](const Mesh& mesh){return mesh.materialName==bulb.material;})==1,
            "Production importer lost a lens material name");
        alphabet.activateLetter(letter);
        require(difference(capture(room,letter=='M'?"alphabet_M_wall_spill":""),wallOff)>.001,
                "Selected production bulb did not change pixels");
        require(room.lighting().pointLightCount()==4 && room.lighting().pointLight(slot).enabled,
                "Alphabet reserved slot missing or duplicated");
        if (letter=='M') {
            const auto lit = capture(room,"");
            const auto clip = camera.getPerspectiveMatrix(45,float(width)/height,.1f,100) *
                camera.getViewMatrix() * glm::vec4(room.lighting().pointLight(slot).position,1);
            const glm::vec2 center = (glm::vec2(clip)/clip.w*.5f+.5f)*glm::vec2(width,height);
            int spill=0;
            for (int y=0;y<height;++y) for (int x=0;x<width;++x) {
                if (glm::distance(glm::vec2(x,y),center)<14) continue;
                const auto at=(y*width+x)*3;
                if (std::abs(int(lit[at])-int(wallOff[at]))+
                    std::abs(int(lit[at+1])-int(wallOff[at+1]))+
                    std::abs(int(lit[at+2])-int(wallOff[at+2]))>8) ++spill;
            }
            require(spill>30,"Bulb has no visible wallpaper spill outside lens");
            std::cout << "Wallpaper spill pixels outside M lens: " << spill << '\n';
        }
    }
    const Transform originalTransform = wall.transform;
    wall.transform.position += glm::vec3(.3f,.2f,.1f);
    wall.transform.rotation.y += 12;
    wall.transform.scale *= glm::vec3(.9f,1.1f,1.0f);
    alphabet.activateLetter('M');
    room.updateLighting(time,false,camera.getPosition(),camera.getNormalizedDirection());
    const auto expected = glm::vec3(room.objectModelMatrix(wall,time,false) * glm::vec4(alphabet.bulbs()[12].position,1));
    require(glm::distance(expected,room.lighting().pointLight(slot).position)<.0001f,
            "Alphabet point diverges from exact wall matrix including modelOffset");
    wall.transform = originalTransform;
    alphabet.stop();
    require(difference(capture(room,""),wallOff)==0,"Stopped alphabet leaked emission or point light");
    for (std::size_t i=0; i<visibility.size(); ++i) room.objects[i].visible=visibility[i];
    room.lighting() = baseline;
    // Capture actual message playback with the complete game scene visible.
    camera = Camera(room.spawnPosition+glm::vec3(0,1.7f,0),room.spawnYaw,-12);
    for (int message=0; message<3; ++message) {
        const std::string text = message==0?"HELP":message==1?"RUN":"BYERS CASTLE";
        require(message==0?alphabet.playHelp():message==1?alphabet.playRun():alphabet.playByersCastle(),
                "Story helper failed");
        for (std::size_t i=0; i<text.size(); ++i) {
            if (text[i]==' ') continue;
            require(alphabet.activeLetter()==text[i],"Incorrect production story letter");
            capture(room,"alphabet_"+std::to_string(message)+"_"+std::to_string(i)+"_"+text[i]);
            time.deltaTime=.4f; room.update(time); room.update(time);
            require(!alphabet.activeLetter(),"Story letter failed to extinguish at .8s");
            capture(room,"");
            require(!room.lighting().pointLight(slot).enabled,"Alphabet point enabled during gap");
            if (i+1<text.size()) {
                const float gap = text[i+1]==' '?1.2f:.3f;
                time.deltaTime=gap; room.update(time);
            }
        }
        require(!alphabet.isPlaying(),"Story failed to finish");
    }
    // A later ordinary model and procedural geometry must reset both emission uniforms.
    shader.use();
    shader.setVec3("material.emissionColor",{1,0,0}); shader.setFloat("material.emissionIntensity",4);
    room.objects.front().model->Draw(shader);
    GLint program=0; glGetIntegerv(GL_CURRENT_PROGRAM,&program);
    float emission=99; float color[3]{};
    glGetUniformfv(program,glGetUniformLocation(program,"material.emissionIntensity"),&emission);
    glGetUniformfv(program,glGetUniformLocation(program,"material.emissionColor"),color);
    require(emission==0 && color[0]==0 && color[1]==0 && color[2]==0,"Ordinary model inherited emission");
    shader.setFloat("material.emissionIntensity",4);
    environment.draw(shader,room.bounds,false,camera.getPosition());
    glGetUniformfv(program,glGetUniformLocation(program,"material.emissionIntensity"),&emission);
    require(emission==0,"Procedural environment inherited emission");
    CameraController cameraController(camera);
    for (CameraMode mode : {CameraMode::FirstPerson,CameraMode::ThirdPerson,CameraMode::Top,CameraMode::Front,CameraMode::Side}) {
        cameraController.setCameraMode(mode);
        cameraController.update({0,0,3},{0,0,-1},{0,1,0});
        const auto before=camera.getViewMatrix();
        cameraController.focusOnObject({1,1,0}, {1,1,-2});
        cameraController.restoreCamera();
        const auto after=camera.getViewMatrix();
        require(cameraController.getCameraMode()==mode,"Camera mode lost after focus");
        for(int c=0;c<4;++c) for(int r=0;r<4;++r)
            require(std::abs(before[c][r]-after[c][r])<.00001f,"Camera changed after focus/restore");
    }
    alphabet.playHelp(); capture(room,"");
    const auto envPoint = room.lighting().pointLight(0).position;
    for (int i=0; i<20; ++i) { scenes.switchScene(1); scenes.switchScene(0); }
    require(!alphabet.activeLetter() && !room.lighting().pointLight(slot).enabled &&
            room.lighting().pointLightCount()==4 && room.lighting().pointLight(0).position==envPoint,
            "Switching scenes leaked alphabet or replaced environmental lights");
    require(glGetError()==GL_NO_ERROR,"GL error at audit end");
    std::cout << "PASS production alphabet: 26 materials, transforms, story timing, emission resets and scene switches\n";
    std::cout << "Production lighting evidence: " << evidence.string() << '\n';
    return 0;
}
}

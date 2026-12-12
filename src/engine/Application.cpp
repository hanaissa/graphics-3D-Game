#include "Application.h"
#include "InputManager.h"
#include "FrameTime.h"
#include "../graphics/Renderer.h"
#include "../scenes/SceneManager.h"
#include "../lighting/ShaderProgram.h"
#include "../camera/CameraController.h"
#include "../interface/CameraViewPanel.h"
#include <glm/gtc/matrix_transform.hpp>

#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include "../navigation/Player.h"
#include "../navigation/PlayerController.h"
#include "../interactions/InteractionManager.h"
#include "../audio/AudioManager.h"


namespace stranger_things{
    void framebuffer_size_callback(GLFWwindow *, int width, int height)
    {
        glViewport(0, 0, width, height);
    }

    int Application::run(bool windowed)
    {
        if (!glfwInit())
        {
            std::cerr << "Failed to initialize GLFW\n";
            return -1;
        }
        // All current shaders use GLSL 330, so OpenGL 3.3 is enough.
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        GLFWmonitor *monitor = windowed ? nullptr : glfwGetPrimaryMonitor();
        const GLFWvidmode *mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
        int width = mode ? mode->width : 1280;
        int height = mode ? mode->height : 720;
        GLFWwindow *window = glfwCreateWindow(width, height, "Stranger Things", monitor, nullptr);
        if (!window)
        {
            std::cerr << "Failed to create GLFW window\n";
            glfwTerminate();
            return -1;
        }
        glfwMakeContextCurrent(window);
        if (!gladLoadGL(glfwGetProcAddress))
        {
            std::cerr << "Failed to initialize GLAD\n";
            glfwDestroyWindow(window);
            glfwTerminate();
            return -1;
        }
        glfwSwapInterval(1);
        glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glEnable(GL_DEPTH_TEST);

        int result = 0;
        try
        {
            {
                ShaderProgram shader(PROJECT_ROOT "/shaders/world.vert", PROJECT_ROOT "/shaders/world.frag");
                SceneManager scenes;
                scenes.load();
                Environment environment;
                Renderer renderer;
                InputManager input(window);
                Camera camera(scenes.getActiveScene().spawnPosition + glm::vec3(0, 1.7f, 0), scenes.getActiveScene().spawnYaw, -12.0f);
                CameraController cameraController(camera);
                cameraController.setCameraMode(CameraMode::FirstPerson);
                CameraViewPanel panel(cameraController);
                panel.initialize();
                Player player(scenes.getActiveScene().spawnPosition, scenes.getActiveScene().spawnYaw);
                // Reuse Eleven's loaded model as the playable character.
                for (WorldObject& object : scenes.getActiveScene().objects) {
                    if (object.name == "Eleven") {
                        Transform correction;
                        correction.scale = object.transform.scale;
                        correction.position = object.modelOffset * object.transform.scale;
                        player.setModel(object.model.get(), correction);
                        object.visible = false;
                    }
                }
                PlayerController movement(player);
                movement.setBounds(scenes.getActiveScene().bounds);
                movement.setObstacles(scenes.getActiveScene().getObstacles());
                SceneViewBounds viewBounds = scenes.getActiveScene().getViewBounds();
                InteractionManager interactions(cameraController);
                interactions.setObjects(scenes.getActiveScene().getInteractiveObjects());
                AudioManager audio;
                const std::string folder = PROJECT_ROOT "/assets/audio/";
                audio.load("drone", folder + "drone.wav", true);
                audio.load("stinger", folder + "stinger.wav", true);
                audio.load("phone_ring", folder + "phone_ring.wav");
                audio.load("static", folder + "static.wav");
                audio.load("creak", folder + "creak.wav");
                audio.play("drone", 0.5f);
                audio.load("help_me", folder + "help_me.wav");
                FrameTime time(glfwGetTime());
                double lastMouseX, lastMouseY;
                input.getMousePosition(lastMouseX, lastMouseY);
                bool mouseWasHeld = false;
                bool castleUnlocked = false;
                float lightLevel = 1.0f;
                bool playerEnteredCastle = false;

                while (!glfwWindowShouldClose(window))
                {
                    glfwPollEvents();
                    input.update();
                    time.update(glfwGetTime());
                    if (input.isKeyPressed(GLFW_KEY_ESCAPE))
                        glfwSetWindowShouldClose(window, true);

                    int requested = scenes.getActiveIndex();
                    if (input.isKeyJustPressed(GLFW_KEY_5))
                        requested = 0;
                    if (input.isKeyJustPressed(GLFW_KEY_6))
                        requested = 1;
                    if (scenes.switchScene(requested)){
                        playerEnteredCastle = false;
                        castleUnlocked = false;
                        Scene& nextScene = scenes.getActiveScene();
                        interactions.onSceneChanged(nextScene.getInteractiveObjects());
                        player.respawn(nextScene.spawnPosition, nextScene.spawnYaw);
                        movement.setBounds(nextScene.bounds);
                        movement.setObstacles(nextScene.getObstacles());
                        viewBounds = nextScene.getViewBounds();
                        cameraController.resetNavigationCamera(nextScene.spawnYaw, -12.0f);
                    }
                    if (input.isKeyJustPressed(GLFW_KEY_H)) {
                        scenes.horrorMode = !scenes.horrorMode;
                        if (scenes.horrorMode) {
                            audio.play("stinger", 1.0f);
                            audio.setVolume("drone", 0.0f);
                        } else {
                            audio.stop("stinger");
                            audio.setVolume("drone", 0.5f);
                        }
                    }
                    interactions.setHorrorMode(scenes.horrorMode);
                    if (input.isKeyJustPressed(GLFW_KEY_L)) {
                        if (lightLevel == 1.0f) lightLevel = 0.3f;
                        else if (lightLevel == 0.3f) lightLevel = 2.0f;
                        else lightLevel = 1.0f;
                        shader.use();
                        shader.setFloat("lightLevel", lightLevel);
                    }
                    for (int key = GLFW_KEY_1; key <= GLFW_KEY_4; ++key)
                    {
                        if (input.isKeyJustPressed(key))
                        {
                            CameraMode oldMode = cameraController.getCameraMode();
                            panel.handleInput(key);
                            if (oldMode != CameraMode::FirstPerson && cameraController.getCameraMode() == CameraMode::FirstPerson)
                            {
                                float yaw = player.getYaw();
                                cameraController.resetNavigationCamera(yaw, camera.getPitch());
                            }
                        }
                    }

                    Scene &scene = scenes.getActiveScene();
                    double mouseX, mouseY;
                    input.getMousePosition(mouseX, mouseY);
                    bool mouseHeld = input.isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);
                    if (!interactions.isBusy())
                    {
                        float turn = 75.0f * time.deltaTime;
                        float yaw = 0.0f, pitch = 0.0f;
                        if (input.isKeyPressed(GLFW_KEY_LEFT))
                            yaw -= turn;
                        if (input.isKeyPressed(GLFW_KEY_RIGHT))
                            yaw += turn;
                        if (input.isKeyPressed(GLFW_KEY_UP))
                            pitch += turn;
                        if (input.isKeyPressed(GLFW_KEY_DOWN))
                            pitch -= turn;
                        if (mouseHeld && mouseWasHeld)
                        {
                            yaw += static_cast<float>(mouseX - lastMouseX) * 0.12f;
                            pitch += static_cast<float>(lastMouseY - mouseY) * 0.12f;
                        }
                        cameraController.rotateCamera(yaw, pitch);
                        if (cameraController.getCameraMode() != CameraMode::FirstPerson)
                            player.turn(yaw);
                        if (cameraController.getCameraMode() == CameraMode::FirstPerson) {
                            glm::vec3 forward = camera.getNormalizedDirection();
                            if (glm::length(glm::vec2(forward.x, forward.z)) > 0.001f)
                                player.setYaw(glm::degrees(std::atan2(forward.z, forward.x)));
                        }
                    }
                    MovementInput keys;
                    keys.forward = input.isKeyPressed(GLFW_KEY_W);
                    keys.backward = input.isKeyPressed(GLFW_KEY_S);
                    keys.left = input.isKeyPressed(GLFW_KEY_A);
                    keys.right = input.isKeyPressed(GLFW_KEY_D);
                    std::vector<Obstacle> obstacles = scene.getObstacles();

                    if (scenes.getActiveIndex() == 1 && !castleUnlocked) {
                        obstacles.push_back({-3.2386f, -6.7386f, 3.2386f, -0.261405f});
                    }
                    else if (scenes.getActiveIndex() == 1) {
                        obstacles.push_back({-3.24f, -6.74f, 3.24f, -6.24f});   // back wall
                        obstacles.push_back({-3.24f, -6.74f, -2.74f, -0.26f});  // left wall
                        obstacles.push_back({2.74f, -6.74f, 3.24f, -0.26f});    // right wall
                        obstacles.push_back({-3.24f, -0.76f, -0.6f, -0.26f});   // front wall, left of the door
                        obstacles.push_back({0.6f, -0.76f, 3.24f, -0.26f});     // front wall, right of the door
                    }

                    movement.setObstacles(obstacles);
                    movement.setEnabled(!interactions.isBusy());
                    movement.update(keys, time.deltaTime, cameraController.getMovementForward(player.getFront()));
                    lastMouseX = mouseX;
                    lastMouseY = mouseY;
                    mouseWasHeld = mouseHeld;

                
                    scene.update(time);

                    bool alphabetPlaying = false;
                    auto* forest = dynamic_cast<Scene2*>(&scene);
                    if (forest && input.isKeyJustPressed(GLFW_KEY_C))
                        forest->toggleCampfire();

                    if (auto* livingRoom = dynamic_cast<Scene1*>(&scene)) {
                        if (input.isKeyJustPressed(GLFW_KEY_C))
                            livingRoom->toggleCeilingLight();
                        if (interactions.isBusy() &&
                            interactions.getActiveObject()->getName() == "Alphabet wall") {
                            alphabetPlaying = livingRoom->alphabet().isPlaying();
                        }
                    }

                    if (!alphabetPlaying) {
                        interactions.update(time.deltaTime);
                    }
                    cameraController.update(player.getPosition(), player.getFront(), viewBounds.center, viewBounds.size);
                    if (cameraController.getCameraMode() == CameraMode::ThirdPerson && !interactions.isBusy()) {
                        camera.setPosition(scene.bounds.clampPosition(camera.getPosition()));
                        camera.lookAtTarget(player.getPosition() + glm::vec3(0.0f, 1.0f, 0.0f));
                    }
                    InteractiveObject* target = interactions.findNearestInteractable(player);
                    if (input.isKeyJustPressed(GLFW_KEY_E)) {
                    if (interactions.tryInteract(player)) {
                        std::string objectName = interactions.getActiveObject()->getName();
                        if (objectName == "Telephone") audio.play("phone_ring");
                        else if (objectName == "Television" || objectName == "Walkie-talkie") audio.play("static");
                        else if (objectName == "Will Byers") audio.play("help_me", 1.0f);
                        //else audio.play("creak");
                        if (interactions.getActiveObject()->getName() == "Castle Byers") {
                            castleUnlocked = true;}
                        if (auto* livingRoom = dynamic_cast<Scene1*>(&scene)) {
                            if (interactions.getActiveObject()->getName() == "Alphabet wall") {
                                livingRoom->alphabet().playNextMessage();
                            }
                        }
                    }
                }
                    std::string title = "Stranger Things | " + scene.name +
                                        (scenes.horrorMode ? " | HORROR" : " | Normal");
                    if (interactions.isBusy())
                        title += " | Interacting: " + interactions.getActiveObject()->getName();
                    else if (target)
                        title += " | E: " + target->getName();
                    glfwSetWindowTitle(window, title.c_str());

                    glfwGetFramebufferSize(window, &width, &height);
                    if (width > 0 && height > 0)
                    {
                        glm::mat4 projection = cameraController.getProjectionMatrix(static_cast<float>(width) / height, viewBounds.size);
                        glm::vec3 originalEye = camera.getPosition();
                        camera.setPosition(originalEye + cameraController.applyCameraShake(
                                                             scenes.horrorMode, time.elapsedTime, 13.0f, 0.035f));
                        renderer.clear(scene.backgroundColor);
                        renderer.draw(scene, shader, environment, time, scenes.horrorMode,
                                      camera.getViewMatrix(), projection, camera.getPosition());
                        player.setVisible(cameraController.getCameraMode() != CameraMode::FirstPerson
                                          && !interactions.isBusy());
                        player.draw(shader);
                        if (forest)
                            forest->drawCampfire(camera.getViewMatrix(), projection);
                        camera.setPosition(originalEye);
                        panel.render();
                        glfwSwapBuffers(window);
                    }
                }
                interactions.cancelInteraction();
                panel.cleanup();
            }
            // Local meshes, textures and shaders are destroyed while the context exists.
        }
        catch (const std::exception &error)
        {
            std::cerr << error.what() << '\n';
            result = -1;
        }
        glfwDestroyWindow(window);
        glfwTerminate();
        return result;
    }
}

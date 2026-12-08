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



namespace stranger_things
{
    int runMember1SmokeTest();
    int runProductionLightingAudit();

    void framebuffer_size_callback(GLFWwindow *, int width, int height)
    {
        glViewport(0, 0, width, height);
    }

    int Application::run(bool windowed, bool smokeTest, bool lightingAudit)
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
        if (smokeTest || lightingAudit)
            glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);

        GLFWmonitor *monitor = windowed || smokeTest || lightingAudit ? nullptr : glfwGetPrimaryMonitor();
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
            if (lightingAudit) {
                result = runProductionLightingAudit();
            }
            else if (smokeTest)
            {
                result = runMember1SmokeTest();
            }
            else
            {
                // Like the labs: load once, then update and draw every frame.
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
                FrameTime time(glfwGetTime());
                // A lab-style preview position until Member 2 supplies the player.
                glm::vec3 previewPosition = scenes.getActiveScene().spawnPosition;
                glm::vec3 playerFront = camera.getNormalizedDirection();
                playerFront.y = 0.0f;
                playerFront = glm::normalize(playerFront); 
                bool focusing = false;
                double lastMouseX, lastMouseY;
                input.getMousePosition(lastMouseX, lastMouseY);
                bool mouseWasHeld = false;

                std::cout << "5/6: scenes | WASD: movement | arrows: look\n"
                          << "1: perspective | 2: top | 3: front | 4: side\n"
                          << "E: interact | H: horror | F7/F8/F9: HELP/RUN/BYERS CASTLE | F10: stop | Escape: exit\n";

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
                    if (scenes.switchScene(requested))
                    {
                        cameraController.restoreCamera();
                        focusing = false;

                        previewPosition = scenes.getActiveScene().spawnPosition;

                        cameraController.resetNavigationCamera(scenes.getActiveScene().spawnYaw, -12.0f);

                        playerFront = camera.getNormalizedDirection();
                        playerFront.y = 0.0f;
                        playerFront = glm::normalize(playerFront);
                    }
                    if (input.isKeyJustPressed(GLFW_KEY_H))
                        scenes.horrorMode = !scenes.horrorMode;
                    for (int key = GLFW_KEY_1; key <= GLFW_KEY_4; ++key)
                    {
                        if (input.isKeyJustPressed(key))
                        {
                            CameraMode oldMode = cameraController.getCameraMode();
                            panel.handleInput(key);
                            if (oldMode == CameraMode::ThirdPerson && cameraController.getCameraMode() == CameraMode::FirstPerson)
                            {
                                float yaw = glm::degrees(std::atan2(playerFront.z, playerFront.x));
                                cameraController.resetNavigationCamera(yaw, camera.getPitch());
                            }
                        }
                    }

                    Scene &scene = scenes.getActiveScene();
                    float sceneWidth = scene.bounds.maxX - scene.bounds.minX;
                    float sceneDepth = scene.bounds.maxZ - scene.bounds.minZ;
                    float sceneHeight = 6.0f;
                    glm::vec3 sceneSize(sceneWidth, sceneHeight, sceneDepth);
                    glm::vec3 sceneCenter((scene.bounds.minX + scene.bounds.maxX) / 2.0f, sceneHeight / 2.0f, (scene.bounds.minZ + scene.bounds.maxZ) / 2.0f);
                    double mouseX, mouseY;
                    input.getMousePosition(mouseX, mouseY);
                    bool mouseHeld = input.isMouseButtonPressed(GLFW_MOUSE_BUTTON_RIGHT);
                    if (!focusing)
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
                        if (cameraController.getCameraMode() == CameraMode::ThirdPerson)
                        {
                            glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(-yaw), glm::vec3(0.0f, 1.0f, 0.0f));
                            playerFront = glm::normalize(glm::vec3(rotation * glm::vec4(playerFront, 0.0f)));
                        }
                        glm::vec3 forward = playerFront;

                        if (cameraController.getCameraMode() == CameraMode::FirstPerson)
                        {
                            forward = camera.getNormalizedDirection();
                            forward.y = 0.0f;

                            if (glm::length(forward) < 0.001f)
                                forward = playerFront;

                            forward = glm::normalize(forward);
                            playerFront = forward;
                        }
                        glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0, 1, 0)));
                        glm::vec3 move(0.0f);
                        if (input.isKeyPressed(GLFW_KEY_W))
                            move += forward;
                        if (input.isKeyPressed(GLFW_KEY_S))
                            move -= forward;
                        if (input.isKeyPressed(GLFW_KEY_A))
                            move -= right;
                        if (input.isKeyPressed(GLFW_KEY_D))
                            move += right;
                        if (glm::length(move) > 0.0f)
                            previewPosition += glm::normalize(move) * 3.0f * time.deltaTime;
                        previewPosition = scene.bounds.clampPosition(previewPosition);
                    }
                    lastMouseX = mouseX;
                    lastMouseY = mouseY;
                    mouseWasHeld = mouseHeld;

                if (auto* livingRoom = dynamic_cast<Scene1*>(&scene)) {
                    if (input.isKeyJustPressed(GLFW_KEY_F7)) livingRoom->alphabet().playHelp();
                    if (input.isKeyJustPressed(GLFW_KEY_F8)) livingRoom->alphabet().playRun();
                    if (input.isKeyJustPressed(GLFW_KEY_F9)) livingRoom->alphabet().playByersCastle();
                    if (input.isKeyJustPressed(GLFW_KEY_F10)) livingRoom->alphabet().stop();
                }
                    scene.update(time);
                    if (focusing && !scene.isAnimating())
                    {
                        cameraController.restoreCamera();
                        focusing = false;
                    }
                    cameraController.update(previewPosition, playerFront, sceneCenter);
                    if (cameraController.getCameraMode() == CameraMode::ThirdPerson && !focusing) {
                        camera.setPosition(scene.bounds.clampPosition(camera.getPosition()));

                        camera.lookAtTarget(previewPosition + glm::vec3(0.0f, 1.0f, 0.0f));
}
                    int target = scene.findInteractiveObject(previewPosition,playerFront);
                    if (input.isKeyJustPressed(GLFW_KEY_E) && scene.interact(target))
                    {
                        cameraController.focusOnObject(scene.getInteractionCameraPosition(target),scene.getObjectCenter(target));
                        focusing = true;
                    }
                    std::string title = "Stranger Things | " + scene.name +
                                        (scenes.horrorMode ? " | HORROR" : " | Normal");
                    if (target >= 0)
                        title += " | E: " + scene.objects[target].name;
                    glfwSetWindowTitle(window, title.c_str());

                    glfwGetFramebufferSize(window, &width, &height);
                    if (width > 0 && height > 0)
                    {
                        glm::mat4 projection = cameraController.getProjectionMatrix(static_cast<float>(width) / height, sceneSize);
                        glm::vec3 originalEye = camera.getPosition();
                        camera.setPosition(originalEye + cameraController.applyCameraShake(
                                                             scenes.horrorMode, time.elapsedTime, 13.0f, 0.025f));
                        renderer.clear(scene.backgroundColor);
                        renderer.draw(scene, shader, environment, time, scenes.horrorMode,
                                      camera.getViewMatrix(), projection, camera.getPosition());
                        camera.setPosition(originalEye);
                        panel.render();
                        glfwSwapBuffers(window);
                    }
                }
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

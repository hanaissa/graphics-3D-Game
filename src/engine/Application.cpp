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

namespace stranger_things {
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
            if (lightingAudit)
            {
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
                glm::vec3 playerFront(0.0f, 0.0f, -1.0f); // to save the direction the player facing
                bool focusing = false;
                double lastMouseX, lastMouseY;
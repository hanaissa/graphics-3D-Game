#pragma once
#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#endif
#include <GLFW/glfw3.h>
#include <array>

namespace stranger_things {
class InputManager {
public:
    explicit InputManager(GLFWwindow* window);
    void update();
    bool isKeyPressed(int key) const;
    bool isKeyJustPressed(int key) const;
    bool isMouseButtonPressed(int button) const;
    void getMousePosition(double& x, double& y) const;
private:
    GLFWwindow* window;
    std::array<bool, GLFW_KEY_LAST + 1> previous{};
    std::array<bool, GLFW_KEY_LAST + 1> current{};
};
}

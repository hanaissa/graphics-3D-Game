#include "InputManager.h"

namespace stranger_things {
InputManager::InputManager(GLFWwindow* window) : window(window) {}

void InputManager::update()
{
    previous = current;
    for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST; ++key)
        current[key] = glfwGetKey(window, key) == GLFW_PRESS;
}

bool InputManager::isKeyPressed(int key) const
{
    return key >= 0 && key <= GLFW_KEY_LAST && current[key];
}

bool InputManager::isKeyJustPressed(int key) const
{
    return isKeyPressed(key) && !previous[key];
}

bool InputManager::isMouseButtonPressed(int button) const
{
    return glfwGetMouseButton(window, button) == GLFW_PRESS;
}

void InputManager::getMousePosition(double& x, double& y) const
{
    glfwGetCursorPos(window, &x, &y);
}
}

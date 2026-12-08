#include "SceneManager.h"
#include <iostream>

namespace stranger_things {
void SceneManager::load()
{
    scene1.load();
    scene2.load();
}

bool SceneManager::switchScene(int index)
{
    if (index < 0 || index > 1 || index == activeIndex)
        return false;
    // Switching is allowed during interactions. Reset the scene being left.
    getActiveScene().resetAnimations();
    getActiveScene().onLeave();
    activeIndex = index;
    std::cout << "Scene: " << getActiveScene().name << '\n';
    return true;
}

Scene& SceneManager::getActiveScene()
{
    if (activeIndex == 0)
        return scene1;
    return scene2;
}
}

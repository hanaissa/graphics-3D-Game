#pragma once
#include "Scene1.h"
#include "Scene2.h"

namespace stranger_things {
class SceneManager {
public:
    void load();
    bool switchScene(int index);
    Scene& getActiveScene();
    int getActiveIndex() const { return activeIndex; }
    bool horrorMode = false;
private:
    Scene1 scene1;
    Scene2 scene2;
    int activeIndex = 0;
};
}

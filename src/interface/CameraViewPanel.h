#pragma once
#include "../camera/CameraController.h"
#include "../lighting/ShaderProgram.h"
#include <memory>
#include <string>
#include <string>

namespace stranger_things {

class CameraViewPanel {
public:
    CameraViewPanel(CameraController& cameraController);
    void handleInput(int key);
    bool isSelected(int key) const;
    void initialize();
    void render();
    void cleanup();
    

private:
    CameraController& cameraController;
    unsigned int VAO = 0;
    unsigned int VBO = 0;
    std::unique_ptr<ShaderProgram> shader;
    void renderButton(int key, float x, float y,float width, float height);
    unsigned int loadTexture(const std::string& path);
    void renderLabel(unsigned int texture, float x, float y,float width, float height);
    unsigned int playerTexture = 0;
    unsigned int topTexture = 0;
    unsigned int frontTexture = 0;
    unsigned int sideTexture = 0;
    
};

}
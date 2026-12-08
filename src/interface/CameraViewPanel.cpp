#include "CameraViewPanel.h"
#include "../graphics/OpenGL.h"
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image.h>
#include <iostream>



namespace stranger_things {
CameraViewPanel::~CameraViewPanel() {
    cleanup();
}
CameraViewPanel::CameraViewPanel(CameraController& cameraController)
    : cameraController(cameraController)
{
}

void CameraViewPanel::handleInput(int key) {
    switch (key) {
        case '1':
            cameraController.toggleCameraMode();
            break;

        case '2':
            cameraController.setCameraMode(CameraMode::Top);
            break;

        case '3':
            cameraController.setCameraMode(CameraMode::Front);
            break;

        case '4':
            cameraController.setCameraMode(CameraMode::Side);
            break;
    }
}

bool CameraViewPanel::isSelected(int key) const{
    CameraMode mode = cameraController.getCameraMode();
    switch (key) {
    case '1':
        return ( mode == CameraMode::FirstPerson) || (mode == CameraMode::ThirdPerson) ;

    case '2':
        return mode == CameraMode::Top;

    case '3':
        return mode == CameraMode::Front;

    case '4':
        return mode == CameraMode::Side;

    default:
        return false;
}
}

void CameraViewPanel::initialize() {
    if (VAO != 0)
        return;

    GLint previousVAO;
    GLint previousVBO;

    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVAO);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previousVBO);
    shader = std::make_unique<ShaderProgram>(std::string(PROJECT_ROOT) + "/shaders/ui.vert",std::string(PROJECT_ROOT) + "/shaders/ui.frag");
    float vertices[] = {
        -0.5f, -0.5f,
         0.5f, -0.5f,
        -0.5f,  0.5f,

         0.5f, -0.5f,
         0.5f,  0.5f,
        -0.5f,  0.5f
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices),vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT,  GL_FALSE,  2 * sizeof(float),(void*)0);

    glEnableVertexAttribArray(0);

    glBindVertexArray(previousVAO);
    glBindBuffer(GL_ARRAY_BUFFER, previousVBO);
    std::string basePath = std::string(PROJECT_ROOT) + "/assets/interface/camera/";
    playerTexture = loadTexture(basePath + "player.png");
    topTexture = loadTexture(basePath + "top.png");
    frontTexture = loadTexture(basePath + "front.png");
    sideTexture = loadTexture(basePath + "side.png");
}

void CameraViewPanel::render() {
    
    if (!shader || VAO == 0)
        return;

    GLint viewport[4];
    glGetIntegerv(GL_VIEWPORT, viewport);

    if (viewport[2] <= 0 || viewport[3] <= 0)
        return;

    float aspectRatio = static_cast<float>(viewport[2]) / viewport[3];

    GLboolean depthEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean blendEnabled = glIsEnabled(GL_BLEND);

    GLint previousShader;
    GLint previousVAO;
    GLint previousActiveTexture;
    GLint previousTexture;
    GLint srcRGB, dstRGB, srcAlpha, dstAlpha;

    glGetIntegerv(GL_CURRENT_PROGRAM, &previousShader);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &previousVAO);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);

    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

    glGetIntegerv(GL_BLEND_SRC_RGB, &srcRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &dstRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &srcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &dstAlpha);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float buttonHeight = 0.125f;
    float buttonWidth = buttonHeight * 3.0f / aspectRatio;
    float spacing = 0.025f;
    // Keep all four buttons inside narrow viewports without distorting the artwork.
    const float maxRowWidth = 1.90f;
    if (4 * buttonWidth + 3 * spacing > maxRowWidth) {
        float scale = (maxRowWidth - 3 * spacing) / (4 * buttonWidth);
        buttonWidth *= scale;
        buttonHeight *= scale;
    }
    float totalWidth = 4 * buttonWidth + 3 * spacing;

    float startX = -totalWidth / 2.0f + buttonWidth / 2.0f;

    float y = -0.90f;

    
    unsigned int textures[] = {
    playerTexture,
    topTexture,
    frontTexture,
    sideTexture
};

    for (int i = 0; i < 4; i++) {
        float x = startX + i * (buttonWidth + spacing);

        // The artwork includes its own rounded background and transparent margins.
        // Highlight the selected image without drawing an opaque quad behind it.
        shader->use();
        shader->setVec3("color", glm::vec3(isSelected('1' + i) ? 1.0f : 0.72f));
        renderLabel(textures[i], x, y,
                    buttonWidth * 0.9f,
                    buttonHeight * 0.9f);
    }

    glBindTexture(GL_TEXTURE_2D, previousTexture);
    glActiveTexture(previousActiveTexture);

    glUseProgram(previousShader);
    glBindVertexArray(previousVAO);

    glBlendFuncSeparate(srcRGB, dstRGB, srcAlpha, dstAlpha);

    if (!blendEnabled)
        glDisable(GL_BLEND);

    if (depthEnabled)
        glEnable(GL_DEPTH_TEST);
}
void CameraViewPanel::cleanup(){
    if (VAO != 0){
        glDeleteVertexArrays(1, &VAO);
        VAO=0;
    }
    if (VBO !=0){
        glDeleteBuffers(1, &VBO);
        VBO=0;
    }
    glDeleteTextures(1, &playerTexture);
    glDeleteTextures(1, &topTexture);
    glDeleteTextures(1, &frontTexture);
    glDeleteTextures(1, &sideTexture);

    playerTexture = 0;
    topTexture = 0;
    frontTexture = 0;
    sideTexture = 0;
    shader.reset();
}


unsigned int CameraViewPanel::loadTexture(const std::string& path) {
    int width, height, channels;
    unsigned int texture;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
    GLint previousTexture;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    stbi_image_free(data);
    glBindTexture(GL_TEXTURE_2D, previousTexture);
    return texture;

}

void CameraViewPanel::renderLabel(unsigned int texture, float x, float y,float width, float height) {
    if (texture == 0)
        return;
    glm::mat4 transform = glm::mat4(1.0f);

    transform = glm::translate(transform, glm::vec3(x, y, 0.0f));
    transform = glm::scale(transform, glm::vec3(width, height, 1.0f));
    shader->use();
    shader->setMat4("transform", transform);
    shader->setBool("useTexture", true);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    shader->setInt("buttonTexture", 0);
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
    shader->setBool("useTexture", false);
}
}

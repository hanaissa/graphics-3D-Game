#include "Scene2.h"

namespace stranger_things {
namespace {
constexpr char fireAssets[] = PROJECT_ROOT "/assets/scene2/Abandoned_Campfire_OBJ/assets/scene2/campfire/fire_fx/";
}

Scene2::~Scene2()
{
    if (flameAtlas_ != 0)
        glDeleteTextures(1, &flameAtlas_);
}

void Scene2::load()
{
    objects.clear();
    lighting_ = LightingManager{};
    campfireLit_ = true;
    name = "Forest clearing";
    outdoor = true;
    bounds.minX = -10.0f;
    bounds.maxX = 10.0f;
    bounds.minZ = -8.0f;
    bounds.maxZ = 8.0f;
    spawnPosition = {0.0f,0.0f,5.5f};
    backgroundColor = {0.055f,0.08f,0.12f};
    addObject("Will Byers", PROJECT_ROOT "/assets/characters/will_byers/red_vest/Will_Byers_Red_Vest.obj",{2.4f,0.0f,0.8f}, 1.6f, true, ObjectMotion::None, 0.0f, true);
    objects.back().cameraOffset = glm::vec3(0.0f, 1.1f, 1.6f);
objects.back().interactionRange = 2.0f;
objects.back().maxViewAngleDeg = 35.0f;
    // GLB node transforms supply Y-up orientation; keep the shelter fixed.
    addObject("Castle Byers",PROJECT_ROOT "/assets/scene2/member4/castle_byers/castle_byers_interactive.glb",{0.0f,0.0f,-3.5f}, 3.6f, true,ObjectMotion::None, 0.0f, true);
    objects.back().solid = false;
    objects.back().cameraOffset = {0.0f, 0.5f, 6.5f};
    objects.back().interactionRange = 5.0f;
    objects.back().maxViewAngleDeg = 45.0f;
    addObject("Vintage BMX bicycle", PROJECT_ROOT "/assets/scene2/bicycle/Vintage_BMX_Bicycle.obj",{-2.4f,0.0f,0.5f}, 1.05f, true, ObjectMotion::Float, 65.0f, false);
    objects.back().cameraOffset = glm::vec3(2.0f, 0.7f, 1.5f);
    objects.back().interactionRange = 2.5f;
    objects.back().maxViewAngleDeg = 45.0f;
    addObject("Hawkins forest trees", PROJECT_ROOT "/assets/Hawkins_Forest_Trees/Hawkins_Forest_25_Trees.obj",
              {-0.489518f,0.0f,-0.397f}, 7.470552f, false, ObjectMotion::None, 0.0f, false);
    objects.back().solid = false;
    campfireObject_ = objects.size();
    addObject("Campfire", PROJECT_ROOT "/assets/scene2/Abandoned_Campfire_OBJ/assets/scene2/campfire/Abandoned_Campfire.obj",
          {0.8f, 0.0f, 2.2f}, 0.136f, true, ObjectMotion::None, 0.0f, true);
objects.back().cameraOffset = glm::vec3(0.0f, 0.6f, 1.0f);
objects.back().interactionRange = 1.8f;
objects.back().maxViewAngleDeg = 40.0f;
addObject("Tree stump", PROJECT_ROOT "/assets/scene2/tree_stump/Tree_Stump.obj",
          {-0.4f, 0.0f, 2.6f}, 0.484f, false, ObjectMotion::None, 25.0f, true);
    addObject("Walkie-talkie", PROJECT_ROOT "/assets/scene2/Scene2_Walkie_Talkie_OBJ/assets/scene2/walkie_talkie/Walkie_Talkie.obj",
            {1.6f, 0.0f, 2.7f}, 0.25f, true, ObjectMotion::None, -20.0f, true);
    objects.back().cameraOffset = glm::vec3(0.0f, 0.3f, 0.6f);
    objects.back().interactionRange = 1.5f;
    objects.back().maxViewAngleDeg = 40.0f;

    addObject("Warning sign", PROJECT_ROOT "/assets/scene2/Hawkins_Keep_Out_Sign_OBJ/assets/scene2/warning_sign/Warning_Sign.obj",
            {-4.0f, 0.0f, 2.5f}, 1.397f, true, ObjectMotion::None, 30.0f, true);
    objects.back().cameraOffset = glm::vec3(0.0f, 0.2f, 2.0f);
    objects.back().interactionRange = 2.5f;
    objects.back().maxViewAngleDeg = 40.0f;
    Light moon;
    moon.type = LightType::Directional;
    moon.direction = {-0.3f,-1.0f,-0.4f};
    moon.ambient = {0.07f,0.10f,0.17f};
    moon.diffuse = {0.22f,0.34f,0.56f};
    lighting_.setDirectionalLight(moon);
    // Warm lantern near the castle entrance.
    Light lantern;
    lantern.position = {-2.0f,1.45f,-1.0f};
    lantern.ambient = {0.02f,0.009f,0.002f};
    lantern.diffuse = {1.0f,0.55f,0.18f};
    lantern.intensity = 1.7f;
    lantern.linear = 0.22f; lantern.quadratic = 0.12f;
    reservePointLight(lantern);
    Light fire;
    fire.ambient = {0.04f, 0.012f, 0.003f};
    fire.diffuse = {1.0f, 0.34f, 0.075f};
    fire.intensity = 3.0f;
    fire.linear = 0.35f;
    fire.quadratic = 0.22f;
    campfirePoint_ = reservePointLight(fire);
    Light off; off.enabled = false;
    puzzlePoint_ = reservePointLight(off);
    supernaturalPoint_ = reservePointLight(off);
    Light flashlight;
    flashlight.type = LightType::Spot;
    flashlight.position = spawnPosition + glm::vec3(0,1.7f,0);
    flashlight.direction = {0,-0.2f,-1};
    flashlight.ambient = {0,0,0};
    flashlight.diffuse = {0.82f,0.9f,1.0f};
    flashlight.intensity = 3.5f;
    flashlight.linear = 0.09f; flashlight.quadratic = 0.025f;
    flashlight.innerAngleDegrees = 20.0f; flashlight.outerAngleDegrees = 32.0f;
    lighting_.setSpotLight(flashlight);
    saveNormalLighting();
    addObject("Horror veins", PROJECT_ROOT "/assets/Horror_Veins/Forest_Veins.glb",
              {-0.9838f, -0.06924f, 0.00119f}, 3.15829f, false, ObjectMotion::None, 0.0f, false);
    objects.back().solid = false;
    objects.back().horrorOnly = true;
    setupInteractions();
    if (!flameShader_) {
        const std::string path = fireAssets;
        flameShader_ = std::make_unique<ShaderProgram>(path + "CampfireFire.vert", path + "CampfireFire.frag");
        flameCard_ = std::make_unique<Mesh>(
            std::vector<Vertex>{{{0, 0, 0}}, {{1, 0, 0}}, {{1, 1, 0}}, {{0, 1, 0}}},
            std::vector<unsigned int>{0, 1, 2, 0, 2, 3});
        flameAtlas_ = TextureFromFile(path + "Campfire_Flames_Atlas.png");
        if (flameAtlas_ != 0) {
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
    }
}

void Scene2::toggleCampfire()
{
    campfireLit_ = !campfireLit_;
}

void Scene2::drawCampfire(const glm::mat4& view, const glm::mat4& projection) const
{
    if (!campfireLit_ || flameAtlas_ == 0)
        return;

    const auto& campfire = objects.at(campfireObject_);
    const auto model = campfire.interaction->getMeshMatrix("");
    const float scale = campfire.transform.scale.y;

    flameShader_->use();
    flameShader_->setMat4("viewProjection", projection * view);
    flameShader_->setVec3("fireBase", glm::vec3(model * glm::vec4(campfire.modelOffset + glm::vec3(0, 0.062f, 0), 1)));
    flameShader_->setVec3("cardSize", {0.67f * scale, 0.72f * scale, 0.0f});
    flameShader_->setInt("atlas", 0);

    GLint sourceRGB, destRGB, sourceAlpha, destAlpha, activeTexture, texture;
    const GLboolean blending = glIsEnabled(GL_BLEND);
    GLboolean depthWrite;
    glGetBooleanv(GL_DEPTH_WRITEMASK, &depthWrite);
    glGetIntegerv(GL_BLEND_SRC_RGB, &sourceRGB);
    glGetIntegerv(GL_BLEND_DST_RGB, &destRGB);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &sourceAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &destAlpha);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &activeTexture);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &texture);
    glBindTexture(GL_TEXTURE_2D, flameAtlas_);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    // Two fixed cards keep the flame visible when either one is edge-on.
    flameShader_->setVec3("cardRight", {1.0f, 0.0f, 0.0f});
    flameCard_->Draw();
    flameShader_->setVec3("cardRight", {0.0f, 0.0f, 1.0f});
    flameCard_->Draw();
    glDepthMask(depthWrite);
    glBlendFuncSeparate(sourceRGB, destRGB, sourceAlpha, destAlpha);
    if (!blending)
        glDisable(GL_BLEND);
    glBindTexture(GL_TEXTURE_2D, texture);
    glActiveTexture(activeTexture);
}

void Scene2::updateDynamicLights(const FrameTime&, bool, glm::vec3 eye, glm::vec3 direction)
{
    const auto& campfire = objects.at(campfireObject_);
    const auto model = campfire.interaction->getMeshMatrix("");
    Light fire = normalLighting().pointLight(campfirePoint_);
    fire.enabled = campfireLit_;
    fire.position = glm::vec3(model * glm::vec4(campfire.modelOffset + glm::vec3(0, 0.17f, 0), 1));
    lighting_.updatePointLight(campfirePoint_, fire);

    Light flashlight = lighting_.spotLight();
    flashlight.position = eye;
    flashlight.direction = direction;
    lighting_.setSpotLight(flashlight);
}
}

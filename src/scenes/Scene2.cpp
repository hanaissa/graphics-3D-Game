#include "Scene2.h"

namespace stranger_things {
void Scene2::load()
{
    objects.clear();
    lighting_ = LightingManager{};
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
}

void Scene2::updateDynamicLights(const FrameTime&, bool, glm::vec3 eye, glm::vec3 direction)
{
    Light flashlight = lighting_.spotLight();
    flashlight.position = eye;
    flashlight.direction = direction;
    lighting_.setSpotLight(flashlight);
}
}

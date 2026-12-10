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
    addObject("Will Byers", PROJECT_ROOT "/assets/characters/will_byers/red_vest/Will_Byers_Red_Vest.obj",
              {2.4f,0.0f,0.8f}, 1.6f, false, ObjectMotion::Rock, 0.0f, true);
    // GLB node transforms supply Y-up orientation; keep the shelter fixed.
    addObject("Castle Byers", PROJECT_ROOT "/assets/scene2/member4/castle_byers/castle_byers.glb",
              {0.0f,0.0f,-3.5f}, 3.6f, false, ObjectMotion::Rock, 0.0f, false);
    objects.back().solid = false; // Keep the hollow shelter accessible.
    // Member 1's forest props reuse the existing textured models.
    addObject("Abandoned television", PROJECT_ROOT "/assets/scene1/television/Game_2K/Vintage_CRT_Television.obj",
              {-3.5f,0.0f,1.5f}, 1.48f, true, ObjectMotion::Float);
    objects.back().cameraOffset = {0.0f,0.6f,2.5f};
    objects.back().interactionRange = 2.5f;
    addObject("Old ottoman", PROJECT_ROOT "/assets/scene1/ottoman/Vintage_Crochet_Ottoman.obj",
              {-5.0f,0.0f,1.8f}, 0.453f);
    // Preserve main's interactive bicycle alongside Member 1's forest props.
    addObject("Vintage BMX bicycle", PROJECT_ROOT "/assets/scene2/bicycle/Vintage_BMX_Bicycle.obj",
              {-2.4f,0.0f,0.5f}, 1.05f, true, ObjectMotion::Float, 65.0f, false);
    objects.back().cameraOffset = glm::vec3(0.0f, 1.0f, 3.5f);
    objects.back().interactionRange = 2.5f;
    objects.back().maxViewAngleDeg = 45.0f;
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

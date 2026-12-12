#include "Scene1.h"

namespace stranger_things {
void Scene1::load()
{
    objects.clear();
    lighting_ = LightingManager{};
    ceilingLightOn_ = true;
    name = "Byers living room";
    bounds.minX = -3.6f;
    bounds.maxX = 3.6f;
    bounds.minZ = -3.8f;
    bounds.maxZ = 3.8f;
    spawnPosition = {-2.6f,0.0f,3.1f};
    spawnYaw = -65.0f;
    backgroundColor = {0.12f,0.10f,0.08f};
    addObject("Telephone", PROJECT_ROOT "/assets/scene1/telephone/game/Vintage_Rotary_Telephone.obj",
              {2.35f,0.0f,-2.65f}, 0.865f, true, ObjectMotion::None);
    objects.back().cameraOffset = glm::vec3(0.0f, 0.5f, 1.5f);
    objects.back().interactionRange = 2.0f;
    objects.back().maxViewAngleDeg = 35.0f;
    addObject("Brown lamp", PROJECT_ROOT "/assets/scene1/brown_lamp/Game_2K/Vintage_Brown_Lamp_Table.obj",
              {-2.35f,0.0f,-2.65f}, 1.295f, true, ObjectMotion::None);
    objects.back().cameraOffset = glm::vec3(0.0f, 0.7f, 1.6f);
    objects.back().interactionRange = 2.0f;
    objects.back().maxViewAngleDeg = 35.0f;
    addObject("Striped sofa", PROJECT_ROOT "/assets/scene1/sofa/game/Vintage_Striped_Sofa.obj",
              {0.0f,0.0f,-2.65f}, 1.08f);
    addObject("Plaid armchair", PROJECT_ROOT "/assets/scene1/armchair/Vintage_Plaid_Armchair.obj",
              {-2.45f,0.0f,-0.1f}, 1.0055f, false, ObjectMotion::Rock, 90.0f);
    addObject("Vintage bookshelf", PROJECT_ROOT "/assets/scene1/bookshelf/Game_2K/Vintage_Bookshelf.obj",
              {3.05f,0.0f,-0.25f}, 2.063f, true, ObjectMotion::None, -90.0f);
    objects.back().cameraOffset = glm::vec3(0.0f, 0.2f, 2.2f);
    objects.back().interactionRange = 2.5f;
    objects.back().maxViewAngleDeg = 40.0f;
    addObject("Braided carpet", PROJECT_ROOT "/assets/scene1/carpet/Vintage_Braided_Carpet.obj",
              {0.0f,0.009f,-0.15f}, 0.022f, false, ObjectMotion::Rock, 0.0f, false);
    objects.back().solid = false;
    addObject("Coffee table", PROJECT_ROOT "/assets/scene1/coffee_table/Game_2K/Vintage_Coffee_Table.obj",
              {0.0f,0.04f,-0.35f}, 0.545f);
    addObject("Television", PROJECT_ROOT "/assets/scene1/television/Game_2K/Vintage_CRT_Television.obj",
              {0.0f,0.0f,3.4274f}, 1.48f, true, ObjectMotion::None, 180.0f);
    objects.back().cameraOffset = glm::vec3(0.0f, 0.2f, 1.8f);
    objects.back().interactionRange = 2.5f;
    objects.back().maxViewAngleDeg = 35.0f;
    addObject("Crochet ottoman", PROJECT_ROOT "/assets/scene1/ottoman/Vintage_Crochet_Ottoman.obj",
              {-1.65f,0.0f,0.85f}, 0.453f);
    alphabetObject_ = objects.size();
    addObject("Alphabet wall", PROJECT_ROOT "/assets/scene1/member4/alphabet_lights/Byers_Alphabet_Lights.obj",
              {0.0f, 0.0f, -3.64f}, 3.0f, true, ObjectMotion::None, 0.0f, false);
    WorldObject& wall = objects.back();
    glm::vec3 wallSize = wall.model->maxBounds - wall.model->minBounds;
    // Fill the whole back wall, rather than mounting a small panel on it.
    wall.transform.scale.x = bounds.width() / wallSize.x;
    wall.transform.position.z = bounds.minZ + 0.1f +wallSize.z * wall.transform.scale.z * 0.5f + 0.005f;
    wall.startTransform = wall.transform;
    wall.cameraOffset = glm::vec3(0.0f, 0.3f, 3.2f);
    wall.interactionRange = 3.0f;
    wall.maxViewAngleDeg = 45.0f;
    // Main's replacement already spans the room; keep its original scale and height.
    addObject("Ceiling string lights", PROJECT_ROOT "/assets/scene1/member4/room_wide_ceiling_lights/Ceiling_String_Lights.obj",
              {0.0f,2.506867f,-0.02f}, 0.460133f, false, ObjectMotion::Rock, 0.0f, false);
    objects.back().solid = false;
    addObject("Flush ceiling light", PROJECT_ROOT "/assets/scene1/flush_ceiling_light/Byers_Flush_Ceiling_Light.obj",
              {0.0f, 2.9712f, 0.0f}, 0.0288f, false, ObjectMotion::None, 0.0f, false);
    objects.back().solid = false;
    addObject("Eleven", PROJECT_ROOT "/assets/characters/eleven/dead_by_daylight_-_eleven.glb",
              {1.8f,0.0f,1.55f}, 1.6f, false, ObjectMotion::Rock, 0.0f, true, 90.0f);
    addObject("Byers door", PROJECT_ROOT "/assets/scene1/Vintage_Byers_Door_OBJ/Vintage_Byers_Door.obj",
              {3.39f,0.0f,2.8f}, 2.119f, false, ObjectMotion::None, -90.0f, false);
    objects.back().solid = false;
    // Moonlight fills the room; retain Member 1's useful overhead warm placement.
    Light moon;
    moon.type = LightType::Directional;
    moon.direction = {-0.3f,-1.0f,-0.4f};
    moon.ambient = {0.075f,0.095f,0.15f};
    moon.diffuse = {0.20f,0.28f,0.46f};
    lighting_.setDirectionalLight(moon);
    Light warm;
    warm.position = {-2.0f,2.5f,-1.0f};
    warm.ambient = {0.035f,0.018f,0.006f};
    warm.diffuse = {1.0f,0.64f,0.28f};
    warm.intensity = 1.25f;
    warm.linear = 0.18f; warm.quadratic = 0.10f;
    reservePointLight(warm);
    // Lamp shade height measured from the fitted 1.295m lamp/table asset.
    warm.position = {-2.35f,1.15f,-2.65f};
    warm.intensity = 0.85f;
    reservePointLight(warm);
    Light ceiling;
    ceiling.type = LightType::Spot;
    ceiling.position = {0.0f, 2.97f, 0.0f};
    ceiling.direction = {0.0f, -1.0f, 0.0f};
    ceiling.ambient = {0.005f,0.005f,0.007f};
    ceiling.diffuse = {0.65f,0.72f,0.9f};
    ceiling.intensity = 1.3f;
    ceiling.linear = 0.14f; ceiling.quadratic = 0.07f;
    ceiling.innerAngleDegrees = 25.0f;
    ceiling.outerAngleDegrees = 40.0f;
    lighting_.setSpotLight(ceiling);
    Light reserved; reserved.enabled = false;
    alphabetPoint_ = reservePointLight(reserved);
    supernaturalPoint_ = reservePointLight(reserved);
    alphabet_ = std::make_unique<AlphabetLightController>(
        PROJECT_ROOT "/assets/scene1/member4/alphabet_lights/Bulb_Map.json", 2.5f);
    saveNormalLighting();
    addObject("Horror veins", PROJECT_ROOT "/assets/Horror_Veins/Room_Veins.glb",
              {0.00337f, -0.03436f, 0.05226f}, 3.05981f, false, ObjectMotion::None, 0.0f, false);
    objects.back().solid = false;
    objects.back().horrorOnly = true;
    setupInteractions();
}

void Scene1::update(const FrameTime& time)
{
    Scene::update(time);
    alphabet_->update(time.deltaTime);
}

void Scene1::onLeave()
{
    alphabet_->stop();
    Light off; off.enabled = false;
    lighting_.updatePointLight(alphabetPoint_, off);
}

void Scene1::toggleCeilingLight()
{
    ceilingLightOn_ = !ceilingLightOn_;
}

void Scene1::updateDynamicLights(const FrameTime& time, bool horror, glm::vec3, glm::vec3)
{
    Light ceiling = normalLighting().spotLight();
    ceiling.enabled = ceilingLightOn_;
    lighting_.setSpotLight(ceiling);

    const auto& wall = objects.at(alphabetObject_);
    auto active = alphabet_->activePointLight(objectModelMatrix(wall, time, horror));
    Light point;
    point.enabled = active.has_value() && wall.visible;
    if (point.enabled) {
        point = *active;
        // Short local spill on the wallpaper, independent from lens emission.
        point.intensity = 3.5f;
        point.linear = 1.6f; point.quadratic = 6.0f;
    }
    lighting_.updatePointLight(alphabetPoint_, point);
}

MaterialEmission Scene1::materialEmission(const WorldObject& object, std::string_view material) const{
    if (ceilingLightOn_ && object.name == "Flush ceiling light" && material == "Spotlight_Lens")
        return {lighting_.spotLight().diffuse, lighting_.spotLight().intensity};
    if (&object != &objects.at(alphabetObject_)) return {};
    const auto value = alphabet_->emissionFor(material);
    return {value.color, value.intensity};
}
}

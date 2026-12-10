#include "Scene1.h"
#include <stdexcept>

namespace stranger_things {
void Scene1::load()
{
    objects.clear();
    lighting_ = LightingManager{};
    name = "Byers living room";
    bounds.minX = -3.6f;
    bounds.maxX = 3.6f;
    bounds.minZ = -3.8f;
    bounds.maxZ = 3.8f;
    spawnPosition = {-2.6f,0.0f,3.1f};
    spawnYaw = -65.0f;
    backgroundColor = {0.12f,0.10f,0.08f};
    // One game variant of each available prop. Heights are close to their real sizes.
    // Keep the telephone first so the existing interaction smoke test can use it.
    addObject("Telephone", PROJECT_ROOT "/assets/scene1/telephone/game/Vintage_Rotary_Telephone.obj",
              {2.35f,0.0f,-2.65f}, 0.865f, true, ObjectMotion::Rock);
    objects.back().cameraOffset = glm::vec3(0.0f, 0.5f, 1.5f);
    objects.back().interactionRange = 2.0f;
    objects.back().maxViewAngleDeg = 35.0f;
    addObject("Brown lamp", PROJECT_ROOT "/assets/scene1/brown_lamp/Game_2K/Vintage_Brown_Lamp_Table.obj",
              {-2.35f,0.0f,-2.65f}, 1.295f);
    addObject("Striped sofa", PROJECT_ROOT "/assets/scene1/sofa/game/Vintage_Striped_Sofa.obj",
              {0.0f,0.0f,-2.65f}, 1.08f);
    addObject("Plaid armchair", PROJECT_ROOT "/assets/scene1/armchair/Vintage_Plaid_Armchair.obj",
              {-2.45f,0.0f,-0.1f}, 1.0055f, false, ObjectMotion::Rock, 90.0f);
    std::size_t bookshelfIndex = objects.size();
    addObject("Vintage bookshelf", PROJECT_ROOT "/assets/scene1/bookshelf/Game_2K/Vintage_Bookshelf.obj",
              {3.05f,0.0f,-0.25f}, 2.063f, true, ObjectMotion::None, -90.0f);
    objects.back().cameraOffset = {0.0f,0.68f,2.3f};
    objects.back().interactionRange = 2.5f;
    addObject("Braided carpet", PROJECT_ROOT "/assets/scene1/carpet/Vintage_Braided_Carpet.obj",
              {0.0f,0.009f,-0.15f}, 0.022f, false, ObjectMotion::Rock, 0.0f, false);
    objects.back().solid = false;
    addObject("Coffee table", PROJECT_ROOT "/assets/scene1/coffee_table/Game_2K/Vintage_Coffee_Table.obj",
              {0.0f,0.04f,-0.35f}, 0.545f);
    addObject("Television", PROJECT_ROOT "/assets/scene1/television/Game_2K/Vintage_CRT_Television.obj",
              {0.0f,0.0f,2.8f}, 1.48f, false, ObjectMotion::Rock, 180.0f);
    addObject("Crochet ottoman", PROJECT_ROOT "/assets/scene1/ottoman/Vintage_Crochet_Ottoman.obj",
              {-1.65f,0.0f,0.85f}, 0.453f);
    alphabetObject_ = objects.size();
    addObject("Alphabet wall", PROJECT_ROOT "/assets/scene1/member4/alphabet_lights/Byers_Alphabet_Lights.obj",
              {0.0f,0.0f,-3.64f}, 3.0f, true, ObjectMotion::None, 0.0f, false);
    WorldObject& wall = objects.back();
    glm::vec3 wallSize = wall.model->maxBounds - wall.model->minBounds;
    // Fill the whole back wall, rather than mounting a small panel on it.
    wall.transform.scale.x = bounds.width() / wallSize.x;
    wall.transform.position.z = bounds.minZ + 0.1f +
                                wallSize.z * wall.transform.scale.z * 0.5f + 0.005f;
    wall.startTransform = wall.transform;
    wall.cameraOffset = glm::vec3(0.0f, 1.2f, 4.5f);
    wall.interactionRange = 3.0f;
    wall.maxViewAngleDeg = 45.0f;
    // Main's replacement already spans the room; keep its original scale and height.
    addObject("Ceiling string lights", PROJECT_ROOT "/assets/scene1/member4/room_wide_ceiling_lights/Ceiling_String_Lights.obj",
              {0.0f,2.506867f,-0.02f}, 0.460133f, false, ObjectMotion::Rock, 0.0f, false);
    objects.back().solid = false;
    addObject("Eleven", PROJECT_ROOT "/assets/characters/eleven/dead_by_daylight_-_eleven.glb",
              {1.8f,0.0f,1.55f}, 1.6f, false, ObjectMotion::Rock, 0.0f, true, 90.0f);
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
    ceiling.position = {0.0f,2.85f,0.0f};
    ceiling.direction = {0.0f,-1.0f,-0.35f};
    ceiling.ambient = {0.005f,0.005f,0.007f};
    ceiling.diffuse = {0.65f,0.72f,0.9f};
    ceiling.intensity = 1.3f;
    ceiling.linear = 0.14f; ceiling.quadratic = 0.07f;
    ceiling.innerAngleDegrees = 28.0f; ceiling.outerAngleDegrees = 43.0f;
    lighting_.setSpotLight(ceiling);
    Light reserved; reserved.enabled = false;
    alphabetPoint_ = reservePointLight(reserved);
    supernaturalPoint_ = reservePointLight(reserved);
    alphabet_ = std::make_unique<AlphabetLightController>(
        PROJECT_ROOT "/assets/scene1/member4/alphabet_lights/Bulb_Map.json", 2.5f);
    saveNormalLighting();
    setupInteractions();
    setupBookshelf(bookshelfIndex);
}

void Scene1::setupBookshelf(std::size_t index)
{
    WorldObject& shelf = objects.at(index);
    // One complete book (cover and pages) on the upper-middle shelf.
    const glm::vec3 low(-0.6942f,1.3757f,-0.0970f);
    const glm::vec3 high(-0.6565f,1.5440f,0.0530f);
    if (!shelf.model->splitPart("FallingBook",low,high))
        throw std::runtime_error("Could not find the bookshelf's falling book");

    InteractionConfig config = shelf.interaction->getConfig();
    config.targetOffset = (low+high)*0.5f + shelf.modelOffset;
    config.targetOffset.y = 0.72f / shelf.transform.scale.y;
    config.cameraOffset = config.targetOffset + shelf.cameraOffset / shelf.transform.scale;
    shelf.interaction = std::make_shared<InteractiveObject>(
        shelf.name,shelf.model.get(),shelf.transform,config);
    shelf.interaction->setModelOffset(shelf.modelOffset);

    // Slide out, drop to the floor, and tip onto the book's side.
    AnimationSpec slide;
    slide.part = "FallingBook";
    slide.type = AnimationType::Translate;
    slide.duration = 0.55f;
    slide.offset = {0,0,0.45f};
    shelf.interaction->addAnimation(slide);
    AnimationSpec fall;
    fall.part = "FallingBook";
    fall.type = AnimationType::Translate;
    fall.delay = 0.55f;
    fall.duration = 0.75f;
    fall.offset = {0,-low.y+0.01f,0};
    shelf.interaction->addAnimation(fall);
    AnimationSpec tip;
    tip.part = "FallingBook";
    tip.type = AnimationType::Rotate;
    tip.delay = 0.2f;
    tip.duration = 0.55f;
    tip.axis = {0,0,1};
    tip.angleDeg = -90.0f;
    tip.pivot = glm::vec3(high.x,low.y,(low.z+high.z)*0.5f) + shelf.modelOffset;
    shelf.interaction->addAnimation(tip);

    HorrorIdleSpec shake;
    shake.part = "FallingBook";
    shake.axis = {0,0,1};
    shake.pivot = tip.pivot;
    shake.angleDeg = 6.0f;
    shelf.interaction->setHorrorIdle(shake);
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

void Scene1::updateDynamicLights(const FrameTime& time, bool horror, glm::vec3, glm::vec3)
{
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
    if (&object != &objects.at(alphabetObject_)) return {};
    const auto value = alphabet_->emissionFor(material);
    return {value.color, value.intensity};
}
}

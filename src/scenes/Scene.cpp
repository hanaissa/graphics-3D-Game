#include "Scene.h"
#include "../graphics/Model3D.h"
#include "../lighting/ShaderProgram.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace stranger_things
{
    SceneViewBounds Scene::getViewBounds() const {
        // Include the floor and walls even when there are no imported models.
        glm::vec3 minimum(bounds.minX - 0.1f, -0.2f, bounds.minZ - 0.1f);
        glm::vec3 maximum(bounds.maxX + 0.1f, outdoor ? 0.6f : 3.0f, bounds.maxZ + 0.1f);
        for (const auto& object : objects) {
            if (!object.visible || !object.model)
                continue;

            const glm::mat4 model = object.startTransform.getModelMatrix();
            const glm::vec3 low = object.model->minBounds;
            const glm::vec3 high = object.model->maxBounds;
            const glm::vec3 center(model * glm::vec4((low + high) * 0.5f + object.modelOffset, 1.0f));
            const glm::vec3 halfSize = (high - low) * 0.5f;
            const glm::vec3 extent = glm::abs(glm::vec3(model[0])) * halfSize.x
                                   + glm::abs(glm::vec3(model[1])) * halfSize.y
                                   + glm::abs(glm::vec3(model[2])) * halfSize.z;
            minimum = glm::min(minimum, center - extent);
            maximum = glm::max(maximum, center + extent);
        }
        return {(minimum + maximum) * 0.5f, maximum - minimum};
    }

    void Scene::addObject(const std::string &objectName, const std::string &path,glm::vec3 position, float height, bool interactive,ObjectMotion animation, float yaw, bool horrorAnimated, float importRotationX){
        WorldObject object;
        object.name = objectName;
        object.model = std::make_shared<Model3D>(path, importRotationX);
        float modelHeight = object.model->maxBounds.y - object.model->minBounds.y;
        if (modelHeight < 0.0001f)
            throw std::runtime_error("Model has no height: " + path);
        object.transform.position = position;
        object.transform.rotation.y = yaw;
        object.transform.scale = glm::vec3(height / modelHeight);
        // Put the imported model's bottom at y=0 and its center on the X/Z axes.
        glm::vec3 center = (object.model->minBounds + object.model->maxBounds) * 0.5f;
        object.modelOffset = {-center.x, -object.model->minBounds.y, -center.z};
        object.startTransform = object.transform;
        object.interactive = interactive;
        object.horrorAnimated = horrorAnimated;
        object.animation = animation;
        if (object.name == "Castle Byers") {
            glm::vec3 low = object.transform.position +(object.model->minBounds + object.modelOffset)* object.transform.scale;
            glm::vec3 high = object.transform.position +(object.model->maxBounds + object.modelOffset)* object.transform.scale;
            
        }
        objects.push_back(std::move(object));
    }

    void Scene::update(const FrameTime&){
        // Keep interaction positions aligned with the scene's reusable transforms.
        for (const WorldObject& object : objects)
            if (object.interaction)
                object.interaction->setTransform(object.transform);
    }

    std::size_t Scene::reservePointLight(const Light &light){
        const auto slot = lighting_.pointLightCount();
        if (!lighting_.addPointLight(light))
            throw std::runtime_error("Scene point-light budget exceeded");
        return slot;
    }

    void Scene::updateLighting(const FrameTime &time, bool horror, glm::vec3 eye, glm::vec3 direction){
        // Preserve the existing H preview without compounding baseline colors/intensity.
        if (horror != horrorPreview_)
        {
            lighting_ = normalLighting_;
            horrorPreview_ = horror;
        }
        if (horror)
        {
            Light sun = normalLighting_.directionalLight();
            sun.ambient = {0.10f, 0.025f, 0.035f};
            sun.diffuse = {0.42f, 0.06f, 0.08f};
            lighting_.setDirectionalLight(sun);
            if (normalLighting_.pointLightCount() > 0)
            {
                Light bulb = normalLighting_.pointLight(0);
                bulb.diffuse = {1.0f, 0.05f, 0.02f};
                bulb.intensity *= 0.5f + 0.5f * std::sin(time.elapsedTime * 17.0f);
                lighting_.updatePointLight(0, bulb);
            }
        }
        updateDynamicLights(time, horror, eye, direction);
    }

    glm::mat4 Scene::objectModelMatrix(const WorldObject &object, const FrameTime &time, bool horror) const
    {
        Transform transform = object.transform;
        if (horror && object.horrorAnimated)
        {
            transform.position.y += 0.12f * (1.0f + std::sin(time.elapsedTime * 3.0f));
            transform.rotation.z += 4.0f * std::sin(time.elapsedTime * 11.0f);
        }
        return glm::translate(transform.getModelMatrix(), object.modelOffset);
    }

    void Scene::draw(const ShaderProgram &shader, const Environment &environment, const FrameTime &time, bool horror, glm::vec3 eye) const{
        lighting_.upload(shader);
        shader.setVec3("viewPos", eye);
        shader.setBool("textureOnly", false);
        environment.draw(shader, bounds, outdoor, eye);
        for (const WorldObject &object : objects)
        {
            if (!object.visible || !object.model || (object.horrorOnly && !horror))
                continue;
            if (object.interaction) {
                object.interaction->setTransform(object.transform);
                object.interaction->draw(shader, [&](std::string_view material)
                                         { return materialEmission(object, material); });
            } else {
                shader.setMat4("model", objectModelMatrix(object, time, horror));
                object.model->Draw(shader, [&](std::string_view material)
                                   { return materialEmission(object, material); });
            }
        }
    }

    glm::vec3 Scene::getObjectCenter(int index) const
    {
        const WorldObject &object = objects.at(index);
        float height = (object.model->maxBounds.y - object.model->minBounds.y) * object.transform.scale.y;
        return object.transform.position + glm::vec3(0.0f, height * 0.5f, 0.0f);
    }

    glm::vec3 Scene::getInteractionCameraPosition(int index) const
    {
        const WorldObject &object = objects.at(index);
        return getObjectCenter(index) + object.cameraOffset;
    }

    void Scene::setupInteractions()
    {
        for (WorldObject& object : objects) {
            if (!object.interactive)
                continue;
            InteractionConfig config;
            config.range = object.interactionRange;
            config.maxViewAngleDeg = object.maxViewAngleDeg;
            if (object.name == "Alphabet wall"){
                config.holdTime = 0.0f;
            }
            float height = (object.model->maxBounds.y - object.model->minBounds.y) * object.transform.scale.y;
            // The config uses model coordinates; the scene stores camera offsets in metres.
            config.targetOffset = glm::vec3(0, height * 0.5f, 0) / object.transform.scale;
            if (object.name == "Castle Byers") {
                config.targetOffset.y = 1.0f / object.transform.scale.y;
}
            if (object.name == "Vintage BMX bicycle")
            {
                config.targetOffset.y += 0.4f / object.transform.scale.y;
            }
            config.cameraOffset = config.targetOffset + object.cameraOffset / object.transform.scale;
            object.interaction = std::make_shared<InteractiveObject>(
                object.name, object.model.get(), object.transform, config);
            object.interaction->setModelOffset(object.modelOffset);
if (object.name == "Campfire") {
    for (const char* piece : {"Charred_Log", "Burnt_Endgrain"}) {
        AnimationSpec pop;
        pop.type = AnimationType::Translate;
        pop.part = piece;
        pop.offset = glm::vec3(0.0f, 0.06f, 0.0f) / object.transform.scale;
        pop.returnToStart = true;
        pop.duration = 0.6f;
        object.interaction->addAnimation(pop);
    }

    AnimationSpec embers;
    embers.type = AnimationType::ColorChange;
    embers.part = "Clinker_18";
    embers.targetColor = {3.0f, 1.4f, 0.4f};
    embers.returnToStart = true;
    embers.delay = 0.4f;
    embers.duration = 3.0f;
    object.interaction->addAnimation(embers);
}
if (object.name == "Will Byers") {
    AnimationSpec shiver;
    shiver.type = AnimationType::Translate;
    shiver.offset = glm::vec3(0.015f, 0.0f, 0.0f) / object.transform.scale;
    shiver.cycles = 280;
    shiver.duration = 30.45f;
    object.interaction->addAnimation(shiver);

    AnimationSpec cold;
    cold.type = AnimationType::ColorChange;
    cold.targetColor = {0.55f, 0.75f, 1.4f};
    cold.returnToStart = true;
    cold.duration = 30.45f;
    object.interaction->addAnimation(cold);
}
            if (object.animation != ObjectMotion::None) {
                AnimationSpec turn;
                turn.duration = 2.0f;
                turn.type = AnimationType::Rotate;
                if (object.animation == ObjectMotion::Rock) {
                    turn.axis = {0,0,1};
                    turn.angleDeg = 12.0f;
                    turn.cycles = 4;
                } else {
                    turn.axis = {0,1,0};
                    turn.angleDeg = 360.0f;
                }
                object.interaction->addAnimation(turn);
                AnimationSpec lift;
                lift.type = AnimationType::Translate;
                lift.duration = 2.0f;
                lift.returnToStart = true;
                float heightChange = object.animation == ObjectMotion::Rock ? 0.05f : 0.8f;
                lift.offset = {0, heightChange / object.transform.scale.y, 0};
                object.interaction->addAnimation(lift);
            }
            if (object.name == "Walkie-talkie") {
                AnimationSpec antenna;
                antenna.type = AnimationType::Translate;
                antenna.part = "Antenna";
                antenna.offset = {0.0f, -0.066f / object.transform.scale.y, 0.0f};
                antenna.returnToStart = true;
                antenna.delay = 0.0f;
                antenna.duration = 1.2f;
                object.interaction->addAnimation(antenna);

                AnimationSpec light;
                light.type = AnimationType::ColorChange;
                light.part = "TX_Red";
                light.targetColor = {3.0f, 0.6f, 0.6f};
                light.cycles = 6;
                light.delay = 0.0f;
                light.duration = 1.2f;
                object.interaction->addAnimation(light);
            }
            if (object.name == "Warning sign") {
                AnimationSpec swing;
                swing.type = AnimationType::Rotate;
                swing.part = "Lower_Board";
                swing.pivot = glm::vec3(0.02f, 0.995f, 0.04f) / object.transform.scale;
                swing.axis = {0.0f, 0.0f, 1.0f};
                swing.angleDeg = 20.0f;
                swing.cycles = 3;
                swing.duration = 2.0f;
                object.interaction->addAnimation(swing);

                AnimationSpec swing2;
                swing2.type = AnimationType::Rotate;
                swing2.part = "Upper_Board";
                swing2.pivot = glm::vec3(0.02f, 1.245f, 0.04f) / object.transform.scale;  
                swing2.axis = {0.0f, 0.0f, 1.0f};
                swing2.angleDeg = 20.0f;
                swing2.cycles = 3;
                swing2.duration = 2.0f;
                object.interaction->addAnimation(swing2);

                AnimationSpec glow;
                glow.type = AnimationType::ColorChange;
                glow.part = "Upper_Board";
                glow.targetColor = {2.0f, 0.5f, 0.5f};
                glow.returnToStart = true;
                glow.duration = 2.0f;
                object.interaction->addAnimation(glow);

                AnimationSpec glow2;
                glow2.type = AnimationType::ColorChange;
                glow2.part = "Lower_Board";
                glow2.targetColor = {2.0f, 0.5f, 0.5f};
                glow2.returnToStart = true;
                glow2.duration = 2.0f;
                object.interaction->addAnimation(glow2);

            }

            if (object.name == "Castle Byers") {
                AnimationSpec flutter;
flutter.type = AnimationType::Translate;
flutter.part = "EntranceCurtain";
flutter.offset = glm::vec3(0.0f, 0.0f, 0.06f) / object.transform.scale;
flutter.cycles = 6;
flutter.duration = 0.8f;
object.interaction->addAnimation(flutter);
                AnimationSpec curtain;
                curtain.type = AnimationType::Scale;
                curtain.part = "EntranceCurtain";
                curtain.duration = 2.0f;
                curtain.delay = 0.8f;
                curtain.targetScale = {1.0f, 0.05f, 1.0f};
                curtain.pivot = {0.0f, 2.0f / object.transform.scale.y, 0.0f};
                curtain.returnToStart = false;

                object.interaction->addAnimation(curtain);
            }
            if (object.name == "Telephone") {
                AnimationSpec ring;
                ring.type = AnimationType::Translate;
                ring.part = "Handset";
                ring.offset = glm::vec3(0.0f, 0.01f, 0.0f) / object.transform.scale;
                ring.cycles = 10;
                ring.duration = 0.6f;
                object.interaction->addAnimation(ring);

                AnimationSpec lift;
                lift.type = AnimationType::Translate;
                lift.part = "Handset";
                lift.offset = glm::vec3(0.0f, 0.12f, 0.06f) / object.transform.scale;
                lift.delay = 0.6f;
                lift.duration = 0.8f;
                object.interaction->addAnimation(lift);

                AnimationSpec dial;
                dial.type = AnimationType::Rotate;
                dial.part = "Acrylic_Perforated_Dial_Finger_Wheel";
                dial.pivot = glm::vec3(0.020f, 0.79f, 0.016f) / object.transform.scale;
                dial.axis = {0.0f, 1.0f, 0.35f};
                dial.angleDeg = 300.0f;
                dial.returnToStart = true;
                dial.delay = 1.4f;
                dial.duration = 1.2f;
                object.interaction->addAnimation(dial);
            }
            if (object.name == "Television") {
                AnimationSpec lean;
                lean.type = AnimationType::Rotate;
                lean.pivot = glm::vec3(0.0f, 0.0f, 0.25f) / object.transform.scale;
                lean.axis = {1.0f, 0.0f, 0.0f};
                lean.angleDeg = 12.0f;
                lean.returnToStart = true;
                lean.duration = 1.2f;
                object.interaction->addAnimation(lean);

                AnimationSpec flicker;
                flicker.type = AnimationType::ColorChange;
                flicker.targetColor = {0.15f, 0.15f, 0.25f};
                flicker.cycles = 8;
                flicker.duration = 1.5f;
                object.interaction->addAnimation(flicker);
            }
           if (object.name == "Brown lamp") {
                for (const char* piece : {"Frosted_Incandescent_Bulb", "Braided_Shade_Binding"}) {
                    AnimationSpec swing;
                    swing.type = AnimationType::Rotate;
                    swing.part = piece;
                    swing.pivot = glm::vec3(0.0f, 1.29f, 0.0f) / object.transform.scale;
                    swing.axis = {0.0f, 0.0f, 1.0f};
                    swing.angleDeg = 15.0f;
                    swing.cycles = 4;
                    swing.duration = 1.8f;
                    object.interaction->addAnimation(swing);
                }

                AnimationSpec flicker;
                flicker.type = AnimationType::ColorChange;
                flicker.part = "Frosted_Incandescent_Bulb";
                flicker.targetColor = {2.5f, 2.1f, 1.4f};
                flicker.cycles = 8;
                flicker.duration = 1.8f;
                object.interaction->addAnimation(flicker);
            }
            if (object.name == "Vintage bookshelf") {
                for (const char* piece : {"Vase_Bowl_and_Rattan_Shelf_Book", "Vase_Bowl_and_Rattan_Shelf_Paper"}) {
                    AnimationSpec rattle;
                    rattle.type = AnimationType::Translate;
                    rattle.part = piece;
                    rattle.offset = glm::vec3(0.0f, 0.0f, 0.04f) / object.transform.scale;
                    rattle.cycles = 6;
                    rattle.duration = 1.5f;
                    object.interaction->addAnimation(rattle);
                }

                AnimationSpec hop;
                hop.type = AnimationType::Translate;
                hop.part = "Vase_Bowl_and_Rattan_Shelf_Willow";
                hop.offset = glm::vec3(0.0f, 0.08f, 0.0f) / object.transform.scale;
                hop.returnToStart = true;
                hop.delay = 0.3f;
                hop.duration = 0.6f;
                object.interaction->addAnimation(hop);
                AnimationSpec amber;
amber.type = AnimationType::ColorChange;
amber.part = "Vase_Bowl_and_Rattan_Shelf_Amber";
amber.targetColor = {2.5f, 1.5f, 0.5f};
amber.returnToStart = true;
amber.duration = 4.0f;
object.interaction->addAnimation(amber);
            }
            HorrorIdleSpec shake;
            shake.axis = {0,0,1};
            shake.angleDeg = object.horrorAnimated ? 4.0f : 0.0f;
            shake.speed = 1.75f;
            object.interaction->setHorrorIdle(shake);
        }
    }

    std::vector<InteractiveObject*> Scene::getInteractiveObjects() const
    {
        std::vector<InteractiveObject*> result;
        for (const WorldObject& object : objects)
            if (object.visible && object.interaction)
                result.push_back(object.interaction.get());
        return result;
    }

    std::vector<Obstacle> Scene::getObstacles() const
    {
        std::vector<Obstacle> result;
        FrameTime time(0);
        for (const WorldObject& object : objects) {
            if (!object.visible || !object.solid || !object.model)
                continue;
            glm::vec3 low(1e10f), high(-1e10f);
            glm::mat4 model = objectModelMatrix(object, time, false);
            // Transform all eight corners so rotated furniture has the right bounds.
            for (int x = 0; x < 2; ++x)
                for (int y = 0; y < 2; ++y)
                    for (int z = 0; z < 2; ++z) {
                        glm::vec3 corner(x ? object.model->maxBounds.x : object.model->minBounds.x,
                                         y ? object.model->maxBounds.y : object.model->minBounds.y,
                                         z ? object.model->maxBounds.z : object.model->minBounds.z);
                        glm::vec3 world = glm::vec3(model * glm::vec4(corner,1));
                        low = glm::min(low,world);
                        high = glm::max(high,world);
                    }
            result.push_back({low.x,low.z,high.x,high.z});
        }
        return result;
    }

    void Scene::resetAnimations()
    {
        for (WorldObject& object : objects) {
            object.transform = object.startTransform;
            if (object.interaction)
                object.interaction->resetToInitialState();
        }
    }
}

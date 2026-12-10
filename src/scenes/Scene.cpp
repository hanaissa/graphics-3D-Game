#include "Scene.h"
#include "../graphics/Model3D.h"
#include "../lighting/ShaderProgram.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace stranger_things
{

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
            if (object.name == "Castle Byers") {
                AnimationSpec curtain;
                curtain.type = AnimationType::Scale;
                curtain.part = "EntranceCurtain";
                curtain.duration = 2.0f;
                curtain.targetScale = {1.0f, 0.05f, 1.0f};
                curtain.pivot = {0.0f, 2.0f / object.transform.scale.y, 0.0f};
                curtain.returnToStart = false;

                object.interaction->addAnimation(curtain);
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

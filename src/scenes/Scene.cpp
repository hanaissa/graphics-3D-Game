#include "Scene.h"
#include "../graphics/Model3D.h"
#include "../lighting/ShaderProgram.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace stranger_things
{

    void Scene::addObject(const std::string &objectName, const std::string &path,
                          glm::vec3 position, float height, bool interactive,
                          ObjectAnimation animation, float yaw, bool horrorAnimated, float importRotationX)
    {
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
        objects.push_back(std::move(object));
    }

    void Scene::update(const FrameTime &time)
    {
        for (WorldObject &object : objects)
        {
            if (object.animationTime < 0.0f)
                continue;
            object.animationTime += time.deltaTime;
            object.transform = object.startTransform;
            if (object.animationTime >= 2.0f)
            {
                object.animationTime = -1.0f;
                continue;
            }
            float progress = object.animationTime / 2.0f;
            float envelope = std::sin(progress * 3.14159265f);
            if (object.animation == ObjectAnimation::Rock)
                 object.transform.rotation.z +=std::sin(progress * 24.0f) * 12.0f * envelope;
            else {
                object.transform.position.y += envelope * 1.0f;
                object.transform.rotation.y += progress * 360.0f;
            }
        }
    }

    std::size_t Scene::reservePointLight(const Light &light)
    {
        const auto slot = lighting_.pointLightCount();
        if (!lighting_.addPointLight(light))
            throw std::runtime_error("Scene point-light budget exceeded");
        return slot;
    }

    void Scene::updateLighting(const FrameTime &time, bool horror, glm::vec3 eye, glm::vec3 direction)
    {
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

    void Scene::draw(const ShaderProgram &shader, const Environment &environment,
                     const FrameTime &time, bool horror, glm::vec3 eye) const
    {
        lighting_.upload(shader);
        shader.setVec3("viewPos", eye);
        shader.setBool("textureOnly", false);
        environment.draw(shader, bounds, outdoor, eye);
        for (const WorldObject &object : objects)
        {
            if (!object.visible || !object.model)
                continue;
            shader.setMat4("model", objectModelMatrix(object, time, horror));
            object.model->Draw(shader, [&](std::string_view material)
                               { return materialEmission(object, material); });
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

    int Scene::findInteractiveObject(glm::vec3 eye, glm::vec3 direction) const
    {
        int nearest = -1;
        float nearestDistance = 1000.0f;

        for (std::size_t i = 0; i < objects.size(); ++i)
        {
            if (!objects[i].interactive || !objects[i].visible)
                continue;

            glm::vec3 offset = getObjectCenter(static_cast<int>(i)) - eye;
            offset.y = 0.0f;

            glm::vec3 flatDirection = direction;
            flatDirection.y = 0.0f;

            float distance = glm::length(offset);

            if (distance <= objects[i].interactionRange &&
                distance < nearestDistance &&
                (distance < 0.001f ||
                 glm::dot(glm::normalize(offset), glm::normalize(flatDirection)) >=
                     std::cos(glm::radians(objects[i].maxViewAngleDeg))))
            {
                nearestDistance = distance;
                nearest = static_cast<int>(i);
            }
        }

        return nearest;
    }

    bool Scene::interact(int index)
    {
        if (index < 0 || index >= static_cast<int>(objects.size()) ||
            !objects[index].interactive || !objects[index].visible || isAnimating())
            return false;
        objects[index].animationTime = 0.0f;
        std::cout << "Interacting with " << objects[index].name << '\n';
        return true;
    }

    bool Scene::isAnimating() const
    {
        for (const WorldObject &object : objects)
            if (object.animationTime >= 0.0f)
                return true;
        return false;
    }

    void Scene::resetAnimations()
    {
        for (WorldObject &object : objects)
        {
            object.transform = object.startTransform;
            object.animationTime = -1.0f;
        }
    }
}

#include "Scene.h"
#include "../graphics/Model3D.h"
#include "../lighting/ShaderProgram.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace stranger_things {

void Scene::addObject(const std::string& objectName, const std::string& path,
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

void Scene::update(const FrameTime& time)
{
    for (WorldObject& object : objects) {
        if (object.animationTime < 0.0f)
            continue;
        object.animationTime += time.deltaTime;
        object.transform = object.startTransform;
        if (object.animationTime >= 2.0f) {
            object.animationTime = -1.0f;
            continue;
        }
        float progress = object.animationTime / 2.0f;
        float envelope = std::sin(progress * 3.14159265f);
        if (object.animation == ObjectAnimation::Rock)
            object.transform.rotation.z += std::sin(progress * 24.0f) * 12.0f * envelope;
        else {
            object.transform.position.y += envelope * 1.0f;
            object.transform.rotation.y += progress * 360.0f;
        }
    }
}

void Scene::draw(const ShaderProgram& shader, const Environment& environment,
                 const FrameTime& time, bool horror, glm::vec3 eye) const
{
    LightingManager lighting;
    Light sun;
    sun.type = LightType::Directional;
    sun.direction = {-0.3f,-1.0f,-0.4f};
    sun.ambient = outdoor ? glm::vec3(0.20f,0.23f,0.29f) : glm::vec3(0.30f,0.25f,0.19f);
    sun.diffuse = outdoor ? glm::vec3(0.45f,0.50f,0.65f) : glm::vec3(0.65f,0.55f,0.40f);
    if (horror) {
        sun.ambient = {0.10f,0.025f,0.035f};
        sun.diffuse = {0.42f,0.06f,0.08f};
    }
    lighting.setDirectionalLight(sun);
    Light bulb;
    bulb.position = {-2.0f,2.5f,-1.0f};
    bulb.diffuse = horror ? glm::vec3(1.0f,0.05f,0.02f) : glm::vec3(1.0f,0.75f,0.40f);
    bulb.intensity = horror ? 0.5f + 0.5f * std::sin(time.elapsedTime * 17.0f) : 1.0f;
    lighting.addPointLight(bulb);
    lighting.upload(shader);
    shader.setVec3("viewPos", eye);
    shader.setBool("textureOnly", false);
    environment.draw(shader, bounds, outdoor);
    for (const WorldObject& object : objects) {
        if (!object.visible || !object.model)
            continue;
        Transform transform = object.transform;
        if (horror && object.horrorAnimated) {
            transform.position.y += 0.12f * (1.0f + std::sin(time.elapsedTime * 3.0f));
            transform.rotation.z += 4.0f * std::sin(time.elapsedTime * 11.0f);
        }
        glm::mat4 model = transform.getModelMatrix();
        model = glm::translate(model, object.modelOffset);
        shader.setMat4("model", model);
        object.model->Draw(shader);
    }
}

glm::vec3 Scene::getObjectCenter(int index) const
{
    const WorldObject& object = objects.at(index);
    float height = (object.model->maxBounds.y - object.model->minBounds.y) * object.transform.scale.y;
    return object.transform.position + glm::vec3(0.0f, height * 0.5f, 0.0f);
}

int Scene::findInteractiveObject(glm::vec3 eye, glm::vec3 direction) const
{
    int nearest = -1;
    float nearestDistance = 3.0f;
    for (std::size_t i = 0; i < objects.size(); ++i) {
        if (!objects[i].interactive || !objects[i].visible)
            continue;
        glm::vec3 offset = getObjectCenter(static_cast<int>(i)) - eye;
        float distance = glm::length(offset);
        if (distance < nearestDistance && (distance < 0.001f ||
            glm::dot(glm::normalize(offset), glm::normalize(direction)) > 0.65f)) {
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
    for (const WorldObject& object : objects)
        if (object.animationTime >= 0.0f)
            return true;
    return false;
}

void Scene::resetAnimations()
{
    for (WorldObject& object : objects) {
        object.transform = object.startTransform;
        object.animationTime = -1.0f;
    }
}
}

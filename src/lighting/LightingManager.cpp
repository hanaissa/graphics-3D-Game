#include "LightingManager.h"
#include "ShaderProgram.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace stranger_things {
namespace {

float finiteOr(float value, float fallback)
{
    if (std::isfinite(value)) {
        return value;
    }
    return fallback;
}

glm::vec3 finiteVector(glm::vec3 value, float fallback)
{
    return {finiteOr(value.x, fallback), finiteOr(value.y, fallback),
            finiteOr(value.z, fallback)};
}

glm::vec3 nonnegativeColor(glm::vec3 value)
{
    return glm::max(finiteVector(value, 0.0f), glm::vec3(0.0f));
}

Light sanitized(Light light, LightType type)
{
    const Light defaults;
    light.type = type;
    light.position = finiteVector(light.position, 0.0f);
    // Scale first so a very large finite direction cannot overflow its length.
    light.direction = finiteVector(light.direction, 0.0f);
    const float largest = std::max({std::abs(light.direction.x),
                                    std::abs(light.direction.y),
                                    std::abs(light.direction.z)});
    if (largest > 0.0f) {
        light.direction = glm::normalize(light.direction / largest);
    } else {
        light.direction = defaults.direction;
    }
    light.ambient = nonnegativeColor(light.ambient);
    light.diffuse = nonnegativeColor(light.diffuse);
    light.specular = nonnegativeColor(light.specular);
    light.intensity = std::max(0.0f, finiteOr(light.intensity, defaults.intensity));
    light.constant = std::max(0.0001f, finiteOr(light.constant, defaults.constant));
    light.linear = std::max(0.0f, finiteOr(light.linear, defaults.linear));
    light.quadratic = std::max(0.0f, finiteOr(light.quadratic, defaults.quadratic));

    constexpr float minConeGapDegrees = 0.1f;
    light.outerAngleDegrees = std::clamp(
        finiteOr(light.outerAngleDegrees, defaults.outerAngleDegrees), 0.2f, 89.0f);
    light.innerAngleDegrees = std::clamp(
        finiteOr(light.innerAngleDegrees, defaults.innerAngleDegrees), 0.1f,
        light.outerAngleDegrees - minConeGapDegrees);
    return light;
}

void uploadColors(const ShaderProgram& shader, const std::string& prefix, const Light& light)
{
    shader.setVec3(prefix + ".ambient", light.ambient * light.intensity);
    shader.setVec3(prefix + ".diffuse", light.diffuse * light.intensity);
    if (light.type != LightType::Directional)
        shader.setVec3(prefix + ".specular", light.specular * light.intensity);
}

void uploadPositional(const ShaderProgram& shader, const std::string& prefix, const Light& light)
{
    shader.setVec3(prefix + ".position", light.position);
    shader.setFloat(prefix + ".constant", light.constant);
    shader.setFloat(prefix + ".linear", light.linear);
    shader.setFloat(prefix + ".quadratic", light.quadratic);
    uploadColors(shader, prefix, light);
}

} // namespace

LightingManager::LightingManager()
{
    directional_.type = LightType::Directional;
    directional_.enabled = false;
    spot_.type = LightType::Spot;
    spot_.enabled = false;
}

void LightingManager::setDirectionalLight(const Light& light)
{
    directional_ = sanitized(light, LightType::Directional);
}

void LightingManager::setSpotLight(const Light& light)
{
    spot_ = sanitized(light, LightType::Spot);
}

bool LightingManager::addPointLight(const Light& light)
{
    if (pointCount_ == MaxPointLights)
        return false;
    points_[pointCount_++] = sanitized(light, LightType::Point);
    return true;
}

bool LightingManager::updatePointLight(std::size_t index, const Light& light)
{
    if (index >= pointCount_)
        return false;
    points_[index] = sanitized(light, LightType::Point);
    return true;
}

void LightingManager::clearPointLights()
{
    pointCount_ = 0;
}

void LightingManager::upload(const ShaderProgram& shader) const
{
    shader.setBool("dirEnabled", directional_.enabled);
    if (directional_.enabled) {
        shader.setVec3("dirLight.direction", directional_.direction);
        uploadColors(shader, "dirLight", directional_);
    }

    int activePoints = 0;
    for (std::size_t i = 0; i < pointCount_; ++i) {
        if (points_[i].enabled) {
            const auto prefix = "pointLights[" + std::to_string(activePoints) + "]";
            uploadPositional(shader, prefix, points_[i]);
            ++activePoints;
        }
    }
    shader.setInt("pointLightCount", activePoints);

    shader.setBool("spotEnabled", spot_.enabled);
    if (spot_.enabled) {
        uploadPositional(shader, "spotLight", spot_);
        shader.setVec3("spotLight.direction", spot_.direction);
        shader.setFloat("spotLight.cutOff", std::cos(glm::radians(spot_.innerAngleDegrees)));
        shader.setFloat("spotLight.outerCutOff", std::cos(glm::radians(spot_.outerAngleDegrees)));
    }
}

} // namespace stranger_things

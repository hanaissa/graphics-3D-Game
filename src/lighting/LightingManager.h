#pragma once

#include "Light.h"

#include <array>
#include <cstddef>

namespace stranger_things {

class ShaderProgram;

class LightingManager {
public:
    static constexpr std::size_t MaxPointLights = 16;

    LightingManager();

    void setDirectionalLight(const Light& light);
    void setSpotLight(const Light& light);
    bool addPointLight(const Light& light);
    bool updatePointLight(std::size_t index, const Light& light);
    void clearPointLights();
    std::size_t pointLightCount() const { return pointCount_; }
    const Light& pointLight(std::size_t index) const { return points_.at(index < pointCount_ ? index : MaxPointLights); }
    const Light& directionalLight() const { return directional_; }
    const Light& spotLight() const { return spot_; }

    // The caller must bind the world shader before uploading lights.
    void upload(const ShaderProgram& shader) const;

private:
    Light directional_;
    Light spot_;
    std::array<Light, MaxPointLights> points_{};
    std::size_t pointCount_ = 0;
};

} // namespace stranger_things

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

    // The caller must bind the world shader before uploading lights.
    void upload(const ShaderProgram& shader) const;

private:
    Light directional_;
    Light spot_;
    std::array<Light, MaxPointLights> points_{};
    std::size_t pointCount_ = 0;
};

} // namespace stranger_things

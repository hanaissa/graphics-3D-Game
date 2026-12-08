#pragma once

#include "Light.h"

#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace stranger_things {

class AlphabetLightController {
public:
    struct Bulb {
        std::string material;
        glm::vec3 color{0};
        glm::vec3 position{0};
    };

    struct Emission {
        glm::vec3 color{0};
        float intensity = 0;
    };

    struct Timing {
        double letterDuration = 0.55;
        double letterGap = 0.18;
        double wordGap = 0.65;
        bool repeat = false;
    };

    explicit AlphabetLightController(const std::filesystem::path& mapPath,
                                     float emissionIntensity = 1.0f);

    const std::array<Bulb, 26>& bulbs() const { return bulbs_; }
    std::optional<char> activeLetter() const { return active_; }
    bool isPlaying() const { return playing_; }

    bool activateLetter(char letter);
    void stop();
    bool startMessage(std::string_view message, const Timing& timing);
    bool playHelp();
    bool playRun();
    bool playByersCastle();
    // The named helpers leave this cursor alone. At the end, return false.
    bool playNextMessage();
    // Stop playback and rewind the story cursor to HELP.
    void resetMessageSequence();

    bool replay();
    void update(double deltaTime);

    Emission emissionFor(std::string_view material) const;
    std::optional<Light> activePointLight(const glm::mat4& wallModel) const;

private:
    struct Phase {
        double end;
        char letter; // NUL marks an off interval.
    };

    std::array<Bulb, 26> bulbs_;
    float emissionIntensity_;
    std::vector<Phase> phases_;
    std::optional<char> active_;
    double elapsed_ = 0;
    bool playing_ = false;
    bool repeat_ = false;
    std::size_t nextStoryMessage_ = 0;
};

} // namespace stranger_things

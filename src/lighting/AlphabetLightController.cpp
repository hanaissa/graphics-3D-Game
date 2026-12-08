#include "AlphabetLightController.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <locale>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace stranger_things {
namespace {

constexpr std::array<std::string_view, 3> storyMessages{"HELP", "RUN", "BYERS CASTLE"};
constexpr AlphabetLightController::Timing storyTiming{0.8, 0.3, 1.2, false};

char upperLetter(char letter)
{
    if (letter >= 'a' && letter <= 'z')
        return static_cast<char>('A' + letter - 'a');
    if (letter >= 'A' && letter <= 'Z')
        return letter;
    return '\0';
}

glm::vec3 readVector(std::string text)
{
    std::replace(text.begin(), text.end(), ',', ' ');
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    glm::vec3 value{0};
    if (!(input >> value.x >> value.y >> value.z) ||
        !std::isfinite(value.x) || !std::isfinite(value.y) || !std::isfinite(value.z))
        throw std::runtime_error("Invalid bulb vector");
    return value;
}

std::array<AlphabetLightController::Bulb, 26> readBulbs(const std::filesystem::path& path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Cannot open bulb map: " + path.string());
    const std::string json((std::istreambuf_iterator<char>(file)), {});
    if (file.bad())
        throw std::runtime_error("Cannot read bulb map: " + path.string());

    // Validate the exporter schema and field order used by Bulb_Map.json.
    const std::regex header(
        R"(\s*\{\s*"units"\s*:\s*"meters"\s*,\s*"up"\s*:\s*"\+Y"\s*,\s*"front"\s*:\s*"\+Z"\s*,\s*"bulbs"\s*:\s*\[\s*)");
    const std::string number = R"(-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)";
    const std::string vector = "\\[\\s*(" + number + "\\s*,\\s*" + number +
                               "\\s*,\\s*" + number + ")\\s*\\]";
    const std::regex record(
        R"json(\s*\{\s*"letter"\s*:\s*"([A-Z])"\s*,\s*"mesh"\s*:\s*"(Bulb_[A-Z])"\s*,\s*"material"\s*:\s*"(Lens_[A-Z])"\s*,\s*"color"\s*:\s*"[a-z]+"\s*,\s*"linear_RGB"\s*:\s*)json" +
        vector + R"(\s*,\s*"position_m"\s*:\s*)" + vector + R"(\s*\}\s*)");
    const std::regex footer(R"(\s*\]\s*\}\s*)");

    std::array<AlphabetLightController::Bulb, 26> bulbs{};
    auto cursor = json.cbegin();
    std::smatch match;
    const auto consume = [&](const std::regex& pattern) {
        if (!std::regex_search(cursor, json.cend(), match, pattern,
                               std::regex_constants::match_continuous))
            throw std::runtime_error("Invalid bulb map schema: " + path.string());
        cursor = match[0].second;
    };
    consume(header);
    for (std::size_t i = 0; i < bulbs.size(); ++i) {
        if (i != 0) {
            if (cursor == json.cend() || *cursor != ',')
                throw std::runtime_error("Expected 26 comma-separated bulb records");
            ++cursor;
        }
        consume(record);
        const char letter = match[1].str()[0];
        auto& bulb = bulbs[letter - 'A'];
        if (!bulb.material.empty() || match[2].str().back() != letter ||
            match[3].str().back() != letter)
            throw std::runtime_error("Duplicate or mismatched bulb record");
        bulb.material = match[3].str();
        bulb.color = readVector(match[4].str());
        bulb.position = readVector(match[5].str());
        if (bulb.color.x < 0 || bulb.color.y < 0 || bulb.color.z < 0)
            throw std::runtime_error("Bulb colors must be nonnegative linear RGB");
    }
    consume(footer);
    if (cursor != json.cend())
        throw std::runtime_error("Unexpected data after bulb map");
    return bulbs;
}

} // namespace

AlphabetLightController::AlphabetLightController(const std::filesystem::path& mapPath,
                                                 float emissionIntensity)
    : bulbs_(readBulbs(mapPath)), emissionIntensity_(emissionIntensity)
{
    if (!std::isfinite(emissionIntensity_) || emissionIntensity_ < 0)
        throw std::invalid_argument("Emission intensity must be finite and nonnegative");
}

bool AlphabetLightController::activateLetter(char letter)
{
    const char upper = upperLetter(letter);
    if (upper == '\0')
        return false;
    stop();
    active_ = upper;
    return true;
}

void AlphabetLightController::stop()
{
    active_.reset();
    elapsed_ = 0;
    playing_ = false;
}

bool AlphabetLightController::startMessage(std::string_view message, const Timing& timing)
{
    if (!std::isfinite(timing.letterDuration) || !std::isfinite(timing.letterGap) ||
        !std::isfinite(timing.wordGap) || timing.letterDuration <= 0 ||
        timing.letterGap <= 0 || timing.wordGap <= timing.letterGap)
        return false;

    std::vector<Phase> phases;
    double end = 0;
    bool wordBreak = false;
    const auto addPhase = [&](double duration, char letter) {
        const double next = end + duration;
        if (!std::isfinite(next) || next <= end)
            return false;
        end = next;
        phases.push_back({end, letter});
        return true;
    };
    for (char character : message) {
        if (character == ' ') {
            wordBreak = true;
            continue;
        }
        const char letter = upperLetter(character);
        if (letter == '\0')
            return false;
        if (!phases.empty() &&
            !addPhase(wordBreak ? timing.wordGap : timing.letterGap, '\0'))
            return false;
        if (!addPhase(timing.letterDuration, letter))
            return false;
        wordBreak = false;
    }
    if (phases.empty() || (timing.repeat && !addPhase(timing.wordGap, '\0')))
        return false;

    phases_.swap(phases);
    repeat_ = timing.repeat;
    return replay();
}

bool AlphabetLightController::playHelp()
{
    return startMessage(storyMessages[0], storyTiming);
}

bool AlphabetLightController::playRun()
{
    return startMessage(storyMessages[1], storyTiming);
}

bool AlphabetLightController::playByersCastle()
{
    return startMessage(storyMessages[2], storyTiming);
}

bool AlphabetLightController::playNextMessage()
{
    if (nextStoryMessage_ >= storyMessages.size())
        return false;
    if (!startMessage(storyMessages[nextStoryMessage_], storyTiming))
        return false;
    ++nextStoryMessage_;
    return true;
}

void AlphabetLightController::resetMessageSequence()
{
    stop();
    nextStoryMessage_ = 0;
}

bool AlphabetLightController::replay()
{
    if (phases_.empty())
        return false;
    elapsed_ = 0;
    active_ = phases_.front().letter;
    playing_ = true;
    return true;
}

void AlphabetLightController::update(double deltaTime)
{
    if (!playing_ || !std::isfinite(deltaTime) || deltaTime <= 0)
        return;

    const double duration = phases_.back().end;
    double remaining = duration - elapsed_;
    if (repeat_) {
        deltaTime = std::fmod(deltaTime, duration);
        if (deltaTime >= remaining)
            elapsed_ = deltaTime - remaining;
        else
            elapsed_ += deltaTime;
        // Addition may round to the endpoint even when the step is smaller.
        if (elapsed_ >= duration)
            elapsed_ = 0;
    } else {
        if (deltaTime >= remaining) {
            stop();
            return;
        }
        elapsed_ += deltaTime;
    }

    const auto phase = std::upper_bound(phases_.begin(), phases_.end(), elapsed_,
        [](double time, const Phase& entry) { return time < entry.end; });
    if (phase == phases_.end()) {
        stop();
    } else if (phase->letter == '\0') {
        active_.reset();
    } else {
        active_ = phase->letter;
    }
}

AlphabetLightController::Emission AlphabetLightController::emissionFor(std::string_view material) const
{
    if (active_) {
        const auto& bulb = bulbs_[*active_ - 'A'];
        if (material == bulb.material)
            return {bulb.color, emissionIntensity_};
    }
    return {};
}

std::optional<Light> AlphabetLightController::activePointLight(const glm::mat4& wallModel) const
{
    if (!active_)
        return std::nullopt;
    const auto& bulb = bulbs_[*active_ - 'A'];
    Light point;
    point.position = glm::vec3(wallModel * glm::vec4(bulb.position, 1.0f));
    point.ambient = glm::vec3(0);
    point.diffuse = bulb.color;
    point.specular = glm::vec3(0);
    return point;
}

} // namespace stranger_things

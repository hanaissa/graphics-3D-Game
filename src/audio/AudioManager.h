#pragma once
#include <map>
#include <memory>
#include <string>
#include <miniaudio.h>

namespace stranger_things {

class AudioManager {
public:
    AudioManager();
    ~AudioManager();

    void load(const std::string& name, const std::string& path, bool loop = false);
    void play(const std::string& name, float volume = 1.0f);
    void stop(const std::string& name);
    void setVolume(const std::string& name, float volume);

private:
    ma_engine engine{};
    bool ready = false;
    std::map<std::string, std::unique_ptr<ma_sound>> sounds;
};

}
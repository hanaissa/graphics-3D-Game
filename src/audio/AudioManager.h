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
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    bool isReady() const;
    void load(const std::string& name, const std::string& path, bool loop = false);
    void play(const std::string& name, float volume = 1.0f);
    void stop(const std::string& name);
    void stopAll();
    void setVolume(const std::string& name, float volume);
    bool isPlaying(const std::string& name) const;

private:
    ma_engine engine{};
    bool ready = false;
    std::map<std::string, std::unique_ptr<ma_sound>> sounds;
};

}

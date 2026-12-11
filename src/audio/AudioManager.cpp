#include "AudioManager.h"

namespace stranger_things {

AudioManager::AudioManager() {
}

AudioManager::~AudioManager() {
}

bool AudioManager::isReady() const {
    return false;
}

void AudioManager::load(const std::string& name, const std::string& path, bool loop) {
    (void)name;
    (void)path;
    (void)loop;
}

void AudioManager::play(const std::string& name, float volume) {
    (void)name;
    (void)volume;
}

void AudioManager::stop(const std::string& name) {
    (void)name;
}

void AudioManager::stopAll() {
}

void AudioManager::setVolume(const std::string& name, float volume) {
    (void)name;
    (void)volume;
}

bool AudioManager::isPlaying(const std::string& name) const {
    (void)name;
    return false;
}

}

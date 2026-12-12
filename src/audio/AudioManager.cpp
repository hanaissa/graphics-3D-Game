#include "AudioManager.h"

namespace stranger_things {

AudioManager::AudioManager() {
    ready = ma_engine_init(nullptr, &engine) == MA_SUCCESS;  
}

AudioManager::~AudioManager() {
    for (auto& entry : sounds)
        ma_sound_uninit(entry.second.get());                  
    if (ready)
        ma_engine_uninit(&engine);                           
}

void AudioManager::load(const std::string& name, const std::string& path, bool loop) {
    if (!ready) return;
    auto sound = std::make_unique<ma_sound>();
    if (ma_sound_init_from_file(&engine, path.c_str(), MA_SOUND_FLAG_DECODE, nullptr, nullptr, sound.get()) != MA_SUCCESS)
        return;                                              
    ma_sound_set_looping(sound.get(), loop);
    sounds[name] = std::move(sound);
}

void AudioManager::play(const std::string& name, float volume) {
    if (!sounds.count(name)) return;
    ma_sound* sound = sounds[name].get();
    ma_sound_set_volume(sound, volume);
    ma_sound_seek_to_pcm_frame(sound, 0);                    
    ma_sound_start(sound);
}

void AudioManager::stop(const std::string& name) {
    if (sounds.count(name)) ma_sound_stop(sounds[name].get());
}

void AudioManager::setVolume(const std::string& name, float volume) {
    if (sounds.count(name)) ma_sound_set_volume(sounds[name].get(), volume);
}

}
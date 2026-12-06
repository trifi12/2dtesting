#include "AudioManager.h"

#include <array>

namespace pk {

bool AudioManager::loadAll(const std::string& audioDir) {
    const std::array<std::string, 8> names = {
        "jump", "slide", "slash", "cast", "hit", "coin", "levelup", "boss_slam"
    };
    bool ok = true;
    for (const auto& name : names) {
        sf::SoundBuffer buf;
        if (buf.loadFromFile(audioDir + "/" + name + ".wav")) {
            buffers_[name] = std::move(buf);
        } else {
            ok = false;
        }
    }
    if (bgm_.openFromFile(audioDir + "/bgm_adventure.wav")) {
        bgm_.setLooping(true);
        bgm_.setVolume(38.f);
        bgmLoaded_ = true;
    } else {
        ok = false;
    }
    return ok;
}

void AudioManager::play(const std::string& id, float volume, float pitch) {
    if (muted_) return;
    auto it = buffers_.find(id);
    if (it == buffers_.end()) return;

    activeSounds_.remove_if([](const sf::Sound& s) {
        return s.getStatus() == sf::Sound::Status::Stopped;
    });
    if (activeSounds_.size() >= 16) {
        activeSounds_.pop_front();
    }
    activeSounds_.emplace_back(it->second);
    sf::Sound& snd = activeSounds_.back();
    snd.setVolume(volume);
    snd.setPitch(pitch);
    snd.play();
}

void AudioManager::startMusic() {
    if (bgmLoaded_ && !muted_ && bgm_.getStatus() != sf::Sound::Status::Playing) {
        bgm_.play();
    }
}

void AudioManager::stopMusic() {
    if (bgmLoaded_ && bgm_.getStatus() == sf::Sound::Status::Playing) {
        bgm_.stop();
    }
}

void AudioManager::setMuted(bool muted) {
    muted_ = muted;
    if (muted_) {
        stopMusic();
        for (auto& s : activeSounds_) s.stop();
        activeSounds_.clear();
    } else {
        startMusic();
    }
}

} // namespace pk

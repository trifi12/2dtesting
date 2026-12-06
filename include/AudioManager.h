#pragma once

#include <SFML/Audio.hpp>
#include <list>
#include <string>
#include <unordered_map>

namespace pk {

class AudioManager {
public:
    bool loadAll(const std::string& audioDir);
    void play(const std::string& id, float volume = 80.f, float pitch = 1.f);
    void startMusic();
    void stopMusic();
    void setMuted(bool muted);
    bool isMuted() const { return muted_; }

private:
    std::unordered_map<std::string, sf::SoundBuffer> buffers_;
    std::list<sf::Sound> activeSounds_;
    sf::Music bgm_;
    bool bgmLoaded_ = false;
    bool muted_ = false;
};

} // namespace pk

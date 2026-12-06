#pragma once

#include "AudioManager.h"
#include "Enemy.h"
#include "Level.h"
#include "Particles.h"
#include "Player.h"

#include <SFML/Graphics.hpp>
#include <vector>

namespace pk {

enum class DisplayMode {
    Windowed = 0,
    WindowedFullscreen,
    Fullscreen
};

enum class GameScreen {
    Title,
    Playing,
    Paused,
    GameOver,
    Victory
};

class Game {
public:
    Game();
    void run();

private:
    static constexpr float kLogicalW = 640.f;
    static constexpr float kLogicalH = 360.f;

    sf::RenderWindow window_;
    sf::View gameView_;
    sf::View uiView_;
    DisplayMode displayMode_ = DisplayMode::Windowed;
    GameScreen screen_ = GameScreen::Title;

    sf::Font font_;
    bool fontLoaded_ = false;
    sf::Texture bgSky_;
    sf::Texture bgMountains_;
    sf::Texture bgTrees_;
    sf::Texture enemiesTex_;
    sf::Texture bossTex_;

    AudioManager audio_;
    Level level_;
    Player player_;
    ParticleSystem particles_;
    std::vector<Enemy> enemies_;
    std::vector<Projectile> projectiles_;

    bool bossFightStarted_ = false;
    float screenShake_ = 0.f;
    float elapsed_ = 0.f;
    int menuIndex_ = 0;

    void applyDisplayMode(DisplayMode mode);
    void updateViewport();
    void startNewGame();
    void spawnEnemies();
    void processEvents();
    void update(float dt);
    void render();
    void renderHUD();
    void renderMenuOverlay(const std::string& title, const std::string& subtitle, const std::vector<std::string>& items);
    std::string getDisplayModeLabel() const;
};

} // namespace pk

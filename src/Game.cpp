#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <optional>

namespace pk {

Game::Game() {
    applyDisplayMode(DisplayMode::Windowed);

    gameView_ = sf::View({kLogicalW * 0.5f, kLogicalH * 0.5f}, {kLogicalW, kLogicalH});
    uiView_ = sf::View({kLogicalW * 0.5f, kLogicalH * 0.5f}, {kLogicalW, kLogicalH});
    updateViewport();

    fontLoaded_ = font_.openFromFile("assets/fonts/DejaVuSans.ttf");
    if (!fontLoaded_) {
        std::ofstream err("crash_log.txt", std::ios::app);
        err << "Failed to load assets/fonts/DejaVuSans.ttf\n";
    }

    bgSky_.loadFromFile("assets/textures/bg_sky.png");
    bgMountains_.loadFromFile("assets/textures/bg_mountains.png");
    bgTrees_.loadFromFile("assets/textures/bg_trees.png");
    enemiesTex_.loadFromFile("assets/textures/enemies_sheet.png");
    bossTex_.loadFromFile("assets/textures/boss_ignis.png");

    bgSky_.setSmooth(false);
    bgMountains_.setSmooth(false);
    bgTrees_.setSmooth(false);
    enemiesTex_.setSmooth(false);
    bossTex_.setSmooth(false);

    level_.loadAssets("assets/textures");
    player_.loadAssets("assets/textures");
    audio_.loadAll("assets/audio");

    startNewGame();
    screen_ = GameScreen::Title;
}

std::string Game::getDisplayModeLabel() const {
    switch (displayMode_) {
        case DisplayMode::Windowed:           return "Windowed (1280x720)";
        case DisplayMode::WindowedFullscreen: return "Windowed Fullscreen";
        case DisplayMode::Fullscreen:         return "Fullscreen";
    }
    return "Windowed";
}

void Game::applyDisplayMode(DisplayMode mode) {
    displayMode_ = mode;
    const std::string title = "Pixel Knight: Ember Crown";

    if (mode == DisplayMode::Windowed) {
        window_.create(sf::VideoMode({1280, 720}), title, sf::Style::Default, sf::State::Windowed);
    } else if (mode == DisplayMode::WindowedFullscreen) {
        sf::VideoMode desk = sf::VideoMode::getDesktopMode();
        window_.create(desk, title, sf::Style::None, sf::State::Windowed);
        window_.setPosition({0, 0});
    } else {
        auto modes = sf::VideoMode::getFullscreenModes();
        sf::VideoMode fsMode = modes.empty() ? sf::VideoMode::getDesktopMode() : modes.front();
        window_.create(fsMode, title, sf::State::Fullscreen);
    }

    window_.setFramerateLimit(60);
    updateViewport();
}

void Game::updateViewport() {
    sf::Vector2u sz = window_.getSize();
    if (sz.x == 0 || sz.y == 0) return;

    float winRatio = static_cast<float>(sz.x) / static_cast<float>(sz.y);
    float targetRatio = kLogicalW / kLogicalH;

    sf::FloatRect viewport({0.f, 0.f}, {1.f, 1.f});
    if (winRatio > targetRatio) {
        float w = targetRatio / winRatio;
        viewport = sf::FloatRect({(1.f - w) * 0.5f, 0.f}, {w, 1.f});
    } else if (winRatio < targetRatio) {
        float h = winRatio / targetRatio;
        viewport = sf::FloatRect({0.f, (1.f - h) * 0.5f}, {1.f, h});
    }

    gameView_.setViewport(viewport);
    uiView_.setViewport(viewport);
}

void Game::startNewGame() {
    level_.buildWorld();
    player_.reset({48.f, 250.f});
    particles_.clear();
    projectiles_.clear();
    bossFightStarted_ = false;
    screenShake_ = 0.f;
    spawnEnemies();
    screen_ = GameScreen::Playing;
    audio_.startMusic();
}

void Game::spawnEnemies() {
    enemies_.clear();
    enemies_.emplace_back(EnemyKind::Slime, sf::Vector2f{270.f, 250.f});
    enemies_.emplace_back(EnemyKind::Slime, sf::Vector2f{410.f, 250.f});
    enemies_.emplace_back(EnemyKind::Bat, sf::Vector2f{520.f, 130.f});
    enemies_.emplace_back(EnemyKind::Skeleton, sf::Vector2f{930.f, 210.f});
    enemies_.emplace_back(EnemyKind::Bat, sf::Vector2f{1060.f, 120.f});
    enemies_.emplace_back(EnemyKind::Skeleton, sf::Vector2f{1250.f, 210.f});
    enemies_.emplace_back(EnemyKind::Slime, sf::Vector2f{1340.f, 250.f});
    enemies_.emplace_back(EnemyKind::Skeleton, sf::Vector2f{1560.f, 250.f});
    enemies_.emplace_back(EnemyKind::BossIgnis, sf::Vector2f{2260.f, 220.f});
}

void Game::processEvents() {
    while (const std::optional event = window_.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window_.close();
            return;
        }
        if (event->is<sf::Event::Resized>()) {
            updateViewport();
        }
        if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            if (key->code == sf::Keyboard::Key::F11) {
                int next = (static_cast<int>(displayMode_) + 1) % 3;
                applyDisplayMode(static_cast<DisplayMode>(next));
                continue;
            }
            if (key->code == sf::Keyboard::Key::M) {
                audio_.setMuted(!audio_.isMuted());
            }

            if (screen_ == GameScreen::Playing) {
                if (key->code == sf::Keyboard::Key::Escape) {
                    menuIndex_ = 0;
                    screen_ = GameScreen::Paused;
                } else if (key->code == sf::Keyboard::Key::Num1) {
                    player_.switchWeapon(WeaponType::CrimsonBlade);
                } else if (key->code == sf::Keyboard::Key::Num2) {
                    player_.switchWeapon(WeaponType::ArcaneBow);
                } else if (key->code == sf::Keyboard::Key::Num3) {
                    player_.switchWeapon(WeaponType::EmberStaff);
                } else if (key->code == sf::Keyboard::Key::Tab) {
                    player_.cycleWeapon();
                } else if (key->code == sf::Keyboard::Key::H) {
                    player_.usePotion(particles_, audio_);
                }
            } else {
                int itemCount = (screen_ == GameScreen::Title) ? 3 : (screen_ == GameScreen::Paused ? 4 : 2);
                if (key->code == sf::Keyboard::Key::Up || key->code == sf::Keyboard::Key::W) {
                    menuIndex_ = (menuIndex_ - 1 + itemCount) % itemCount;
                } else if (key->code == sf::Keyboard::Key::Down || key->code == sf::Keyboard::Key::S) {
                    menuIndex_ = (menuIndex_ + 1) % itemCount;
                } else if (key->code == sf::Keyboard::Key::Escape && screen_ == GameScreen::Paused) {
                    screen_ = GameScreen::Playing;
                } else if (key->code == sf::Keyboard::Key::Enter || key->code == sf::Keyboard::Key::Space) {
                    if (screen_ == GameScreen::Title) {
                        if (menuIndex_ == 0) startNewGame();
                        else if (menuIndex_ == 1) applyDisplayMode(static_cast<DisplayMode>((static_cast<int>(displayMode_) + 1) % 3));
                        else window_.close();
                    } else if (screen_ == GameScreen::Paused) {
                        if (menuIndex_ == 0) screen_ = GameScreen::Playing;
                        else if (menuIndex_ == 1) applyDisplayMode(static_cast<DisplayMode>((static_cast<int>(displayMode_) + 1) % 3));
                        else if (menuIndex_ == 2) startNewGame();
                        else window_.close();
                    } else {
                        if (menuIndex_ == 0) startNewGame();
                        else {
                            menuIndex_ = 0;
                            screen_ = GameScreen::Title;
                        }
                    }
                }
            }
        }
    }
}

void Game::update(float dt) {
    elapsed_ += dt;
    if (screenShake_ > 0.f) screenShake_ = std::max(0.f, screenShake_ - dt);

    if (screen_ != GameScreen::Playing) return;

    level_.update(dt);
    particles_.update(dt);

    bool meleeTriggered = false;
    sf::FloatRect meleeHitbox;
    int meleeDamage = 0;
    player_.update(dt, level_, particles_, audio_, projectiles_, meleeTriggered, meleeHitbox, meleeDamage);

    if (!player_.isAlive()) {
        audio_.stopMusic();
        menuIndex_ = 0;
        screen_ = GameScreen::GameOver;
        return;
    }

    sf::FloatRect pBox = player_.getHitbox();
    sf::Vector2f pCenter = player_.getCenter();

    if (!bossFightStarted_ && pCenter.x >= 113 * Level::kTileSize) {
        bossFightStarted_ = true;
        level_.lockBossGate();
        particles_.emitText({pCenter.x - 40.f, pCenter.y - 36.f}, "BOSS: DREAD KING IGNIS!", sf::Color(255, 95, 75));
        audio_.play("boss_slam", 85.f);
    }

    for (auto& p : level_.getPickups()) {
        if (p.collected) continue;
        sf::FloatRect r(p.pos, {16.f, 16.f});
        if (pBox.findIntersection(r).has_value()) {
            p.collected = true;
            if (p.kind == WorldPickup::Kind::Coin) {
                player_.addGold(10);
                player_.gainExp(8, particles_, audio_);
                particles_.emitText(p.pos, "+10G", sf::Color(255, 220, 75));
            } else if (p.kind == WorldPickup::Kind::HpPotion) {
                player_.addPotion(1);
                particles_.emitText(p.pos, "+1 Potion", sf::Color(255, 110, 130));
            } else {
                player_.restoreMana(25);
                particles_.emitText(p.pos, "+25 MP", sf::Color(90, 185, 255));
            }
            audio_.play("coin", 70.f);
        }
    }

    for (auto& ch : level_.getChests()) {
        if (ch.opened) continue;
        sf::FloatRect r(ch.pos, {16.f, 16.f});
        if (pBox.findIntersection(r).has_value()) {
            ch.opened = true;
            player_.addGold(50);
            player_.addPotion(1);
            player_.gainExp(25, particles_, audio_);
            particles_.emitBurst(ch.pos, sf::Color(255, 220, 80), 16, 95.f, 2.f);
            particles_.emitText({ch.pos.x - 10.f, ch.pos.y - 10.f}, "+50G +POTION!", sf::Color(255, 235, 100));
            audio_.play("levelup", 75.f, 1.2f);
        }
    }

    for (auto& cp : level_.getCheckpoints()) {
        if (cp.activated) continue;
        sf::FloatRect r(cp.pos, {16.f, 16.f});
        if (pBox.findIntersection(r).has_value()) {
            cp.activated = true;
            player_.setSpawn({cp.pos.x, cp.pos.y - 16.f});
            player_.heal(30, particles_);
            particles_.emitText({cp.pos.x - 14.f, cp.pos.y - 12.f}, "CHECKPOINT!", sf::Color(135, 255, 165));
            audio_.play("coin", 75.f, 1.3f);
        }
    }

    bool bossAlive = false;
    for (auto& e : enemies_) {
        if (!e.isAlive()) continue;
        if (e.isBoss() && !bossFightStarted_) {
            bossAlive = true;
            continue;
        }
        e.update(dt, level_, pCenter, projectiles_, particles_, audio_, screenShake_);
        if (e.isBoss() && e.isAlive()) bossAlive = true;

        sf::FloatRect eBox = e.getHitbox();
        if (meleeTriggered && meleeHitbox.findIntersection(eBox).has_value()) {
            float knock = (eBox.position.x > pBox.position.x) ? 1.f : -1.f;
            e.takeDamage(meleeDamage, knock, particles_, audio_);
            screenShake_ = 0.08f;
            if (!e.isAlive()) {
                player_.gainExp(e.getExpReward(), particles_, audio_);
                player_.addGold(e.isBoss() ? 200 : 15);
            }
        }

        if (e.isAlive() && pBox.findIntersection(eBox).has_value()) {
            float knock = (pBox.position.x < eBox.position.x) ? -1.f : 1.f;
            player_.takeDamage(e.getContactDamage(), knock, particles_, audio_);
            screenShake_ = 0.14f;
        }
    }

    for (int i = static_cast<int>(projectiles_.size()) - 1; i >= 0; --i) {
        auto& pr = projectiles_[i];
        pr.pos += pr.vel * dt;
        pr.life -= dt;
        int tx = static_cast<int>(pr.pos.x / Level::kTileSize);
        int ty = static_cast<int>(pr.pos.y / Level::kTileSize);
        bool hitWall = level_.isSolid(tx, ty);
        bool remove = (pr.life <= 0.f || hitWall);

        sf::FloatRect prBox({pr.pos.x - 4.f, pr.pos.y - 4.f}, {8.f, 8.f});
        if (pr.fromPlayer) {
            for (auto& e : enemies_) {
                if (!e.isAlive()) continue;
                if (prBox.findIntersection(e.getHitbox()).has_value()) {
                    float knock = (pr.vel.x >= 0.f) ? 1.f : -1.f;
                    e.takeDamage(pr.damage, knock, particles_, audio_);
                    if (pr.explosive) {
                        screenShake_ = 0.16f;
                        particles_.emitBurst(pr.pos, sf::Color(255, 140, 45), 18, 125.f, 2.5f);
                    }
                    if (!e.isAlive()) {
                        player_.gainExp(e.getExpReward(), particles_, audio_);
                        player_.addGold(e.isBoss() ? 200 : 15);
                    }
                    remove = true;
                    break;
                }
            }
        } else if (prBox.findIntersection(pBox).has_value()) {
            float knock = (pr.vel.x >= 0.f) ? 1.f : -1.f;
            player_.takeDamage(pr.damage, knock, particles_, audio_);
            screenShake_ = 0.12f;
            remove = true;
        }

        if (remove) {
            if (pr.explosive && hitWall) {
                particles_.emitBurst(pr.pos, sf::Color(255, 140, 45), 14, 95.f, 2.f);
            }
            projectiles_.erase(projectiles_.begin() + i);
        }
    }

    if (bossFightStarted_ && !bossAlive) {
        audio_.stopMusic();
        audio_.play("levelup", 90.f);
        menuIndex_ = 0;
        screen_ = GameScreen::Victory;
        return;
    }

    float camX = std::clamp(pCenter.x, kLogicalW * 0.5f, level_.getWidthPx() - kLogicalW * 0.5f);
    float camY = kLogicalH * 0.5f;
    if (screenShake_ > 0.f) {
        camX += std::sin(elapsed_ * 85.f) * 3.5f;
        camY += std::cos(elapsed_ * 75.f) * 2.5f;
    }
    gameView_.setCenter({camX, camY});
}

void Game::renderHUD() {
    window_.setView(uiView_);

    sf::RectangleShape panel({188.f, 44.f});
    panel.setPosition({6.f, 6.f});
    panel.setFillColor(sf::Color(12, 16, 28, 195));
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(sf::Color(90, 110, 145));
    window_.draw(panel);

    auto drawBar = [&](sf::Vector2f pos, sf::Vector2f sz, float pct, sf::Color fillCol) {
        sf::RectangleShape bg(sz);
        bg.setPosition(pos);
        bg.setFillColor(sf::Color(30, 34, 45));
        window_.draw(bg);
        sf::RectangleShape fill({sz.x * std::clamp(pct, 0.f, 1.f), sz.y});
        fill.setPosition(pos);
        fill.setFillColor(fillCol);
        window_.draw(fill);
    };

    float hpPct = static_cast<float>(player_.getHp()) / static_cast<float>(player_.getMaxHp());
    float mpPct = static_cast<float>(player_.getMp()) / static_cast<float>(player_.getMaxMp());
    drawBar({12.f, 12.f}, {108.f, 7.f}, hpPct, sf::Color(225, 55, 70));
    drawBar({12.f, 22.f}, {108.f, 6.f}, mpPct, sf::Color(60, 155, 245));

    if (fontLoaded_) {
        sf::Text stats(font_, "LV." + std::to_string(player_.getLevel()) + "  G:" + std::to_string(player_.getGold()) + "  POT[H]:" + std::to_string(player_.getPotions()), 9);
        stats.setFillColor(sf::Color(235, 240, 250));
        stats.setPosition({12.f, 33.f});
        window_.draw(stats);

        sf::Text hpTxt(font_, std::to_string(player_.getHp()) + "/" + std::to_string(player_.getMaxHp()), 8);
        hpTxt.setFillColor(sf::Color::White);
        hpTxt.setPosition({126.f, 10.f});
        window_.draw(hpTxt);

        sf::Text mpTxt(font_, std::to_string(player_.getMp()) + "/" + std::to_string(player_.getMaxMp()), 8);
        mpTxt.setFillColor(sf::Color(180, 225, 255));
        mpTxt.setPosition({126.f, 20.f});
        window_.draw(mpTxt);
    }

    sf::RectangleShape wPanel({196.f, 26.f});
    wPanel.setPosition({kLogicalW - 202.f, 6.f});
    wPanel.setFillColor(sf::Color(12, 16, 28, 195));
    wPanel.setOutlineThickness(1.f);
    wPanel.setOutlineColor(sf::Color(90, 110, 145));
    window_.draw(wPanel);

    if (fontLoaded_) {
        sf::Text wTxt(font_, "[1/2/3] " + player_.getWeaponName(), 9);
        wTxt.setFillColor(sf::Color(255, 220, 115));
        wTxt.setPosition({kLogicalW - 196.f, 13.f});
        window_.draw(wTxt);
    }

    if (bossFightStarted_) {
        for (const auto& e : enemies_) {
            if (e.isBoss() && e.isAlive()) {
                sf::RectangleShape bBg({260.f, 10.f});
                bBg.setPosition({(kLogicalW - 260.f) * 0.5f, kLogicalH - 22.f});
                bBg.setFillColor(sf::Color(25, 15, 20, 220));
                bBg.setOutlineThickness(1.f);
                bBg.setOutlineColor(sf::Color(220, 165, 65));
                window_.draw(bBg);

                float bp = static_cast<float>(e.getHp()) / static_cast<float>(e.getMaxHp());
                sf::RectangleShape bFill({260.f * bp, 10.f});
                bFill.setPosition(bBg.getPosition());
                bFill.setFillColor(sf::Color(225, 60, 45));
                window_.draw(bFill);

                if (fontLoaded_) {
                    sf::Text bName(font_, "DREAD KING IGNIS", 9);
                    bName.setStyle(sf::Text::Bold);
                    bName.setFillColor(sf::Color(255, 220, 130));
                    bName.setPosition({(kLogicalW - 95.f) * 0.5f, kLogicalH - 35.f});
                    window_.draw(bName);
                }
                break;
            }
        }
    }
}

void Game::renderMenuOverlay(const std::string& title, const std::string& subtitle, const std::vector<std::string>& items) {
    window_.setView(uiView_);

    sf::RectangleShape dim({kLogicalW, kLogicalH});
    dim.setFillColor(sf::Color(10, 12, 22, 195));
    window_.draw(dim);

    if (fontLoaded_) {
        sf::Text t(font_, title, 26);
        t.setStyle(sf::Text::Bold);
        t.setFillColor(sf::Color(255, 220, 110));
        sf::FloatRect tb = t.getLocalBounds();
        t.setPosition({(kLogicalW - tb.size.x) * 0.5f, 54.f});
        window_.draw(t);

        sf::Text sub(font_, subtitle, 11);
        sub.setFillColor(sf::Color(185, 200, 225));
        sf::FloatRect sb = sub.getLocalBounds();
        sub.setPosition({(kLogicalW - sb.size.x) * 0.5f, 94.f});
        window_.draw(sub);
    }

    for (size_t i = 0; i < items.size(); ++i) {
        bool sel = (static_cast<int>(i) == menuIndex_);
        sf::RectangleShape box({260.f, 28.f});
        box.setPosition({(kLogicalW - 260.f) * 0.5f, 138.f + static_cast<float>(i) * 36.f});
        box.setFillColor(sel ? sf::Color(65, 95, 165, 230) : sf::Color(22, 26, 40, 220));
        box.setOutlineThickness(1.5f);
        box.setOutlineColor(sel ? sf::Color(255, 225, 120) : sf::Color(85, 95, 125));
        window_.draw(box);

        if (fontLoaded_) {
            sf::Text txt(font_, items[i], 12);
            txt.setFillColor(sf::Color::White);
            sf::FloatRect ib = txt.getLocalBounds();
            txt.setPosition({box.getPosition().x + (260.f - ib.size.x) * 0.5f, box.getPosition().y + 6.f});
            window_.draw(txt);
        }
    }

    if (fontLoaded_) {
        sf::Text hint(font_, "A/D: Move | Space: Jump | S: Crouch | Shift: Slide | J/Click: Attack | F11: Screen Mode", 9);
        hint.setFillColor(sf::Color(150, 165, 190));
        sf::FloatRect hb = hint.getLocalBounds();
        hint.setPosition({(kLogicalW - hb.size.x) * 0.5f, kLogicalH - 26.f});
        window_.draw(hint);
    }
}

void Game::render() {
    window_.clear(sf::Color(8, 10, 18));

    window_.setView(uiView_);
    float camLeft = gameView_.getCenter().x - kLogicalW * 0.5f;

    sf::Sprite sky(bgSky_);
    window_.draw(sky);

    auto drawParallax = [&](const sf::Texture& tex, float factor) {
        float ox = -std::fmod(camLeft * factor, kLogicalW);
        sf::Sprite s1(tex);
        s1.setPosition({ox, 0.f});
        window_.draw(s1);
        sf::Sprite s2(tex);
        s2.setPosition({ox + kLogicalW, 0.f});
        window_.draw(s2);
    };
    drawParallax(bgMountains_, 0.18f);
    drawParallax(bgTrees_, 0.42f);

    window_.setView(gameView_);
    level_.render(window_, gameView_);
    for (const auto& e : enemies_) {
        e.render(window_, enemiesTex_, bossTex_);
    }
    player_.render(window_);

    for (const auto& pr : projectiles_) {
        sf::CircleShape orb(pr.explosive ? 4.5f : 3.f);
        orb.setOrigin({orb.getRadius(), orb.getRadius()});
        orb.setPosition(pr.pos);
        orb.setFillColor(pr.color);
        window_.draw(orb);
    }
    if (fontLoaded_) {
        particles_.render(window_, font_);
    }

    if (screen_ == GameScreen::Playing) {
        renderHUD();
    } else if (screen_ == GameScreen::Title) {
        renderMenuOverlay("PIXEL KNIGHT: EMBER CROWN",
                          "2D Action Platformer RPG  //  C++17 & SFML 3",
                          {"Start Adventure", "Display: " + getDisplayModeLabel(), "Quit"});
    } else if (screen_ == GameScreen::Paused) {
        renderMenuOverlay("PAUSED",
                          "Press Esc to Resume",
                          {"Resume", "Display: " + getDisplayModeLabel(), "Restart", "Quit"});
    } else if (screen_ == GameScreen::GameOver) {
        renderMenuOverlay("GAME OVER",
                          "You fell in battle at Level " + std::to_string(player_.getLevel()),
                          {"Retry Adventure", "Main Menu"});
    } else if (screen_ == GameScreen::Victory) {
        renderMenuOverlay("VICTORY!",
                          "Dread King Ignis Defeated! Gold: " + std::to_string(player_.getGold()),
                          {"Play Again", "Main Menu"});
    }

    window_.display();
}

void Game::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.05f) dt = 0.05f;
        processEvents();
        update(dt);
        render();
    }
}

} // namespace pk

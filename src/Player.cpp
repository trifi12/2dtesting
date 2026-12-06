#include "Player.h"
#include "AudioManager.h"
#include "Level.h"
#include "Particles.h"

#include <algorithm>
#include <cmath>

namespace pk {

bool Player::loadAssets(const std::string& textureDir) {
    bool ok = sheet_.loadFromFile(textureDir + "/player_sheet.png");
    sheet_.setSmooth(false);
    return ok;
}

void Player::reset(sf::Vector2f spawnPos) {
    spawnPos_ = spawnPos;
    pos_ = spawnPos;
    vel_ = {0.f, 0.f};
    onGround_ = false;
    facingRight_ = true;
    crouching_ = false;
    coyoteTimer_ = 0.f;
    jumpBufferTimer_ = 0.f;
    slideTimer_ = 0.f;
    slideCooldown_ = 0.f;
    attackTimer_ = 0.f;
    attackCooldown_ = 0.f;
    invulnTimer_ = 0.f;

    level_ = 1;
    exp_ = 0;
    expToNext_ = 50;
    maxHp_ = 100;
    hp_ = 100;
    maxMp_ = 50;
    mp_ = 50.f;
    attackPower_ = 16;
    gold_ = 0;
    potions_ = 2;
    weapon_ = WeaponType::CrimsonBlade;
}

sf::FloatRect Player::getHitbox() const {
    if (slideTimer_ > 0.f || crouching_) {
        return sf::FloatRect({pos_.x + 8.f, pos_.y + 18.f}, {16.f, 14.f});
    }
    return sf::FloatRect({pos_.x + 9.f, pos_.y + 6.f}, {14.f, 26.f});
}

sf::Vector2f Player::getCenter() const {
    sf::FloatRect hb = getHitbox();
    return {hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y * 0.5f};
}

std::string Player::getWeaponName() const {
    switch (weapon_) {
        case WeaponType::CrimsonBlade: return "Crimson Blade";
        case WeaponType::ArcaneBow:    return "Arcane Bow (6 MP)";
        case WeaponType::EmberStaff:   return "Ember Staff (18 MP)";
    }
    return "Blade";
}

void Player::switchWeapon(WeaponType w) {
    weapon_ = w;
}

void Player::cycleWeapon() {
    int next = (static_cast<int>(weapon_) + 1) % 3;
    weapon_ = static_cast<WeaponType>(next);
}

void Player::heal(int amount, ParticleSystem& particles) {
    int before = hp_;
    hp_ = std::min(maxHp_, hp_ + amount);
    int gained = hp_ - before;
    if (gained > 0) {
        particles.emitText({pos_.x + 6.f, pos_.y - 4.f}, "+" + std::to_string(gained) + " HP", sf::Color(110, 255, 130));
    }
}

void Player::restoreMana(int amount) {
    mp_ = std::min(static_cast<float>(maxMp_), mp_ + static_cast<float>(amount));
}

void Player::usePotion(ParticleSystem& particles, AudioManager& audio) {
    if (potions_ <= 0 || hp_ >= maxHp_) return;
    --potions_;
    heal(45, particles);
    audio.play("coin", 75.f, 0.85f);
}

void Player::takeDamage(int amount, float knockDir, ParticleSystem& particles, AudioManager& audio) {
    if (invulnTimer_ > 0.f || hp_ <= 0) return;
    hp_ = std::max(0, hp_ - amount);
    invulnTimer_ = 0.85f;
    vel_.x = knockDir * 140.f;
    vel_.y = -150.f;
    particles.emitBurst(getCenter(), sf::Color(245, 70, 80), 14, 110.f, 2.f);
    particles.emitText({pos_.x + 6.f, pos_.y - 6.f}, "-" + std::to_string(amount), sf::Color(255, 85, 95));
    audio.play("hit", 85.f);
}

void Player::gainExp(int amount, ParticleSystem& particles, AudioManager& audio) {
    exp_ += amount;
    while (exp_ >= expToNext_) {
        exp_ -= expToNext_;
        ++level_;
        expToNext_ = static_cast<int>(expToNext_ * 1.45f);
        maxHp_ += 20;
        hp_ = maxHp_;
        maxMp_ += 10;
        mp_ = static_cast<float>(maxMp_);
        attackPower_ += 5;
        particles.emitBurst(getCenter(), sf::Color(255, 225, 80), 26, 150.f, 2.5f);
        particles.emitText({pos_.x, pos_.y - 12.f}, "LEVEL UP! LV." + std::to_string(level_), sf::Color(255, 235, 95));
        audio.play("levelup", 85.f);
    }
}

void Player::update(float dt,
                    const Level& level,
                    ParticleSystem& particles,
                    AudioManager& audio,
                    std::vector<Projectile>& projectiles,
                    bool& meleeSwingTriggered,
                    sf::FloatRect& meleeHitbox,
                    int& meleeDamage) {
    meleeSwingTriggered = false;
    animTimer_ += dt;
    mp_ = std::min(static_cast<float>(maxMp_), mp_ + 3.2f * dt);

    if (invulnTimer_ > 0.f) invulnTimer_ = std::max(0.f, invulnTimer_ - dt);
    if (slideCooldown_ > 0.f) slideCooldown_ = std::max(0.f, slideCooldown_ - dt);
    if (attackTimer_ > 0.f) attackTimer_ = std::max(0.f, attackTimer_ - dt);
    if (attackCooldown_ > 0.f) attackCooldown_ = std::max(0.f, attackCooldown_ - dt);

    bool leftHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left);
    bool rightHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right);
    bool downHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down);
    bool jumpHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
    bool slideHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift);
    bool attackHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::J) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::F) || sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);

    bool jumpJustPressed = jumpHeld && !prevJumpHeld_;
    bool slideJustPressed = slideHeld && !prevSlideHeld_;
    bool attackJustPressed = attackHeld && !prevAttackHeld_;
    prevJumpHeld_ = jumpHeld;
    prevSlideHeld_ = slideHeld;
    prevAttackHeld_ = attackHeld;

    // Coyote & Jump Buffer
    if (onGround_) coyoteTimer_ = 0.11f;
    else coyoteTimer_ = std::max(0.f, coyoteTimer_ - dt);

    if (jumpJustPressed) jumpBufferTimer_ = 0.12f;
    else jumpBufferTimer_ = std::max(0.f, jumpBufferTimer_ - dt);

    // Slide initiation
    if (slideJustPressed && onGround_ && slideCooldown_ <= 0.f && slideTimer_ <= 0.f) {
        slideTimer_ = 0.34f;
        slideCooldown_ = 0.45f;
        vel_.x = (facingRight_ ? 1.f : -1.f) * 265.f;
        particles.emitBurst({pos_.x + 16.f, pos_.y + 30.f}, sf::Color(200, 190, 170), 8, 55.f, 2.f);
        audio.play("slide", 70.f);
    }

    // Crouch check (also stays crouched if overhead block prevents standing)
    bool wantsCrouch = downHeld && onGround_ && slideTimer_ <= 0.f;
    if (crouching_ && !wantsCrouch && slideTimer_ <= 0.f) {
        // Check ceiling clearance before standing up
        int tx1 = static_cast<int>(std::floor((pos_.x + 10.f) / Level::kTileSize));
        int tx2 = static_cast<int>(std::floor((pos_.x + 22.f) / Level::kTileSize));
        int tyHead = static_cast<int>(std::floor((pos_.y + 6.f) / Level::kTileSize));
        if (level.isSolid(tx1, tyHead) || level.isSolid(tx2, tyHead)) {
            wantsCrouch = true;
        }
    }
    crouching_ = wantsCrouch;

    if (slideTimer_ > 0.f) {
        slideTimer_ = std::max(0.f, slideTimer_ - dt);
        vel_.x *= (1.0f - 1.5f * dt);
    } else {
        float dir = 0.f;
        if (leftHeld) dir -= 1.f;
        if (rightHeld) dir += 1.f;
        if (dir != 0.f) facingRight_ = (dir > 0.f);

        float maxSpd = crouching_ ? 65.f : 145.f;
        float targetVx = dir * maxSpd;
        float accel = onGround_ ? 1400.f : 900.f;
        if (vel_.x < targetVx) vel_.x = std::min(targetVx, vel_.x + accel * dt);
        else if (vel_.x > targetVx) vel_.x = std::max(targetVx, vel_.x - accel * dt);
    }

    // Jump execution
    if (jumpBufferTimer_ > 0.f && coyoteTimer_ > 0.f) {
        vel_.y = -275.f;
        onGround_ = false;
        coyoteTimer_ = 0.f;
        jumpBufferTimer_ = 0.f;
        slideTimer_ = 0.f;
        crouching_ = false;
        particles.emitBurst({pos_.x + 16.f, pos_.y + 31.f}, sf::Color(220, 220, 230), 6, 45.f, 2.f);
        audio.play("jump", 65.f);
    }

    // Variable jump cut
    if (!jumpHeld && vel_.y < -95.f) {
        vel_.y *= 0.65f;
    }

    // Gravity
    vel_.y = std::min(420.f, vel_.y + 720.f * dt);

    // Attack execution
    if (attackJustPressed && attackCooldown_ <= 0.f) {
        float dir = facingRight_ ? 1.f : -1.f;
        if (weapon_ == WeaponType::CrimsonBlade) {
            attackTimer_ = 0.2f;
            attackCooldown_ = 0.28f;
            meleeSwingTriggered = true;
            meleeDamage = attackPower_;
            sf::Vector2f c = getCenter();
            meleeHitbox = sf::FloatRect({facingRight_ ? c.x + 2.f : c.x - 34.f, c.y - 14.f}, {32.f, 26.f});
            particles.emitBurst({c.x + dir * 18.f, c.y}, sf::Color(255, 220, 140), 7, 70.f, 2.f, false);
            audio.play("slash", 75.f);
        } else if (weapon_ == WeaponType::ArcaneBow && mp_ >= 6.f) {
            mp_ -= 6.f;
            attackTimer_ = 0.18f;
            attackCooldown_ = 0.28f;
            sf::Vector2f c = getCenter();
            projectiles.push_back({{c.x + dir * 10.f, c.y - 2.f}, {dir * 320.f, 0.f}, true, false, static_cast<int>(attackPower_ * 0.85f), 1.4f, sf::Color(90, 230, 255)});
            audio.play("cast", 70.f, 1.25f);
        } else if (weapon_ == WeaponType::EmberStaff && mp_ >= 18.f) {
            mp_ -= 18.f;
            attackTimer_ = 0.25f;
            attackCooldown_ = 0.45f;
            sf::Vector2f c = getCenter();
            projectiles.push_back({{c.x + dir * 12.f, c.y - 2.f}, {dir * 235.f, 0.f}, true, true, static_cast<int>(attackPower_ * 1.75f), 1.8f, sf::Color(255, 130, 45)});
            audio.play("cast", 80.f, 0.8f);
        }
    }

    // Collision resolution
    sf::FloatRect hb = getHitbox();
    sf::Vector2f stepVel = vel_ * dt;
    bool wasOnGround = onGround_;
    level.resolveRectCollisions(hb, stepVel, onGround_, downHeld && jumpJustPressed);

    // Sync pos_ from resolved hitbox
    if (slideTimer_ > 0.f || crouching_) {
        pos_.x = hb.position.x - 8.f;
        pos_.y = hb.position.y - 18.f;
    } else {
        pos_.x = hb.position.x - 9.f;
        pos_.y = hb.position.y - 6.f;
    }

    if (stepVel.x == 0.f && std::abs(vel_.x) > 1.f) vel_.x = 0.f;
    if (stepVel.y == 0.f && std::abs(vel_.y) > 1.f) vel_.y = 0.f;

    if (!wasOnGround && onGround_) {
        particles.emitBurst({pos_.x + 16.f, pos_.y + 31.f}, sf::Color(180, 170, 150), 5, 35.f, 2.f);
    }

    // Hazard check
    if (level.touchesHazard(hb)) {
        takeDamage(18, facingRight_ ? -1.f : 1.f, particles, audio);
    }
    // Fall out of world
    if (pos_.y > level.getHeightPx() + 40.f) {
        takeDamage(25, 0.f, particles, audio);
        if (isAlive()) {
            pos_ = spawnPos_;
            vel_ = {0.f, 0.f};
        }
    }
}

void Player::render(sf::RenderTarget& target) const {
    if (invulnTimer_ > 0.f && static_cast<int>(invulnTimer_ * 18.f) % 2 == 0) {
        return;
    }

    int col = 0;
    int row = 0;
    if (attackTimer_ > 0.f) {
        row = 2;
        col = (weapon_ == WeaponType::CrimsonBlade) ? (attackTimer_ > 0.1f ? 0 : 1) : 2;
    } else if (slideTimer_ > 0.f) {
        row = 1;
        col = 3;
    } else if (crouching_) {
        row = 1;
        col = 2;
    } else if (!onGround_) {
        row = 1;
        col = (vel_.y < 0.f) ? 0 : 1;
    } else if (std::abs(vel_.x) > 15.f) {
        row = 0;
        col = 2 + (static_cast<int>(animTimer_ * 10.f) % 2);
    } else {
        row = 0;
        col = static_cast<int>(animTimer_ * 2.5f) % 2;
    }

    sf::Sprite spr(sheet_, sf::IntRect({col * 32, row * 32}, {32, 32}));
    if (facingRight_) {
        spr.setPosition(pos_);
    } else {
        spr.setScale({-1.f, 1.f});
        spr.setPosition({pos_.x + 32.f, pos_.y});
    }
    target.draw(spr);
}

} // namespace pk

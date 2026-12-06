#include "Enemy.h"
#include "AudioManager.h"
#include "Level.h"
#include "Particles.h"

#include <algorithm>
#include <cmath>

namespace pk {

Enemy::Enemy(EnemyKind kind, sf::Vector2f pos)
    : kind_(kind), pos_(pos), homePos_(pos) {
    switch (kind_) {
        case EnemyKind::Slime:
            maxHp_ = hp_ = 32;
            contactDamage_ = 12;
            expReward_ = 20;
            aiTimer_ = 1.2f;
            break;
        case EnemyKind::Skeleton:
            maxHp_ = hp_ = 52;
            contactDamage_ = 16;
            expReward_ = 35;
            aiTimer_ = 1.6f;
            vel_.x = -45.f;
            break;
        case EnemyKind::Bat:
            maxHp_ = hp_ = 28;
            contactDamage_ = 14;
            expReward_ = 28;
            aiTimer_ = 0.f;
            break;
        case EnemyKind::BossIgnis:
            maxHp_ = hp_ = 360;
            contactDamage_ = 22;
            expReward_ = 250;
            aiTimer_ = 1.8f;
            break;
    }
}

std::string Enemy::getName() const {
    switch (kind_) {
        case EnemyKind::Slime:     return "Emerald Slime";
        case EnemyKind::Skeleton:  return "Crypt Archer";
        case EnemyKind::Bat:       return "Shadow Bat";
        case EnemyKind::BossIgnis: return "Dread King Ignis";
    }
    return "Enemy";
}

sf::FloatRect Enemy::getHitbox() const {
    if (kind_ == EnemyKind::BossIgnis) {
        return sf::FloatRect({pos_.x + 14.f, pos_.y + 10.f}, {36.f, 52.f});
    }
    if (kind_ == EnemyKind::Slime) {
        return sf::FloatRect({pos_.x + 5.f, pos_.y + 14.f}, {22.f, 18.f});
    }
    if (kind_ == EnemyKind::Bat) {
        return sf::FloatRect({pos_.x + 6.f, pos_.y + 8.f}, {20.f, 16.f});
    }
    return sf::FloatRect({pos_.x + 8.f, pos_.y + 6.f}, {16.f, 26.f});
}

void Enemy::takeDamage(int dmg, float knockDir, ParticleSystem& particles, AudioManager& audio) {
    if (hp_ <= 0) return;
    hp_ = std::max(0, hp_ - dmg);
    flashTimer_ = 0.14f;
    if (kind_ != EnemyKind::BossIgnis) {
        vel_.x = knockDir * 95.f;
        if (onGround_) vel_.y = -85.f;
    }
    sf::FloatRect hb = getHitbox();
    sf::Vector2f center(hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y * 0.5f);
    particles.emitBurst(center, sf::Color(255, 190, 90), 10, 95.f, 2.f);
    particles.emitText({center.x - 6.f, hb.position.y - 8.f}, "-" + std::to_string(dmg), sf::Color(255, 230, 120));
    audio.play("hit", 75.f, 1.15f);
}

void Enemy::update(float dt,
                   const Level& level,
                   sf::Vector2f playerCenter,
                   std::vector<Projectile>& projectiles,
                   ParticleSystem& particles,
                   AudioManager& audio,
                   float& screenShake) {
    if (hp_ <= 0) return;
    animTimer_ += dt;
    if (flashTimer_ > 0.f) flashTimer_ = std::max(0.f, flashTimer_ - dt);

    sf::FloatRect hb = getHitbox();
    sf::Vector2f myCenter(hb.position.x + hb.size.x * 0.5f, hb.position.y + hb.size.y * 0.5f);
    float dx = playerCenter.x - myCenter.x;
    float dist = std::abs(dx);
    facingRight_ = (dx > 0.f);

    if (kind_ == EnemyKind::Slime) {
        vel_.y = std::min(380.f, vel_.y + 680.f * dt);
        aiTimer_ -= dt;
        if (onGround_ && aiTimer_ <= 0.f && dist < 240.f) {
            vel_.y = -205.f;
            vel_.x = (dx >= 0.f ? 1.f : -1.f) * 75.f;
            aiTimer_ = 1.25f;
        } else if (onGround_) {
            vel_.x *= (1.f - 8.f * dt);
        }
    } else if (kind_ == EnemyKind::Skeleton) {
        vel_.y = std::min(380.f, vel_.y + 680.f * dt);
        if (dist > 145.f && dist < 280.f) {
            vel_.x = (dx >= 0.f ? 1.f : -1.f) * 48.f;
        } else if (dist <= 145.f) {
            vel_.x = 0.f;
        } else {
            if (std::abs(pos_.x - homePos_.x) > 48.f) {
                vel_.x = (pos_.x < homePos_.x) ? 40.f : -40.f;
            } else if (std::abs(vel_.x) < 5.f) {
                vel_.x = 40.f;
            }
        }
        aiTimer_ -= dt;
        if (aiTimer_ <= 0.f && dist < 240.f) {
            aiTimer_ = 2.0f;
            float dir = (dx >= 0.f) ? 1.f : -1.f;
            projectiles.push_back({{myCenter.x + dir * 10.f, myCenter.y - 4.f}, {dir * 165.f, 0.f}, false, false, 12, 2.0f, sf::Color(255, 95, 95)});
        }
    } else if (kind_ == EnemyKind::Bat) {
        if (dist < 260.f) {
            vel_.x = (dx >= 0.f ? 1.f : -1.f) * 62.f;
            float targetY = playerCenter.y - 26.f + std::sin(animTimer_ * 4.5f) * 22.f;
            vel_.y = (targetY - myCenter.y) * 2.5f;
        } else {
            vel_.x = 0.f;
            vel_.y = std::sin(animTimer_ * 3.f) * 18.f;
        }
        pos_ += vel_ * dt;
        return;
    } else if (kind_ == EnemyKind::BossIgnis) {
        vel_.y = std::min(420.f, vel_.y + 680.f * dt);
        aiTimer_ -= dt;
        if (aiTimer_ <= 0.f) {
            bossPhase_ = (bossPhase_ + 1) % 3;
            if (bossPhase_ == 0) {
                // Fireball barrage (high & low so player must jump or crouch/slide!)
                aiTimer_ = 1.9f;
                float dir = (dx >= 0.f) ? 1.f : -1.f;
                projectiles.push_back({{myCenter.x + dir * 16.f, myCenter.y - 10.f}, {dir * 185.f, 0.f}, false, false, 16, 2.5f, sf::Color(255, 145, 45)});
                projectiles.push_back({{myCenter.x + dir * 16.f, myCenter.y + 8.f}, {dir * 160.f, -25.f}, false, false, 16, 2.5f, sf::Color(255, 85, 45)});
                audio.play("cast", 80.f, 0.7f);
            } else if (bossPhase_ == 1) {
                // Blazing dash charge
                aiTimer_ = 1.6f;
                vel_.x = (dx >= 0.f ? 1.f : -1.f) * 195.f;
                particles.emitBurst(myCenter, sf::Color(255, 110, 35), 14, 90.f, 2.5f);
            } else {
                // Meteor jump slam
                aiTimer_ = 2.0f;
                if (onGround_) {
                    vel_.y = -280.f;
                    vel_.x = (dx >= 0.f ? 1.f : -1.f) * 115.f;
                }
            }
        }
        if (onGround_ && bossPhase_ != 1) {
            vel_.x *= (1.f - 5.f * dt);
        }
    }

    bool wasGround = onGround_;
    sf::Vector2f step = vel_ * dt;
    level.resolveRectCollisions(hb, step, onGround_, false);

    if (kind_ == EnemyKind::BossIgnis) {
        pos_.x = hb.position.x - 14.f;
        pos_.y = hb.position.y - 10.f;
        if (!wasGround && onGround_ && bossPhase_ == 2) {
            screenShake = 0.25f;
            audio.play("boss_slam", 85.f);
            particles.emitBurst({myCenter.x, hb.position.y + hb.size.y}, sf::Color(255, 130, 50), 20, 120.f, 2.5f);
            projectiles.push_back({{myCenter.x - 14.f, hb.position.y + hb.size.y - 10.f}, {-150.f, 0.f}, false, false, 15, 2.0f, sf::Color(255, 180, 60)});
            projectiles.push_back({{myCenter.x + 14.f, hb.position.y + hb.size.y - 10.f}, {150.f, 0.f}, false, false, 15, 2.0f, sf::Color(255, 180, 60)});
        }
    } else if (kind_ == EnemyKind::Slime) {
        pos_.x = hb.position.x - 5.f;
        pos_.y = hb.position.y - 14.f;
    } else {
        pos_.x = hb.position.x - 8.f;
        pos_.y = hb.position.y - 6.f;
    }

    if (step.x == 0.f && kind_ == EnemyKind::Skeleton) vel_.x = -vel_.x;
}

void Enemy::render(sf::RenderTarget& target, const sf::Texture& enemiesTex, const sf::Texture& bossTex) const {
    if (hp_ <= 0) return;

    if (kind_ == EnemyKind::BossIgnis) {
        int frame = static_cast<int>(animTimer_ * 4.f) % 3;
        sf::Sprite spr(bossTex, sf::IntRect({frame * 64, 0}, {64, 64}));
        if (flashTimer_ > 0.f) spr.setColor(sf::Color(255, 150, 150));
        if (facingRight_) {
            spr.setPosition(pos_);
        } else {
            spr.setScale({-1.f, 1.f});
            spr.setPosition({pos_.x + 64.f, pos_.y});
        }
        target.draw(spr);
        return;
    }

    int row = (kind_ == EnemyKind::Slime) ? 0 : (kind_ == EnemyKind::Skeleton ? 1 : 2);
    int col = static_cast<int>(animTimer_ * 5.f) % 2;
    sf::Sprite spr(enemiesTex, sf::IntRect({col * 32, row * 32}, {32, 32}));
    if (flashTimer_ > 0.f) spr.setColor(sf::Color(255, 140, 140));
    if (facingRight_) {
        spr.setPosition(pos_);
    } else {
        spr.setScale({-1.f, 1.f});
        spr.setPosition({pos_.x + 32.f, pos_.y});
    }
    target.draw(spr);

    // Small overhead HP bar for damaged normal enemies
    if (hp_ < maxHp_) {
        sf::FloatRect hb = getHitbox();
        float pct = static_cast<float>(hp_) / static_cast<float>(maxHp_);
        sf::RectangleShape bg({20.f, 3.f});
        bg.setPosition({hb.position.x + hb.size.x * 0.5f - 10.f, hb.position.y - 6.f});
        bg.setFillColor(sf::Color(20, 20, 25));
        target.draw(bg);

        sf::RectangleShape fill({20.f * pct, 3.f});
        fill.setPosition(bg.getPosition());
        fill.setFillColor(sf::Color(235, 65, 75));
        target.draw(fill);
    }
}

} // namespace pk

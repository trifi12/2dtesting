#pragma once

#include "Player.h"
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

namespace pk {

enum class EnemyKind {
    Slime,
    Skeleton,
    Bat,
    BossIgnis
};

class Enemy {
public:
    Enemy(EnemyKind kind, sf::Vector2f pos);

    void update(float dt,
                const Level& level,
                sf::Vector2f playerCenter,
                std::vector<Projectile>& projectiles,
                ParticleSystem& particles,
                AudioManager& audio,
                float& screenShake);

    void takeDamage(int dmg, float knockDir, ParticleSystem& particles, AudioManager& audio);
    void render(sf::RenderTarget& target, const sf::Texture& enemiesTex, const sf::Texture& bossTex) const;

    sf::FloatRect getHitbox() const;
    EnemyKind getKind() const { return kind_; }
    bool isAlive() const { return hp_ > 0; }
    bool isBoss() const { return kind_ == EnemyKind::BossIgnis; }
    int getHp() const { return hp_; }
    int getMaxHp() const { return maxHp_; }
    int getExpReward() const { return expReward_; }
    int getContactDamage() const { return contactDamage_; }
    std::string getName() const;

private:
    EnemyKind kind_;
    sf::Vector2f pos_;
    sf::Vector2f vel_{0.f, 0.f};
    sf::Vector2f homePos_;
    bool onGround_ = false;
    bool facingRight_ = false;

    int hp_ = 30;
    int maxHp_ = 30;
    int contactDamage_ = 12;
    int expReward_ = 20;

    float aiTimer_ = 0.f;
    float animTimer_ = 0.f;
    float flashTimer_ = 0.f;
    int bossPhase_ = 0;
};

} // namespace pk

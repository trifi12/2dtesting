#pragma once

#include <SFML/Graphics.hpp>
#include <string>

namespace pk {

class Level;
class ParticleSystem;
class AudioManager;

enum class WeaponType {
    CrimsonBlade = 0,
    ArcaneBow,
    EmberStaff
};

struct Projectile {
    sf::Vector2f pos;
    sf::Vector2f vel;
    bool fromPlayer = true;
    bool explosive = false;
    int damage = 12;
    float life = 2.0f;
    sf::Color color = sf::Color::Cyan;
};

class Player {
public:
    bool loadAssets(const std::string& textureDir);
    void reset(sf::Vector2f spawnPos);

    void update(float dt,
                const Level& level,
                ParticleSystem& particles,
                AudioManager& audio,
                std::vector<Projectile>& projectiles,
                bool& meleeSwingTriggered,
                sf::FloatRect& meleeHitbox,
                int& meleeDamage);

    void render(sf::RenderTarget& target) const;

    void takeDamage(int amount, float knockDir, ParticleSystem& particles, AudioManager& audio);
    void gainExp(int amount, ParticleSystem& particles, AudioManager& audio);
    void addGold(int amount) { gold_ += amount; }
    void addPotion(int count = 1) { potions_ += count; }
    void heal(int amount, ParticleSystem& particles);
    void restoreMana(int amount);
    void usePotion(ParticleSystem& particles, AudioManager& audio);
    void switchWeapon(WeaponType w);
    void cycleWeapon();
    void setSpawn(sf::Vector2f pos) { spawnPos_ = pos; }
    sf::Vector2f getSpawn() const { return spawnPos_; }

    sf::FloatRect getHitbox() const;
    sf::Vector2f getCenter() const;
    bool isAlive() const { return hp_ > 0; }
    bool isSliding() const { return slideTimer_ > 0.f; }
    bool isCrouching() const { return crouching_; }

    int getHp() const { return hp_; }
    int getMaxHp() const { return maxHp_; }
    int getMp() const { return static_cast<int>(mp_); }
    int getMaxMp() const { return maxMp_; }
    int getLevel() const { return level_; }
    int getExp() const { return exp_; }
    int getExpToNext() const { return expToNext_; }
    int getGold() const { return gold_; }
    int getPotions() const { return potions_; }
    int getAttackPower() const { return attackPower_; }
    WeaponType getWeapon() const { return weapon_; }
    std::string getWeaponName() const;

private:
    sf::Texture sheet_;
    sf::Vector2f pos_{48.f, 240.f};
    sf::Vector2f vel_{0.f, 0.f};
    sf::Vector2f spawnPos_{48.f, 240.f};

    bool onGround_ = false;
    bool facingRight_ = true;
    bool crouching_ = false;

    float coyoteTimer_ = 0.f;
    float jumpBufferTimer_ = 0.f;
    float slideTimer_ = 0.f;
    float slideCooldown_ = 0.f;
    float attackTimer_ = 0.f;
    float attackCooldown_ = 0.f;
    float invulnTimer_ = 0.f;
    float animTimer_ = 0.f;
    bool prevJumpHeld_ = false;
    bool prevSlideHeld_ = false;
    bool prevAttackHeld_ = false;

    // RPG Stats
    int level_ = 1;
    int exp_ = 0;
    int expToNext_ = 50;
    int hp_ = 100;
    int maxHp_ = 100;
    float mp_ = 50.f;
    int maxMp_ = 50;
    int attackPower_ = 16;
    int gold_ = 0;
    int potions_ = 2;
    WeaponType weapon_ = WeaponType::CrimsonBlade;
};

} // namespace pk

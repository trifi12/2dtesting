#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

namespace pk {

struct WorldPickup {
    enum class Kind { Coin, HpPotion, MpPotion };
    Kind kind = Kind::Coin;
    sf::Vector2f pos;
    bool collected = false;
    float bobPhase = 0.f;
};

struct Chest {
    sf::Vector2f pos;
    bool opened = false;
};

struct Checkpoint {
    sf::Vector2f pos;
    bool activated = false;
};

class Level {
public:
    static constexpr int kTileSize = 16;

    bool loadAssets(const std::string& textureDir);
    void buildWorld();

    int getWidthTiles() const { return width_; }
    int getHeightTiles() const { return height_; }
    float getWidthPx() const { return static_cast<float>(width_ * kTileSize); }
    float getHeightPx() const { return static_cast<float>(height_ * kTileSize); }

    int getTile(int tx, int ty) const;
    bool isSolid(int tx, int ty) const;
    bool isOneWayPlatform(int tx, int ty) const;
    bool isHazard(int tx, int ty) const;

    void resolveRectCollisions(sf::FloatRect& bounds, sf::Vector2f& vel, bool& onGround, bool dropThrough = false) const;
    bool touchesHazard(const sf::FloatRect& bounds) const;

    std::vector<WorldPickup>& getPickups() { return pickups_; }
    std::vector<Chest>& getChests() { return chests_; }
    std::vector<Checkpoint>& getCheckpoints() { return checkpoints_; }
    const sf::Texture& getItemsTexture() const { return itemsTexture_; }

    void lockBossGate();
    void update(float dt);
    void render(sf::RenderTarget& target, const sf::View& camView) const;

private:
    int width_ = 160;
    int height_ = 23;
    std::vector<int> tiles_;
    std::vector<WorldPickup> pickups_;
    std::vector<Chest> chests_;
    std::vector<Checkpoint> checkpoints_;

    sf::Texture tileset_;
    sf::Texture itemsTexture_;
    bool bossGateLocked_ = false;
};

} // namespace pk

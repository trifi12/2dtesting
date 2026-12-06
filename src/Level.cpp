#include "Level.h"

#include <algorithm>
#include <cmath>

namespace pk {

bool Level::loadAssets(const std::string& textureDir) {
    bool ok1 = tileset_.loadFromFile(textureDir + "/tileset.png");
    bool ok2 = itemsTexture_.loadFromFile(textureDir + "/items_sheet.png");
    tileset_.setSmooth(false);
    itemsTexture_.setSmooth(false);
    return ok1 && ok2;
}

void Level::buildWorld() {
    width_ = 160;
    height_ = 23;
    tiles_.assign(static_cast<size_t>(width_ * height_), 0);
    pickups_.clear();
    chests_.clear();
    checkpoints_.clear();
    bossGateLocked_ = false;

    auto setTile = [&](int x, int y, int t) {
        if (x >= 0 && x < width_ && y >= 0 && y < height_) {
            tiles_[static_cast<size_t>(y * width_ + x)] = t;
        }
    };

    auto fillRect = [&](int x1, int y1, int x2, int y2, int t) {
        for (int y = y1; y <= y2; ++y) {
            for (int x = x1; x <= x2; ++x) {
                setTile(x, y, t);
            }
        }
    };

    // Base ground (Zones 1 & 2 grass/dirt, Zone 3 castle stone)
    fillRect(0, 19, 109, 19, 1);
    fillRect(0, 20, 109, 22, 2);
    fillRect(110, 19, 159, 22, 3);

    // Left boundary wall
    fillRect(0, 0, 0, 22, 3);
    // Right boundary wall (Boss Arena)
    fillRect(159, 0, 159, 22, 3);

    // Zone 1: Mario-style platforms & low crouch/slide tunnel
    fillRect(10, 15, 16, 15, 4);
    fillRect(20, 12, 25, 12, 4);

    // Low crouch/slide tunnel (1 tile gap between y=18 and y=17 ceiling!)
    fillRect(30, 14, 38, 17, 3);
    // Optional upper route over tunnel
    fillRect(28, 10, 34, 10, 4);

    // Spike pit 1
    fillRect(44, 19, 47, 22, 0);
    fillRect(44, 21, 47, 22, 2);
    fillRect(44, 20, 47, 20, 5);
    fillRect(44, 16, 47, 16, 4);

    // Zone 2: Twilight Ruins multi-tier stone & bridges
    fillRect(54, 16, 62, 16, 4);
    fillRect(65, 13, 73, 13, 4);
    fillRect(76, 16, 84, 16, 3);
    fillRect(80, 11, 86, 11, 4);

    // Spike pit 2
    fillRect(90, 19, 93, 22, 0);
    fillRect(90, 21, 93, 22, 2);
    fillRect(90, 20, 93, 20, 5);
    fillRect(89, 15, 94, 15, 4);

    // Castle entrance pillars & Boss Arena platforms
    fillRect(108, 0, 110, 13, 3);
    fillRect(122, 15, 127, 15, 4);
    fillRect(142, 15, 147, 15, 4);
    fillRect(131, 12, 138, 12, 4);

    // Coins (Mario-style arcs)
    for (int x = 11; x <= 15; ++x) {
        pickups_.push_back({WorldPickup::Kind::Coin, {x * 16.f, 13 * 16.f}, false, x * 0.4f});
    }
    for (int x = 21; x <= 24; ++x) {
        pickups_.push_back({WorldPickup::Kind::Coin, {x * 16.f, 10 * 16.f}, false, x * 0.4f});
    }
    for (int x = 31; x <= 37; ++x) {
        pickups_.push_back({WorldPickup::Kind::Coin, {x * 16.f, 18 * 16.f}, false, x * 0.5f});
    }
    for (int x = 56; x <= 60; ++x) {
        pickups_.push_back({WorldPickup::Kind::Coin, {x * 16.f, 14 * 16.f}, false, x * 0.4f});
    }
    for (int x = 67; x <= 71; ++x) {
        pickups_.push_back({WorldPickup::Kind::Coin, {x * 16.f, 11 * 16.f}, false, x * 0.4f});
    }
    for (int x = 132; x <= 137; ++x) {
        pickups_.push_back({WorldPickup::Kind::Coin, {x * 16.f, 10 * 16.f}, false, x * 0.4f});
    }

    // Potions & Chests
    pickups_.push_back({WorldPickup::Kind::MpPotion, {29 * 16.f, 9 * 16.f}, false, 0.f});
    pickups_.push_back({WorldPickup::Kind::HpPotion, {83 * 16.f, 10 * 16.f}, false, 1.f});
    pickups_.push_back({WorldPickup::Kind::MpPotion, {104 * 16.f, 18 * 16.f}, false, 2.f});

    chests_.push_back({{32 * 16.f, 9 * 16.f}, false});
    chests_.push_back({{70 * 16.f, 12 * 16.f}, false});
    chests_.push_back({{102 * 16.f, 18 * 16.f}, false});

    // Checkpoints
    checkpoints_.push_back({{52 * 16.f, 18 * 16.f}, false});
    checkpoints_.push_back({{106 * 16.f, 18 * 16.f}, false});
}

void Level::lockBossGate() {
    if (bossGateLocked_) return;
    bossGateLocked_ = true;
    for (int y = 14; y <= 18; ++y) {
        tiles_[static_cast<size_t>(y * width_ + 110)] = 3;
    }
}

int Level::getTile(int tx, int ty) const {
    if (tx < 0 || tx >= width_ || ty < 0 || ty >= height_) return 0;
    return tiles_[static_cast<size_t>(ty * width_ + tx)];
}

bool Level::isSolid(int tx, int ty) const {
    int t = getTile(tx, ty);
    return t == 1 || t == 2 || t == 3;
}

bool Level::isOneWayPlatform(int tx, int ty) const {
    return getTile(tx, ty) == 4;
}

bool Level::isHazard(int tx, int ty) const {
    return getTile(tx, ty) == 5;
}

bool Level::touchesHazard(const sf::FloatRect& bounds) const {
    int left = static_cast<int>(std::floor(bounds.position.x / kTileSize));
    int right = static_cast<int>(std::floor((bounds.position.x + bounds.size.x - 0.1f) / kTileSize));
    int top = static_cast<int>(std::floor(bounds.position.y / kTileSize));
    int bottom = static_cast<int>(std::floor((bounds.position.y + bounds.size.y - 0.1f) / kTileSize));

    for (int y = top; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
            if (isHazard(x, y)) return true;
        }
    }
    return false;
}

void Level::resolveRectCollisions(sf::FloatRect& bounds, sf::Vector2f& vel, bool& onGround, bool dropThrough) const {
    onGround = false;

    // Horizontal pass
    bounds.position.x += vel.x;
    {
        int left = static_cast<int>(std::floor(bounds.position.x / kTileSize));
        int right = static_cast<int>(std::floor((bounds.position.x + bounds.size.x - 0.01f) / kTileSize));
        int top = static_cast<int>(std::floor((bounds.position.y + 1.f) / kTileSize));
        int bottom = static_cast<int>(std::floor((bounds.position.y + bounds.size.y - 1.f) / kTileSize));

        for (int y = top; y <= bottom; ++y) {
            for (int x = left; x <= right; ++x) {
                if (!isSolid(x, y)) continue;
                if (vel.x > 0.f) {
                    bounds.position.x = static_cast<float>(x * kTileSize) - bounds.size.x;
                    vel.x = 0.f;
                } else if (vel.x < 0.f) {
                    bounds.position.x = static_cast<float>((x + 1) * kTileSize);
                    vel.x = 0.f;
                }
            }
        }
    }

    // Vertical pass
    float prevBottom = bounds.position.y + bounds.size.y;
    bounds.position.y += vel.y;
    {
        int left = static_cast<int>(std::floor((bounds.position.x + 1.f) / kTileSize));
        int right = static_cast<int>(std::floor((bounds.position.x + bounds.size.x - 1.f) / kTileSize));
        int top = static_cast<int>(std::floor(bounds.position.y / kTileSize));
        int bottom = static_cast<int>(std::floor((bounds.position.y + bounds.size.y - 0.01f) / kTileSize));

        for (int y = top; y <= bottom; ++y) {
            for (int x = left; x <= right; ++x) {
                bool solid = isSolid(x, y);
                bool oneWay = !dropThrough && isOneWayPlatform(x, y) && vel.y >= 0.f && prevBottom <= static_cast<float>(y * kTileSize) + 3.f;
                if (!solid && !oneWay) continue;

                if (vel.y >= 0.f) {
                    bounds.position.y = static_cast<float>(y * kTileSize) - bounds.size.y;
                    vel.y = 0.f;
                    onGround = true;
                } else if (solid && vel.y < 0.f) {
                    bounds.position.y = static_cast<float>((y + 1) * kTileSize);
                    vel.y = 0.f;
                }
            }
        }
    }
}

void Level::update(float dt) {
    for (auto& p : pickups_) {
        p.bobPhase += dt * 4.5f;
    }
}

void Level::render(sf::RenderTarget& target, const sf::View& camView) const {
    float leftPx = camView.getCenter().x - camView.getSize().x * 0.5f;
    float rightPx = camView.getCenter().x + camView.getSize().x * 0.5f;

    int startX = std::max(0, static_cast<int>(leftPx / kTileSize) - 1);
    int endX = std::min(width_ - 1, static_cast<int>(rightPx / kTileSize) + 1);

    for (int y = 0; y < height_; ++y) {
        for (int x = startX; x <= endX; ++x) {
            int t = getTile(x, y);
            if (t == 0) continue;
            sf::Sprite tile(tileset_, sf::IntRect({t * kTileSize, 0}, {kTileSize, kTileSize}));
            tile.setPosition({static_cast<float>(x * kTileSize), static_cast<float>(y * kTileSize)});
            target.draw(tile);
        }
    }

    // Checkpoints
    for (const auto& cp : checkpoints_) {
        sf::Sprite lantern(tileset_, sf::IntRect({7 * kTileSize, 0}, {kTileSize, kTileSize}));
        lantern.setPosition(cp.pos);
        if (cp.activated) lantern.setColor(sf::Color(160, 255, 190));
        target.draw(lantern);
    }

    // Chests
    for (const auto& ch : chests_) {
        sf::Sprite chest(tileset_, sf::IntRect({6 * kTileSize, 0}, {kTileSize, kTileSize}));
        chest.setPosition(ch.pos);
        if (ch.opened) chest.setColor(sf::Color(130, 120, 110));
        target.draw(chest);
    }

    // Pickups
    for (const auto& p : pickups_) {
        if (p.collected) continue;
        int iconIdx = (p.kind == WorldPickup::Kind::Coin) ? 0 : (p.kind == WorldPickup::Kind::HpPotion ? 1 : 2);
        sf::Sprite spr(itemsTexture_, sf::IntRect({iconIdx * 16, 0}, {16, 16}));
        spr.setPosition({p.pos.x, p.pos.y + std::sin(p.bobPhase) * 2.5f});
        target.draw(spr);
    }
}

} // namespace pk

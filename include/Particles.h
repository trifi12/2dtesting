#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

namespace pk {

struct Particle {
    sf::Vector2f pos;
    sf::Vector2f vel;
    sf::Color color;
    float size = 2.f;
    float life = 0.4f;
    float maxLife = 0.4f;
    bool gravity = false;
};

struct FloatingText {
    sf::Vector2f pos;
    sf::Vector2f vel{0.f, -26.f};
    std::string text;
    sf::Color color;
    float life = 0.85f;
    float maxLife = 0.85f;
};

class ParticleSystem {
public:
    void clear();
    void emitBurst(sf::Vector2f pos, sf::Color color, int count, float speed, float size = 2.f, bool gravity = true);
    void emitText(sf::Vector2f pos, const std::string& msg, sf::Color color);
    void update(float dt);
    void render(sf::RenderTarget& target, const sf::Font& font) const;

private:
    std::vector<Particle> particles_;
    std::vector<FloatingText> texts_;
};

} // namespace pk

#include <algorithm>
#include "Particles.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace pk {

void ParticleSystem::clear() {
    particles_.clear();
    texts_.clear();
}

void ParticleSystem::emitBurst(sf::Vector2f pos, sf::Color color, int count, float speed, float size, bool gravity) {
    for (int i = 0; i < count; ++i) {
        float angle = (static_cast<float>(std::rand() % 360)) * 3.1415926f / 180.f;
        float spd = speed * (0.4f + 0.6f * (static_cast<float>(std::rand() % 100) / 100.f));
        float life = 0.25f + 0.3f * (static_cast<float>(std::rand() % 100) / 100.f);
        particles_.push_back({
            pos,
            {std::cos(angle) * spd, std::sin(angle) * spd},
            color,
            size,
            life,
            life,
            gravity
        });
    }
}

void ParticleSystem::emitText(sf::Vector2f pos, const std::string& msg, sf::Color color) {
    texts_.push_back({pos, {0.f, -28.f}, msg, color, 0.85f, 0.85f});
}

void ParticleSystem::update(float dt) {
    for (int i = static_cast<int>(particles_.size()) - 1; i >= 0; --i) {
        auto& p = particles_[i];
        if (p.gravity) p.vel.y += 280.f * dt;
        p.pos += p.vel * dt;
        p.life -= dt;
        if (p.life <= 0.f) {
            particles_.erase(particles_.begin() + i);
        }
    }
    for (int i = static_cast<int>(texts_.size()) - 1; i >= 0; --i) {
        auto& t = texts_[i];
        t.pos += t.vel * dt;
        t.life -= dt;
        if (t.life <= 0.f) {
            texts_.erase(texts_.begin() + i);
        }
    }
}

void ParticleSystem::render(sf::RenderTarget& target, const sf::Font& font) const {
    for (const auto& p : particles_) {
        std::uint8_t a = static_cast<std::uint8_t>(255.f * std::max(0.f, p.life / p.maxLife));
        sf::RectangleShape rect({p.size, p.size});
        rect.setPosition(p.pos);
        rect.setFillColor(sf::Color(p.color.r, p.color.g, p.color.b, a));
        target.draw(rect);
    }

    for (const auto& t : texts_) {
        std::uint8_t a = static_cast<std::uint8_t>(255.f * std::max(0.f, t.life / t.maxLife));
        sf::Text txt(font, t.text, 9);
        txt.setStyle(sf::Text::Bold);
        txt.setFillColor(sf::Color(t.color.r, t.color.g, t.color.b, a));
        txt.setOutlineColor(sf::Color(15, 15, 22, a));
        txt.setOutlineThickness(1.f);
        txt.setPosition(t.pos);
        target.draw(txt);
    }
}

} // namespace pk

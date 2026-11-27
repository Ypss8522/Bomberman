#include "game/Bomb.hpp"
#include <cmath>
#include <SFML/Graphics.hpp>
#include "game/World.hpp"

namespace bm {

void Bomb::update(float dt, World& world) {
    fuse_ -= dt;
    age_ += dt;

    if (slide_ == Direction::None) return;

    progress_ = std::min(1.f, progress_ + dt / cfg::kSlideStep);
    if (progress_ >= 1.f) {
        const Point next = tile_ + toVector(slide_);
        if (world.canBombEnter(next, this)) {
            stepTo(next);
        } else {
            slide_ = Direction::None;  // chocó con muro, bloque, bomba o jugador
        }
    }
}

bool Bomb::kick(Direction dir, World& world) {
    if (dir == Direction::None || isSliding()) return false;
    if (!world.canBombEnter(tile_ + toVector(dir), this)) return false;
    slide_ = dir;
    progress_ = 1.f;  // listo para dar el primer paso en el siguiente update
    return true;
}

void Bomb::draw(sf::RenderTarget& target) const {
    const float k = static_cast<float>(cfg::kTile) / 48.f;
    const sf::Vector2f c = visualCenter();
    const float pulse = 1.f + 0.08f * std::sin(age_ * 9.f);
    const float r = 15.f * k * pulse;
    const bool warning = fuse_ < 0.8f && static_cast<int>(age_ * 10.f) % 2 == 0;

    sf::CircleShape body(r);
    body.setOrigin(r, r);
    body.setPosition(c.x, c.y + 2.f * k);
    body.setFillColor(warning ? sf::Color(200, 40, 40) : sf::Color(25, 25, 30));
    body.setOutlineThickness(2.f * k);
    body.setOutlineColor(cfg::kDorado);
    target.draw(body);

    sf::CircleShape shine(3.5f * k);
    shine.setOrigin(3.5f * k, 3.5f * k);
    shine.setPosition(c.x - 5.f * k, c.y - 3.f * k);
    shine.setFillColor(sf::Color(255, 255, 255, 150));
    target.draw(shine);

    sf::RectangleShape wick({3.f * k, 9.f * k});
    wick.setOrigin(1.5f * k, 9.f * k);
    wick.setPosition(c.x + 6.f * k, c.y - 11.f * k);
    wick.setRotation(25.f);
    wick.setFillColor(sf::Color(150, 110, 60));
    target.draw(wick);

    const float flicker = 3.f + std::sin(age_ * 30.f);
    sf::CircleShape spark(flicker * k);
    spark.setOrigin(flicker * k, flicker * k);
    spark.setPosition(c.x + 9.f * k, c.y - 19.f * k);
    spark.setFillColor(static_cast<int>(age_ * 20.f) % 2 == 0 ? sf::Color(255, 210, 60) : sf::Color(255, 120, 30));
    target.draw(spark);
}

}  // namespace bm

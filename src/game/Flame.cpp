#include "game/Flame.hpp"
#include <SFML/Graphics/RectangleShape.hpp>

namespace bm {

void Flame::draw(sf::RenderTarget& target) const {
    const float life = std::clamp(age_ / lifetime_, 0.f, 1.f);
    const auto alpha = static_cast<sf::Uint8>(255.f * (1.f - 0.6f * life));

    const float outerSize = static_cast<float>(cfg::kTile) - 6.f;
    const float innerSize = outerSize * 0.6f * (1.f - 0.3f * life);

    sf::RectangleShape outer({outerSize, outerSize});
    outer.setOrigin(outerSize / 2.f, outerSize / 2.f);
    outer.setFillColor(piercing_ ? sf::Color(30, 195, 255, alpha) : sf::Color(255, 110, 30, alpha));

    sf::RectangleShape inner({innerSize, innerSize});
    inner.setOrigin(innerSize / 2.f, innerSize / 2.f);
    inner.setFillColor(piercing_ ? sf::Color(225, 252, 255, alpha) : sf::Color(255, 232, 120, alpha));

    for (const Point& p : tiles_) {
        const sf::Vector2f c = cfg::tileCenter(p);
        outer.setPosition(c);
        inner.setPosition(c);
        target.draw(outer);
        target.draw(inner);
    }
}

}  // namespace bm

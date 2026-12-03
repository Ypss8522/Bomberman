#include "game/Coin.hpp"
#include <algorithm>
#include <cmath>
#include <SFML/Graphics.hpp>

namespace bm {

void Coin::draw(sf::RenderTarget& target) const {
    const float k = static_cast<float>(cfg::kTile) / 48.f;
    const sf::Vector2f base = cfg::tileCenter(tile());
    const float bob = std::sin(age_ * 5.f) * 2.5f * k;
    const sf::Vector2f c{base.x, base.y + bob};
    const float spin = 0.35f + 0.65f * std::abs(std::cos(age_ * 4.5f));
    const bool doubleCoin = value_ >= 2;

    // Sombra en el piso
    sf::CircleShape shadow(9.f * k);
    shadow.setOrigin(9.f * k, 9.f * k);
    shadow.setScale(spin, 0.4f);
    shadow.setPosition(base.x, base.y + 13.f * k);
    shadow.setFillColor(sf::Color(0, 0, 0, 85));
    target.draw(shadow);

    const sf::Color outerFill = doubleCoin ? sf::Color(60, 215, 175) : cfg::kDorado;
    const sf::Color innerFill = doubleCoin ? sf::Color(225, 255, 245) : sf::Color(255, 224, 110);
    const sf::Color rimColor  = doubleCoin ? sf::Color(15, 110, 88)  : sf::Color(150, 95, 15);

    const float r = 11.5f * k;
    sf::CircleShape outer(r);
    outer.setOrigin(r, r);
    outer.setScale(spin, 1.f);
    outer.setPosition(c);
    outer.setFillColor(outerFill);
    outer.setOutlineThickness(2.f * k);
    outer.setOutlineColor(rimColor);
    target.draw(outer);

    const float ir = 7.5f * k;
    sf::CircleShape inner(ir);
    inner.setOrigin(ir, ir);
    inner.setScale(spin, 1.f);
    inner.setPosition(c);
    inner.setFillColor(innerFill);
    target.draw(inner);

    // Detalle central (vertical en moneda normal, doble barra en moneda de +2)
    sf::RectangleShape bar({2.4f * k, 8.f * k});
    bar.setOrigin(1.2f * k, 4.f * k);
    bar.setScale(spin, 1.f);
    bar.setFillColor(rimColor);
    if (doubleCoin) {
        bar.setPosition(c.x - 2.3f * k * spin, c.y);
        target.draw(bar);
        bar.setPosition(c.x + 2.3f * k * spin, c.y);
        target.draw(bar);
    } else {
        bar.setPosition(c);
        target.draw(bar);
    }
}

}  // namespace bm

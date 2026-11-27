#include "ui/Ui.hpp"
#include <cmath>
#include "core/Config.hpp"

namespace bm::ui {

void drawText(sf::RenderTarget& target, const sf::Font* font, const std::string& str, unsigned size,
              sf::Vector2f pos, sf::Color color, Align align, bool bold) {
    if (!font) return;

    sf::Text text(str, *font, size);
    text.setFillColor(color);
    if (bold) text.setStyle(sf::Text::Bold);

    const sf::FloatRect b = text.getLocalBounds();
    float x = pos.x;
    if (align == Align::Center) x -= b.left + b.width / 2.f;
    else if (align == Align::Right) x -= b.left + b.width;

    text.setPosition(std::round(x), std::round(pos.y));
    target.draw(text);
}

void drawLogo(sf::RenderTarget& target, const ResourceManager& res, sf::Vector2f center, float height) {
    if (const sf::Texture* tex = res.logo()) {
        sf::Sprite sprite(*tex);
        const sf::Vector2u size = tex->getSize();
        const float s = height / static_cast<float>(size.y);
        sprite.setOrigin(static_cast<float>(size.x) / 2.f, static_cast<float>(size.y) / 2.f);
        sprite.setScale(s, s);
        sprite.setPosition(center);
        target.draw(sprite);
        return;
    }

    // Escudo dibujado por código (reemplázalo por el logo oficial en assets/images/unsa_logo.png)
    const float h = height;
    const float w = height * 0.82f;

    sf::ConvexShape shield(7);
    shield.setPoint(0, {-0.50f * w, -0.50f * h});
    shield.setPoint(1, {0.50f * w, -0.50f * h});
    shield.setPoint(2, {0.50f * w, 0.05f * h});
    shield.setPoint(3, {0.30f * w, 0.32f * h});
    shield.setPoint(4, {0.00f * w, 0.50f * h});
    shield.setPoint(5, {-0.30f * w, 0.32f * h});
    shield.setPoint(6, {-0.50f * w, 0.05f * h});
    shield.setPosition(center);
    shield.setFillColor(cfg::kGuinda);
    shield.setOutlineThickness(std::max(2.f, h * 0.045f));
    shield.setOutlineColor(cfg::kDorado);
    target.draw(shield);

    sf::RectangleShape band({w * 0.86f, h * 0.26f});
    band.setOrigin(w * 0.43f, h * 0.13f);
    band.setPosition(center.x, center.y - h * 0.08f);
    band.setFillColor(cfg::kGuindaOscuro);
    target.draw(band);

    sf::CircleShape medal(h * 0.11f);
    medal.setOrigin(h * 0.11f, h * 0.11f);
    medal.setPosition(center.x, center.y + h * 0.22f);
    medal.setFillColor(cfg::kDorado);
    target.draw(medal);

    drawText(target, res.font(), "UNSA", static_cast<unsigned>(h * 0.2f),
             {center.x, center.y - h * 0.08f - h * 0.13f}, cfg::kBlanco, Align::Center, true);
}

}  // namespace bm::ui

#include "ui/Ui.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <vector>

namespace bm::ui {

namespace {

sf::String toUtf8(const std::string& str) {
    return sf::String::fromUtf8(str.begin(), str.end());
}

}  // namespace

void drawText(sf::RenderTarget& target, const sf::Font* font, const std::string& str, unsigned size,
              sf::Vector2f pos, sf::Color color, Align align, bool bold) {
    if (!font) return;

    sf::Text text(toUtf8(str), *font, size);
    text.setFillColor(color);
    if (bold) text.setStyle(sf::Text::Bold);

    const sf::FloatRect b = text.getLocalBounds();
    float x = pos.x;
    if (align == Align::Center) x -= b.left + b.width / 2.f;
    else if (align == Align::Right) x -= b.left + b.width;

    text.setPosition(std::round(x), std::round(pos.y));
    target.draw(text);
}

float drawWrappedText(sf::RenderTarget& target, const sf::Font* font, const std::string& str, unsigned size,
                      sf::FloatRect area, sf::Color color, Align align, float lineSpacing) {
    if (!font || str.empty()) return 0.f;

    std::istringstream iss(str);
    std::vector<std::string> words;
    std::string word;
    while (iss >> word) words.push_back(word);

    std::vector<std::string> lines;
    std::string current;
    sf::Text probe("", *font, size);

    for (const std::string& w : words) {
        const std::string candidate = current.empty() ? w : (current + " " + w);
        probe.setString(toUtf8(candidate));
        if (!current.empty() && probe.getLocalBounds().width > area.width) {
            lines.push_back(current);
            current = w;
        } else {
            current = candidate;
        }
    }
    if (!current.empty()) lines.push_back(current);

    const float stepY = font->getLineSpacing(size) + lineSpacing;
    float y = area.top;
    for (const std::string& line : lines) {
        float x = area.left;
        if (align == Align::Center) x = area.left + area.width / 2.f;
        else if (align == Align::Right) x = area.left + area.width;
        drawText(target, font, line, size, {x, y}, color, align, false);
        y += stepY;
    }
    return y - area.top;
}

void drawCoinIcon(sf::RenderTarget& target, const sf::Font* font, sf::Vector2f center, float radius,
                  float animTime, int value) {
    const float spin = animTime > 0.f ? (0.45f + 0.55f * std::abs(std::cos(animTime * 4.5f))) : 1.f;
    const bool doubleCoin = value >= 2;

    const sf::Color outerFill = doubleCoin ? sf::Color(60, 215, 175) : cfg::kDorado;
    const sf::Color innerFill = doubleCoin ? sf::Color(235, 255, 245) : sf::Color(255, 224, 110);
    const sf::Color rimColor  = doubleCoin ? sf::Color(20, 110, 90)  : sf::Color(150, 95, 15);

    sf::CircleShape outer(radius);
    outer.setOrigin(radius, radius);
    outer.setScale(spin, 1.f);
    outer.setPosition(center);
    outer.setFillColor(outerFill);
    outer.setOutlineThickness(std::max(1.5f, radius * 0.16f));
    outer.setOutlineColor(rimColor);
    target.draw(outer);

    sf::CircleShape inner(radius * 0.66f);
    inner.setOrigin(radius * 0.66f, radius * 0.66f);
    inner.setScale(spin, 1.f);
    inner.setPosition(center);
    inner.setFillColor(innerFill);
    target.draw(inner);

    if (spin > 0.55f && font) {
        const unsigned fsz = static_cast<unsigned>(std::max(9.f, radius * 1.15f));
        const std::string sym = doubleCoin ? std::to_string(value) : "$";
        drawText(target, font, sym, fsz, {center.x, center.y - static_cast<float>(fsz) * 0.62f}, rimColor,
                 Align::Center, true);
    }
}

void drawButton(sf::RenderTarget& target, const sf::Font* font, sf::FloatRect rect, const std::string& label,
                unsigned fontSize, bool selected, bool hovered, sf::Color accent) {
    const bool active = selected || hovered;

    if (active) {
        sf::RectangleShape glow({rect.width + 8.f, rect.height + 8.f});
        glow.setPosition(rect.left - 4.f, rect.top - 4.f);
        glow.setFillColor(sf::Color(accent.r, accent.g, accent.b, 45));
        target.draw(glow);
    }

    sf::RectangleShape box({rect.width, rect.height});
    box.setPosition(rect.left, rect.top);
    box.setFillColor(active ? cfg::shade(cfg::kGuinda, 1.05f) : cfg::kGuindaOscuro);
    box.setOutlineThickness(active ? 2.5f : 1.5f);
    box.setOutlineColor(active ? accent : sf::Color(145, 95, 105));
    target.draw(box);

    if (selected) {
        sf::RectangleShape bar({6.f, rect.height - 8.f});
        bar.setPosition(rect.left + 4.f, rect.top + 4.f);
        bar.setFillColor(accent);
        target.draw(bar);
    }

    const sf::Vector2f textPos{rect.left + rect.width / 2.f,
                               rect.top + (rect.height - static_cast<float>(fontSize) * 1.2f) / 2.f};
    drawText(target, font, label, fontSize, textPos, active ? accent : cfg::kBlanco, Align::Center, active);
}

void drawCheckerBackground(sf::RenderTarget& target, float time, float speed, sf::Color evenCol, sf::Color oddCol) {
    const float w = static_cast<float>(cfg::kWindowW);
    const float h = static_cast<float>(cfg::kWindowH);
    constexpr float kStep = 52.f;

    // Capa base continua en oddCol: evita cualquier grieta subpíxel entre casillas al escalar a pantalla completa.
    sf::RectangleShape backdrop({w, h});
    backdrop.setPosition(0.f, 0.f);
    backdrop.setFillColor(oddCol);
    target.draw(backdrop);

    // El periodo debe ser 2 * kStep para conservar exactamente la paridad blanco/negro al reiniciar el ciclo.
    const float period = kStep * 2.f;
    float offset = std::fmod(time * speed, period);
    if (offset < 0.f) offset += period;

    const int cols = static_cast<int>(std::ceil(w / kStep));
    const int rows = static_cast<int>(std::ceil(h / kStep));

    sf::RectangleShape cell;
    cell.setFillColor(evenCol);

    for (int row = -2; row <= rows; ++row) {
        const float rawY0 = static_cast<float>(row) * kStep + offset;
        const float rawY1 = rawY0 + kStep;
        const float y0 = std::max(0.f, rawY0);
        const float y1 = std::min(h, rawY1);
        if (y1 <= y0) continue;

        for (int col = 0; col < cols; ++col) {
            if (((col + row) & 1) != 0) continue;
            const float x0 = static_cast<float>(col) * kStep;
            const float x1 = std::min(w, x0 + kStep);
            if (x1 <= x0) continue;

            cell.setPosition(x0, y0);
            cell.setSize({x1 - x0, y1 - y0});
            target.draw(cell);
        }
    }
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

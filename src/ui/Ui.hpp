#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "core/ResourceManager.hpp"

namespace bm::ui {

enum class Align { Left, Center, Right };

// Dibuja texto. Si no hay fuente disponible simplemente no dibuja nada (el juego sigue funcionando).
void drawText(sf::RenderTarget& target, const sf::Font* font, const std::string& text, unsigned size,
              sf::Vector2f pos, sf::Color color, Align align = Align::Left, bool bold = false);

// Logo de la UNSA: usa assets/images/unsa_logo.png si existe; si no, dibuja un escudo por código.
void drawLogo(sf::RenderTarget& target, const ResourceManager& res, sf::Vector2f center, float height);

}  // namespace bm::ui

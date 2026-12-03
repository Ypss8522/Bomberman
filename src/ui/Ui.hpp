#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "core/Config.hpp"
#include "core/ResourceManager.hpp"

namespace bm::ui {

enum class Align { Left, Center, Right };

// Dibuja texto UTF-8. Si no hay fuente disponible simplemente no dibuja nada (el juego sigue funcionando).
void drawText(sf::RenderTarget& target, const sf::Font* font, const std::string& text, unsigned size,
              sf::Vector2f pos, sf::Color color, Align align = Align::Left, bool bold = false);

// Dibuja texto multilínea ajustado al ancho de `area`. Devuelve la altura total ocupada.
float drawWrappedText(sf::RenderTarget& target, const sf::Font* font, const std::string& text, unsigned size,
                      sf::FloatRect area, sf::Color color, Align align = Align::Center, float lineSpacing = 4.f);

// Icono vectorial de moneda dorada (o doble esmeralda/dorada si value >= 2).
void drawCoinIcon(sf::RenderTarget& target, const sf::Font* font, sf::Vector2f center, float radius,
                  float animTime = 0.f, int value = 1);

// Botón estilizado interactivo para menús y tienda.
void drawButton(sf::RenderTarget& target, const sf::Font* font, sf::FloatRect rect, const std::string& label,
                unsigned fontSize, bool selected, bool hovered, sf::Color accent = cfg::kDorado);

// Logo de la UNSA: usa assets/images/unsa_logo.png si existe; si no, dibuja un escudo por código.
void drawLogo(sf::RenderTarget& target, const ResourceManager& res, sf::Vector2f center, float height);

}  // namespace bm::ui

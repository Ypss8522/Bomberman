#pragma once
#include <optional>
#include <string>
#include <vector>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace bm {

// Carga recursos externos. Si algo falta lanza ResourceException internamente,
// la captura y el juego sigue funcionando con una alternativa
// (fuente = sin textos, logo = escudo dibujado por código).
class ResourceManager {
public:
    ResourceManager();

    const sf::Font* font() const { return font_ ? &*font_ : nullptr; }
    const sf::Texture* logo() const { return logo_ ? &*logo_ : nullptr; }

private:
    void loadFont(const std::vector<std::string>& candidates);  // throws ResourceException
    void loadLogo(const std::string& path);                     // throws ResourceException

    std::optional<sf::Font> font_;
    std::optional<sf::Texture> logo_;
};

}  // namespace bm

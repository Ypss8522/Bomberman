#pragma once
#include <string>
#include <SFML/Graphics.hpp>

namespace bm {

class World;

// Panel superpuesto de ayuda rápida en partida ([?] / tecla H): muestra poderes activos, escenario y controles.
class HelpOverlay {
public:
    void open() { open_ = true; }
    void close() { open_ = false; }
    void toggle() { open_ = !open_; }
    bool isOpen() const { return open_; }

    void update(float dt) { animTime_ += dt; }
    bool handleEvent(const sf::Event& event);
    void draw(sf::RenderTarget& target, const sf::Font* font, const World& world,
              const std::string& stageName, const std::string& stageDesc, bool vsAI, int playerCount,
              sf::Vector2i mousePos) const;

    static sf::FloatRect closeButtonRect();
    static std::string tipForPickup(const std::string& powerName);

private:
    bool open_{false};
    float animTime_{0.f};
};

}  // namespace bm

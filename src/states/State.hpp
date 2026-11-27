#pragma once
#include <SFML/Graphics.hpp>

namespace bm {

class Game;

// PATRÓN STATE: cada pantalla del juego (menú, partida, fin) es una clase con el mismo interfaz.
// Game solo conoce "el estado actual" y le delega todo.
class State {
public:
    explicit State(Game& game) : game_(game) {}
    virtual ~State() = default;
    State(const State&) = delete;
    State& operator=(const State&) = delete;

    virtual void handleEvent(const sf::Event& event) = 0;
    virtual void update(float dt) = 0;
    virtual void draw(sf::RenderTarget& target) = 0;

protected:
    Game& game_;
};

}  // namespace bm

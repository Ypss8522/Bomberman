#pragma once
#include "game/Player.hpp"

namespace bm {

class World;

// Controlador de IA para el Jugador 2: caza al Jugador 1, evita explosiones y abre camino con bombas.
class BotController {
public:
    void reset() { bombCooldown_ = 0.f; }
    void update(float dt, Player& ai, World& world);

private:
    float bombCooldown_{0.f};
};

}  // namespace bm

#pragma once
#include "game/Player.hpp"

namespace bm {

class World;

// Controlador de IA: caza al rival más cercano (priorizando al jugador humano), evita explosiones y abre camino.
class BotController {
public:
    void reset() { bombCooldown_ = 0.f; }
    void update(float dt, Player& ai, World& world, bool frozen = false);

private:
    float bombCooldown_{0.f};
};

}  // namespace bm

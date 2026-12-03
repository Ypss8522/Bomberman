#pragma once
#include "core/Exceptions.hpp"
#include "core/Logger.hpp"
#include "game/Player.hpp"
#include "game/World.hpp"

namespace bm {

// PATRÓN COMMAND: cada acción del jugador es un objeto. Así las teclas se pueden
// reasignar, y un agente/IA podría ejecutar los mismos comandos que una persona.
class Command {
public:
    virtual ~Command() = default;
    virtual void execute(Player& player, World& world) const = 0;
};

class MoveCommand final : public Command {
public:
    explicit MoveCommand(Direction d) : dir_(d) {}
    void execute(Player& player, World&) const override { player.setDesiredDirection(dir_); }

private:
    Direction dir_;
};

class PlaceBombCommand final : public Command {
public:
    void execute(Player& player, World& world) const override {
        try {
            world.placeBomb(player);
        } catch (const InvalidActionException& e) {  // manejo de excepciones
            Logger::instance().info(player.name() + ": " + e.what());
        }
    }
};

class DetonateBombsCommand final : public Command {
public:
    void execute(Player& player, World& world) const override {
        try {
            world.detonateClockBombs(player);
        } catch (const InvalidActionException& e) {
            Logger::instance().info(player.name() + ": " + e.what());
        }
    }
};

}  // namespace bm

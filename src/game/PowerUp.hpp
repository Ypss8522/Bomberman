#pragma once
#include <memory>
#include <string>
#include <SFML/Graphics/Color.hpp>
#include "game/Entity.hpp"

namespace bm {

class Player;

enum class PowerUpIcon { Cross, Arrow, Bomb, Ring, Clock, Radar, Bolt, Ghost };

// PATRÓN STRATEGY: cada power-up es una estrategia intercambiable que sabe "aplicarse" a un jugador.
// Para añadir uno nuevo basta una subclase + registrarla en PowerUpFactory.
class PowerUpEffect {
public:
    virtual ~PowerUpEffect() = default;
    virtual void apply(Player& player) const = 0;
    virtual std::string name() const = 0;
    virtual sf::Color color() const = 0;
    virtual PowerUpIcon icon() const = 0;
    virtual bool isRare() const { return false; }
};

enum class PowerUpType {
    Range,
    Speed,
    ExtraBomb,
    Shield,
    ClockBomb,
    HomingBomb,
    PiercingFlame,
    GhostStep
};

// PATRÓN FACTORY: centraliza la creación de efectos (el resto del código no conoce las clases concretas).
class PowerUpFactory {
public:
    static std::unique_ptr<PowerUpEffect> create(PowerUpType type);  // lanza GameException si el tipo no existe
    static PowerUpType randomType();                                 // con pesos de probabilidad
};

// Objeto recogible en el tablero: contiene (composición) una estrategia.
class PowerUp final : public Entity {
public:
    PowerUp(Point tile, std::unique_ptr<PowerUpEffect> effect)
        : Entity(tile), effect_(std::move(effect)) {}

    void update(float dt, World&) override { age_ += dt; }
    void draw(sf::RenderTarget& target) const override;

    const PowerUpEffect& effect() const { return *effect_; }

private:
    std::unique_ptr<PowerUpEffect> effect_;
    float age_{0.f};
};

}  // namespace bm

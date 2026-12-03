#pragma once
#include <memory>
#include <string>
#include <SFML/Graphics/Color.hpp>
#include "game/Entity.hpp"

namespace bm {

class Player;

// Bonificadores desbloqueados mediante cartas en la tienda: al comprarse, pueden salir al destruir libros.
struct UnlockedBonuses {
    bool clockBomb{false};
    bool homingBomb{false};
    bool piercingFlame{false};
    bool ghostStep{false};
    bool doublePowder{false};
    bool turboShield{false};
};

enum class PowerUpIcon { Cross, Arrow, Bomb, Ring, Boot, Clock, Radar, Bolt, Ghost, DoubleBomb, TurboShield };

// Dibuja el ícono vectorial de un power-up centrado en `c` con escala `k`.
void drawPowerUpIcon(sf::RenderTarget& target, PowerUpIcon icon, sf::Vector2f c, float k);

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
    Kick,
    ClockBomb,
    HomingBomb,
    PiercingFlame,
    GhostStep,
    DoublePowder,
    TurboShield
};

// PATRÓN FACTORY: centraliza la creación de efectos (el resto del código no conoce las clases concretas).
class PowerUpFactory {
public:
    static std::unique_ptr<PowerUpEffect> create(PowerUpType type);  // lanza GameException si el tipo no existe
    static PowerUpType randomType(const UnlockedBonuses& unlocked);  // solo sortea cartas desbloqueadas + clásicos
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

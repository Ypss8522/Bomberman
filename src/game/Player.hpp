#pragma once
#include <algorithm>
#include <string>
#include <SFML/Graphics/Color.hpp>
#include "game/Entity.hpp"

namespace bm {

struct PlayerStats {
    int maxBombs{1};
    int range{cfg::kBaseRange};
    float speed{cfg::kBaseSpeed};  // casillas por segundo
};

// Monedas persistentes de cada jugador entre rondas de una misma partida.
struct PlayerLoadout {
    int coins{cfg::kStartCoins};
};

// Un "alumno" de la UNSA controlado por un jugador o por la IA.
class Player final : public Entity {
public:
    Player(int id, std::string name, Point spawn, sf::Color shirt);

    void update(float dt, World& world) override;
    void draw(sf::RenderTarget& target) const override;
    // Dibuja al alumno en cualquier posición/escala (lo usan los menús).
    void drawAt(sf::RenderTarget& target, sf::Vector2f center, float scale = 1.f) const;

    void setDesiredDirection(Direction d) { desired_ = d; }

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const PlayerStats& stats() const { return stats_; }
    bool isAlive() const { return alive_; }
    bool isMoving() const { return progress_ < 1.f; }
    void kill() { alive_ = false; }
    bool isShielded() const { return shieldTime_ > 0.f; }

    // Monedas y habilidades obtenidas en el tablero
    int coins() const { return coins_; }
    void addCoins(int amount) { coins_ = std::max(0, coins_ + amount); }
    bool spendCoins(int amount) {
        if (amount < 0 || coins_ < amount) return false;
        coins_ -= amount;
        return true;
    }

    void applyLoadout(const PlayerLoadout& loadout);

    bool hasClockBomb() const { return clockBomb_; }
    void grantClockBomb() { clockBomb_ = true; }

    bool hasHomingBomb() const { return homingBomb_; }
    void grantHomingBomb() { homingBomb_ = true; }

    bool hasPiercingFlame() const { return piercingFlame_; }
    void grantPiercingFlame() { piercingFlame_ = true; }

    bool hasGhostStep() const { return ghostStep_; }
    void grantGhostStep() { ghostStep_ = true; }

    bool hasKick() const { return canKick_; }
    void grantKick() { canKick_ = true; }
    void flashPickup(sf::Color c) {
        pickupFlash_ = 0.6f;
        pickupColor_ = c;
    }

    // Efectos de los power-ups (con topes para que el juego no se rompa).
    void increaseRange() { stats_.range = std::min(stats_.range + 1, cfg::kMaxRange); }
    void increaseSpeed() { stats_.speed = std::min(stats_.speed + cfg::kSpeedStep, cfg::kMaxSpeed); }
    void increaseBombs() { stats_.maxBombs = std::min(stats_.maxBombs + 1, cfg::kMaxBombs); }
    void grantShield(float seconds) { shieldTime_ = std::max(shieldTime_, seconds); }

private:
    int id_;
    std::string name_;
    sf::Color shirt_;
    PlayerStats stats_;
    int coins_{0};
    bool clockBomb_{false};
    bool homingBomb_{false};
    bool piercingFlame_{false};
    bool ghostStep_{false};
    bool canKick_{false};
    Direction desired_{Direction::None};
    Direction facing_{Direction::Down};
    Direction slideDir_{Direction::None};
    bool alive_{true};
    float shieldTime_{0.f};
    float animTime_{0.f};
    float pickupFlash_{0.f};
    sf::Color pickupColor_{sf::Color::White};
};

}  // namespace bm

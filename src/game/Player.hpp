#pragma once
#include <string>
#include <SFML/Graphics/Color.hpp>
#include "game/Entity.hpp"

namespace bm {

struct PlayerStats {
    int maxBombs{1};
    int range{cfg::kBaseRange};
    float speed{cfg::kBaseSpeed};  // casillas por segundo
};

// Un "alumno" de la UNSA controlado por un jugador.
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
    void kill() { alive_ = false; }
    bool isShielded() const { return shieldTime_ > 0.f; }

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
    Direction desired_{Direction::None};
    Direction facing_{Direction::Down};
    bool alive_{true};
    float shieldTime_{0.f};
    float animTime_{0.f};
};

}  // namespace bm

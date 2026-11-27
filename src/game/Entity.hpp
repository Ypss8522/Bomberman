#pragma once
#include <algorithm>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/System/Vector2.hpp>
#include "core/Config.hpp"
#include "core/Point.hpp"

namespace bm {

class World;

// Clase base abstracta (POLIMORFISMO): todo lo que vive en el tablero es una Entity.
// El mundo las guarda en std::unique_ptr<Entity-derivada> y llama a update()/draw().
class Entity {
public:
    explicit Entity(Point tile) : tile_(tile), prevTile_(tile) {}
    virtual ~Entity() = default;
    Entity(const Entity&) = delete;
    Entity& operator=(const Entity&) = delete;

    virtual void update(float dt, World& world) = 0;
    virtual void draw(sf::RenderTarget& target) const = 0;

    Point tile() const { return tile_; }
    bool isExpired() const { return expired_; }
    void expire() { expired_ = true; }

protected:
    // La posición lógica salta a la casilla destino; la visual se interpola con progress_.
    void stepTo(Point p) {
        prevTile_ = tile_;
        tile_ = p;
        progress_ = 0.f;
    }
    sf::Vector2f visualCenter() const {
        const sf::Vector2f a = cfg::tileCenter(prevTile_);
        const sf::Vector2f b = cfg::tileCenter(tile_);
        const float t = std::clamp(progress_, 0.f, 1.f);
        return a + (b - a) * t;
    }

    Point tile_;
    Point prevTile_;
    float progress_{1.f};  // 0..1; 1 = ya llegó a la casilla
    bool expired_{false};
};

}  // namespace bm

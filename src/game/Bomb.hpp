#pragma once
#include "game/Entity.hpp"

namespace bm {

class Bomb final : public Entity {
public:
    Bomb(Point tile, int ownerId, int range)
        : Entity(tile), owner_(ownerId), range_(range), fuse_(cfg::kFuseTime) {}

    void update(float dt, World& world) override;
    void draw(sf::RenderTarget& target) const override;

    // Empujar la bomba: empieza a deslizarse hasta chocar con algo. Devuelve false si no puede.
    bool kick(Direction dir, World& world);
    void detonateNow() { fuse_ = 0.f; }  // para reacciones en cadena

    bool isFuseOver() const { return fuse_ <= 0.f; }
    bool isSliding() const { return slide_ != Direction::None; }
    int owner() const { return owner_; }
    int range() const { return range_; }

private:
    int owner_;
    int range_;
    float fuse_;
    float age_{0.f};
    Direction slide_{Direction::None};
};

}  // namespace bm

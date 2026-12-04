#pragma once
#include "game/Entity.hpp"

namespace bm {

struct BombOptions {
    bool clock{false};
    bool homing{false};
    bool piercing{false};
    bool hazard{false};
};

class Bomb final : public Entity {
public:
    Bomb(Point tile, int ownerId, int range, BombOptions opts = {}, float fuseOverride = -1.f)
        : Entity(tile),
          owner_(ownerId),
          range_(range),
          opts_(opts),
          fuse_(fuseOverride > 0.f ? fuseOverride : (opts.clock ? cfg::kClockFuseTime : cfg::kFuseTime)) {
        totalFuse_ = fuse_;
    }

    void update(float dt, World& world) override;
    void draw(sf::RenderTarget& target) const override;

    // Empujar la bomba: empieza a deslizarse hasta chocar con algo. Devuelve false si no puede.
    bool kick(Direction dir, World& world);
    void detonateNow() { fuse_ = 0.f; }  // para reacciones en cadena y Bomba Reloj

    bool isFuseOver() const { return fuse_ <= 0.f; }
    float fuseRemaining() const { return fuse_; }
    bool isSliding() const { return slide_ != Direction::None; }
    Direction slideDirection() const { return slide_; }
    bool isClockBomb() const { return opts_.clock; }
    bool isHoming() const { return opts_.homing; }
    bool isPiercing() const { return opts_.piercing; }
    bool isHazard() const { return opts_.hazard; }
    int owner() const { return owner_; }
    int range() const { return range_; }

private:
    int owner_;
    int range_;
    BombOptions opts_;
    float fuse_;
    float totalFuse_{cfg::kFuseTime};
    float age_{0.f};
    float homingTimer_{cfg::kHomingInterval};
    Direction slide_{Direction::None};
    Direction lookDir_{Direction::Down};
};

}  // namespace bm

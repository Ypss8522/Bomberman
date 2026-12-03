#pragma once
#include <algorithm>
#include <utility>
#include <vector>
#include "game/Entity.hpp"

namespace bm {

// Una explosión: conjunto de casillas en llamas durante un tiempo corto.
class Flame final : public Entity {
public:
    Flame(Point origin, std::vector<Point> tiles, float lifetime, bool piercing = false)
        : Entity(origin), tiles_(std::move(tiles)), lifetime_(lifetime), piercing_(piercing) {}

    void update(float dt, World&) override {
        age_ += dt;
        if (age_ >= lifetime_) expire();
    }
    void draw(sf::RenderTarget& target) const override;

    bool covers(Point p) const { return std::find(tiles_.begin(), tiles_.end(), p) != tiles_.end(); }

private:
    std::vector<Point> tiles_;
    float lifetime_;
    bool piercing_;
    float age_{0.f};
};

}  // namespace bm

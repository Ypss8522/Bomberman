#pragma once
#include "game/Entity.hpp"

namespace bm {

// Moneda coleccionable que aparece al destruir bloques (libros) para gastar en la tienda de cartas.
class Coin final : public Entity {
public:
    explicit Coin(Point tile, int value = 1) : Entity(tile), value_(value) {}

    void update(float dt, World&) override { age_ += dt; }
    void draw(sf::RenderTarget& target) const override;

    int value() const { return value_; }

private:
    int value_;
    float age_{0.f};
};

}  // namespace bm

#include "game/Player.hpp"
#include <algorithm>
#include <cmath>
#include <SFML/Graphics.hpp>
#include "game/Bomb.hpp"
#include "game/World.hpp"

namespace bm {

Player::Player(int id, std::string name, Point spawn, sf::Color shirt)
    : Entity(spawn), id_(id), name_(std::move(name)), shirt_(shirt) {}

void Player::applyLoadout(const PlayerLoadout& loadout, bool resetStats) {
    coins_ = loadout.coins;
    if (resetStats) {
        stats_.maxBombs = std::min(1 + loadout.bonusBombs, cfg::kMaxBombs);
        stats_.range = std::min(cfg::kBaseRange + loadout.bonusRange, cfg::kMaxRange);
        stats_.speed = std::min(cfg::kBaseSpeed + static_cast<float>(loadout.bonusSpeed) * cfg::kSpeedStep,
                                cfg::kMaxSpeed);
    }
    if (loadout.startShield > 0.f) grantShield(loadout.startShield);
    if (loadout.clockBomb) clockBomb_ = true;
    if (loadout.homingBomb) homingBomb_ = true;
    if (loadout.piercingFlame) piercingFlame_ = true;
    if (loadout.ghostStep) ghostStep_ = true;
}

void Player::update(float dt, World& world) {
    if (!alive_) return;

    animTime_ += dt;
    shieldTime_ = std::max(0.f, shieldTime_ - dt);

    // progress_ hace de "enfriamiento": no se puede dar otro paso hasta llegar a la casilla.
    progress_ = std::min(1.f, progress_ + dt * stats_.speed);
    if (desired_ == Direction::None || progress_ < 1.f) return;

    facing_ = desired_;
    const Point next = tile_ + toVector(desired_);

    if (Bomb* bomb = world.bombAt(next)) {
        bomb->kick(desired_, world);  // ¡empujar la bomba!
        return;
    }
    if (world.canWalkFor(next, *this)) stepTo(next);
}

void Player::draw(sf::RenderTarget& target) const {
    if (alive_) drawAt(target, visualCenter());
}

void Player::drawAt(sf::RenderTarget& target, sf::Vector2f c, float scale) const {
    const float k = scale * static_cast<float>(cfg::kTile) / 48.f;
    const bool moving = progress_ < 1.f;
    c.y += moving ? std::sin(animTime_ * 18.f) * 1.5f * k : 0.f;

    const sf::Color outline(30, 20, 25);
    const Point f = toVector(facing_);

    // aura espectral cuando tiene Capa Fantasma
    if (ghostStep_) {
        const float wave = 21.f + 2.f * std::sin(animTime_ * 6.f);
        sf::CircleShape aura(wave * k);
        aura.setOrigin(wave * k, wave * k);
        aura.setPosition(c);
        aura.setFillColor(sf::Color(70, 235, 195, 36));
        aura.setOutlineThickness(1.8f * k);
        aura.setOutlineColor(sf::Color(90, 245, 210, 145));
        target.draw(aura);
    }

    // sombra
    sf::CircleShape shadow(14.f * k);
    shadow.setOrigin(14.f * k, 14.f * k);
    shadow.setScale(1.f, 0.45f);
    shadow.setPosition(c.x, c.y + 19.f * k);
    shadow.setFillColor(sf::Color(0, 0, 0, 70));
    target.draw(shadow);

    // mochila (queda "detrás" según hacia dónde mira)
    sf::RectangleShape pack({14.f * k, 16.f * k});
    pack.setOrigin(7.f * k, 8.f * k);
    pack.setPosition(c.x - static_cast<float>(f.x) * 10.f * k, c.y + 6.f * k - static_cast<float>(f.y) * 8.f * k);
    pack.setFillColor(cfg::kDorado);
    pack.setOutlineThickness(1.5f * k);
    pack.setOutlineColor(outline);
    target.draw(pack);

    // piernas
    sf::RectangleShape leg({8.f * k, 7.f * k});
    leg.setOrigin(4.f * k, 0.f);
    leg.setFillColor(sf::Color(40, 40, 60));
    leg.setPosition(c.x - 6.f * k, c.y + 16.f * k);
    target.draw(leg);
    leg.setPosition(c.x + 6.f * k, c.y + 16.f * k);
    target.draw(leg);

    // polo con los colores de la universidad + franja dorada
    sf::RectangleShape body({24.f * k, 20.f * k});
    body.setOrigin(12.f * k, 10.f * k);
    body.setPosition(c.x, c.y + 7.f * k);
    body.setFillColor(shirt_);
    body.setOutlineThickness(1.5f * k);
    body.setOutlineColor(outline);
    target.draw(body);

    sf::RectangleShape stripe({24.f * k, 4.f * k});
    stripe.setOrigin(12.f * k, 2.f * k);
    stripe.setPosition(c.x, c.y + 8.f * k);
    stripe.setFillColor(cfg::kDorado);
    target.draw(stripe);

    // cabeza
    sf::CircleShape head(10.f * k);
    head.setOrigin(10.f * k, 10.f * k);
    head.setPosition(c.x, c.y - 8.f * k);
    head.setFillColor(sf::Color(255, 220, 185));
    head.setOutlineThickness(1.5f * k);
    head.setOutlineColor(outline);
    target.draw(head);

    // cabello
    sf::RectangleShape hair({20.f * k, 6.f * k});
    hair.setOrigin(10.f * k, 3.f * k);
    hair.setPosition(c.x, c.y - 15.f * k);
    hair.setFillColor(sf::Color(55, 35, 25));
    target.draw(hair);

    // ojos (no se ven cuando mira hacia arriba)
    if (facing_ != Direction::Up) {
        const sf::Vector2f perp(static_cast<float>(-f.y), static_cast<float>(f.x));
        sf::CircleShape eye(1.8f * k);
        eye.setOrigin(1.8f * k, 1.8f * k);
        eye.setFillColor(outline);
        for (float s : {-1.f, 1.f}) {
            eye.setPosition(c.x + static_cast<float>(f.x) * 3.f * k + perp.x * 4.f * k * s,
                            c.y - 8.f * k + static_cast<float>(f.y) * 3.f * k + perp.y * 4.f * k * s);
            target.draw(eye);
        }
    }

    // escudo (parpadea cuando está por acabarse)
    if (shieldTime_ > 0.f && (shieldTime_ > 1.f || static_cast<int>(animTime_ * 10.f) % 2 == 0)) {
        const float pulse = 160.f + 80.f * std::sin(animTime_ * 10.f);
        sf::CircleShape ring(23.f * k);
        ring.setOrigin(23.f * k, 23.f * k);
        ring.setPosition(c);
        ring.setFillColor(sf::Color(232, 183, 55, 40));
        ring.setOutlineThickness(2.5f * k);
        ring.setOutlineColor(sf::Color(232, 183, 55, static_cast<sf::Uint8>(pulse)));
        target.draw(ring);
    }
}

}  // namespace bm

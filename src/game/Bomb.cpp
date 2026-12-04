#include "game/Bomb.hpp"
#include <algorithm>
#include <cmath>
#include <SFML/Graphics.hpp>
#include "game/World.hpp"

namespace bm {

void Bomb::update(float dt, World& world) {
    fuse_ -= dt;
    age_ += dt;

    if (slide_ != Direction::None) {
        progress_ = std::min(1.f, progress_ + dt / cfg::kSlideStep);
        if (progress_ >= 1.f) {
            const Point next = tile_ + toVector(slide_);
            if (world.canBombEnter(next, this)) {
                stepTo(next);
            } else {
                slide_ = Direction::None;  // chocó con muro, bloque, bomba o jugador
                homingTimer_ = cfg::kHomingInterval;
            }
        }
        return;
    }

    progress_ = std::min(1.f, progress_ + dt / cfg::kHomingStep);
    if (!opts_.homing || age_ < cfg::kHomingWarmup || progress_ < 1.f) return;

    homingTimer_ -= dt;
    if (homingTimer_ <= 0.f) {
        homingTimer_ = cfg::kHomingInterval;
        const Direction dir = world.bestHomingDir(tile_, owner_, this);
        if (dir != Direction::None) {
            lookDir_ = dir;
            stepTo(tile_ + toVector(dir));
        }
    }
}

bool Bomb::kick(Direction dir, World& world) {
    if (opts_.hazard || dir == Direction::None || isSliding()) return false;
    if (!world.canBombEnter(tile_ + toVector(dir), this)) return false;
    slide_ = dir;
    lookDir_ = dir;
    progress_ = 1.f;  // listo para dar el primer paso en el siguiente update
    world.notifyBombKicked(tile_);
    return true;
}

void Bomb::draw(sf::RenderTarget& target) const {
    const float k = static_cast<float>(cfg::kTile) / 48.f;
    const sf::Vector2f c = visualCenter();

    if (opts_.hazard) {
        const float ratio = std::clamp(fuse_ / std::max(0.05f, totalFuse_), 0.f, 1.f);
        const float dropProg = 1.f - ratio;

        // Marcador rojo pulsante sobre la casilla destino
        const float ringR = (15.f + 3.f * std::sin(age_ * 14.f)) * k;
        sf::CircleShape marker(ringR);
        marker.setOrigin(ringR, ringR);
        marker.setPosition(c);
        marker.setFillColor(sf::Color(220, 35, 50, 55));
        marker.setOutlineThickness(2.2f * k);
        marker.setOutlineColor(sf::Color(255, 75, 85, 220));
        target.draw(marker);

        // Sombra que crece al acercarse el regalo
        const float shadowR = (4.f + 11.f * dropProg) * k;
        sf::CircleShape shadow(shadowR);
        shadow.setOrigin(shadowR, shadowR);
        shadow.setScale(1.2f, 0.45f);
        shadow.setPosition(c.x, c.y + 13.f * k);
        shadow.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(60.f + 90.f * dropProg)));
        target.draw(shadow);

        // Caja de regalo roja con lazo dorado cayendo desde arriba
        const sf::Vector2f giftPos(c.x, c.y - ratio * 220.f);
        const float boxSize = 26.f * k;
        sf::RectangleShape box({boxSize, boxSize});
        box.setOrigin(boxSize * 0.5f, boxSize * 0.5f);
        box.setPosition(giftPos);
        box.setFillColor(sf::Color(200, 35, 50));
        box.setOutlineThickness(1.8f * k);
        box.setOutlineColor(sf::Color(40, 14, 18));
        target.draw(box);

        sf::RectangleShape ribbonV({5.f * k, boxSize});
        ribbonV.setOrigin(2.5f * k, boxSize * 0.5f);
        ribbonV.setPosition(giftPos);
        ribbonV.setFillColor(cfg::kDorado);
        target.draw(ribbonV);

        sf::RectangleShape ribbonH({boxSize, 5.f * k});
        ribbonH.setOrigin(boxSize * 0.5f, 2.5f * k);
        ribbonH.setPosition(giftPos);
        ribbonH.setFillColor(cfg::kDorado);
        target.draw(ribbonH);

        sf::CircleShape bow(3.5f * k);
        bow.setOrigin(3.5f * k, 3.5f * k);
        bow.setFillColor(cfg::kDorado);
        bow.setPosition(giftPos.x - 4.f * k, giftPos.y - boxSize * 0.5f - 2.f * k);
        target.draw(bow);
        bow.setPosition(giftPos.x + 4.f * k, giftPos.y - boxSize * 0.5f - 2.f * k);
        target.draw(bow);
        return;
    }

    const float pulse = 1.f + 0.08f * std::sin(age_ * 9.f);
    const float r = 15.f * k * pulse;
    const bool warning = fuse_ < 0.8f && static_cast<int>(age_ * 10.f) % 2 == 0;

    sf::Color bodyFill(25, 25, 30);
    if (opts_.clock && opts_.homing) bodyFill = sf::Color(115, 45, 145);
    else if (opts_.homing) bodyFill = sf::Color(150, 26, 52);
    else if (opts_.clock) bodyFill = sf::Color(35, 78, 175);
    if (warning) bodyFill = sf::Color(220, 45, 45);

    const sf::Color rimColor = opts_.piercing ? sf::Color(45, 225, 255) : cfg::kDorado;

    sf::CircleShape body(r);
    body.setOrigin(r, r);
    body.setPosition(c.x, c.y + 2.f * k);
    body.setFillColor(bodyFill);
    body.setOutlineThickness((opts_.piercing ? 2.6f : 2.f) * k);
    body.setOutlineColor(rimColor);
    target.draw(body);

    if (opts_.clock) {
        // Carátula de reloj con manecilla giratoria
        sf::CircleShape face(8.5f * k);
        face.setOrigin(8.5f * k, 8.5f * k);
        face.setPosition(c.x, c.y + 2.f * k);
        face.setFillColor(sf::Color(245, 248, 255));
        face.setOutlineThickness(1.5f * k);
        face.setOutlineColor(sf::Color(20, 30, 60));
        target.draw(face);

        const float ratio = 1.f - std::clamp(fuse_ / cfg::kClockFuseTime, 0.f, 1.f);
        sf::RectangleShape hand({1.8f * k, 6.f * k});
        hand.setOrigin(0.9f * k, 6.f * k);
        hand.setPosition(c.x, c.y + 2.f * k);
        hand.setRotation(ratio * 360.f);
        hand.setFillColor(sf::Color(200, 35, 50));
        target.draw(hand);
    } else {
        sf::CircleShape shine(3.5f * k);
        shine.setOrigin(3.5f * k, 3.5f * k);
        shine.setPosition(c.x - 5.f * k, c.y - 3.f * k);
        shine.setFillColor(sf::Color(255, 255, 255, 150));
        target.draw(shine);
    }

    if (opts_.homing) {
        // Ojos sabueso mirando al objetivo
        const Point lv = toVector(lookDir_);
        const sf::Vector2f dirVec(static_cast<float>(lv.x), static_cast<float>(lv.y));
        const sf::Vector2f perp(-dirVec.y, dirVec.x);
        const sf::Vector2f baseEye(c.x + dirVec.x * 4.f * k, c.y + 3.f * k + dirVec.y * 4.f * k);

        sf::CircleShape eye(2.4f * k);
        eye.setOrigin(2.4f * k, 2.4f * k);
        eye.setFillColor(sf::Color(255, 235, 95));
        eye.setOutlineThickness(1.f * k);
        eye.setOutlineColor(sf::Color(30, 10, 15));
        for (float s : {-1.f, 1.f}) {
            eye.setPosition(baseEye.x + perp.x * 4.5f * k * s, baseEye.y + perp.y * 4.5f * k * s);
            target.draw(eye);
        }

        // Antena radar parpadeante
        sf::RectangleShape mast({2.f * k, 8.f * k});
        mast.setOrigin(1.f * k, 8.f * k);
        mast.setPosition(c.x - 4.f * k, c.y - 11.f * k);
        mast.setFillColor(sf::Color(220, 220, 230));
        target.draw(mast);

        sf::CircleShape beacon(3.f * k);
        beacon.setOrigin(3.f * k, 3.f * k);
        beacon.setPosition(c.x - 4.f * k, c.y - 19.f * k);
        beacon.setFillColor(static_cast<int>(age_ * 12.f) % 2 == 0 ? sf::Color(255, 80, 110) : cfg::kDorado);
        target.draw(beacon);
    }

    // Mecha y chispa
    sf::RectangleShape wick({3.f * k, 9.f * k});
    wick.setOrigin(1.5f * k, 9.f * k);
    wick.setPosition(c.x + 6.f * k, c.y - 11.f * k);
    wick.setRotation(25.f);
    wick.setFillColor(sf::Color(150, 110, 60));
    target.draw(wick);

    const float flicker = 3.f + std::sin(age_ * 30.f);
    sf::CircleShape spark(flicker * k);
    spark.setOrigin(flicker * k, flicker * k);
    spark.setPosition(c.x + 9.f * k, c.y - 19.f * k);
    if (opts_.piercing) {
        spark.setFillColor(static_cast<int>(age_ * 20.f) % 2 == 0 ? sf::Color(130, 245, 255)
                                                                  : sf::Color(40, 175, 255));
    } else {
        spark.setFillColor(static_cast<int>(age_ * 20.f) % 2 == 0 ? sf::Color(255, 210, 60)
                                                                  : sf::Color(255, 120, 30));
    }
    target.draw(spark);
}

}  // namespace bm

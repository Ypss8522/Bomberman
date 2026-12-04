#include "game/Player.hpp"
#include <algorithm>
#include <cmath>
#include <SFML/Graphics.hpp>
#include "game/Bomb.hpp"
#include "game/World.hpp"

namespace bm {

Player::Player(int id, std::string name, Point spawn, sf::Color shirt)
    : Entity(spawn), id_(id), name_(std::move(name)), shirt_(shirt) {}

void Player::applyLoadout(const PlayerLoadout& loadout) {
    coins_ = loadout.coins;
}

void Player::update(float dt, World& world) {
    if (!alive_) return;

    animTime_ += dt;
    shieldTime_ = std::max(0.f, shieldTime_ - dt);
    pickupFlash_ = std::max(0.f, pickupFlash_ - dt);

    // progress_ hace de "enfriamiento": no se puede dar otro paso hasta llegar a la casilla.
    progress_ = std::min(1.f, progress_ + dt * stats_.speed);
    if (progress_ < 1.f) return;

    if (desired_ == Direction::None) {
        if (world.isIceFloor() && slideDir_ != Direction::None) {
            const Point next = tile_ + toVector(slideDir_);
            slideDir_ = Direction::None;
            if (!world.bombAt(next) && world.canWalkFor(next, *this)) stepTo(next);
        }
        return;
    }

    facing_ = desired_;
    const Point next = tile_ + toVector(desired_);

    if (Bomb* bomb = world.bombAt(next)) {
        if (canKick_) bomb->kick(desired_, world);  // ¡empujar la bomba solo si tienes Patada!
        slideDir_ = Direction::None;
        return;
    }
    if (world.canWalkFor(next, *this)) {
        slideDir_ = desired_;
        stepTo(next);
    } else {
        slideDir_ = Direction::None;
    }
}

void Player::draw(sf::RenderTarget& target) const {
    if (alive_) drawAt(target, visualCenter());
}

void Player::drawAt(sf::RenderTarget& target, sf::Vector2f c, float scale) const {
    const float pop =
        (pickupFlash_ > 0.f) ? (1.f + 0.12f * std::sin((1.f - pickupFlash_ / 0.6f) * 3.14159f)) : 1.f;
    const float k = scale * 1.18f * pop * static_cast<float>(cfg::kTile) / 48.f;
    const bool moving = progress_ < 1.f;
    const float stride = moving ? std::sin(animTime_ * 14.f) : 0.f;
    const float bob = moving ? std::abs(stride) * 1.8f * k : std::sin(animTime_ * 3.f) * 0.6f * k;
    c.y -= bob;

    const sf::Color outline(22, 14, 18);
    const sf::Color woodSkin(250, 214, 178);
    const sf::Color whiteFur(246, 244, 240);
    const sf::Color jacketShade = cfg::shade(shirt_, 0.78f);
    const sf::Color plumeColor(static_cast<sf::Uint8>(std::min(255, shirt_.r + 48)),
                               static_cast<sf::Uint8>(std::min(255, shirt_.g + 48)),
                               static_cast<sf::Uint8>(std::min(255, shirt_.b + 48)));
    const Point f = toVector(facing_);
    const float fx = static_cast<float>(f.x);
    const float fy = static_cast<float>(f.y);

    // Aura espectral cuando tiene Capa Fantasma
    if (ghostStep_) {
        const float wave = 23.f + 2.2f * std::sin(animTime_ * 6.f);
        sf::CircleShape aura(wave * k);
        aura.setOrigin(wave * k, wave * k);
        aura.setPosition(c);
        aura.setFillColor(sf::Color(70, 235, 195, 36));
        aura.setOutlineThickness(2.f * k);
        aura.setOutlineColor(sf::Color(90, 245, 210, 155));
        target.draw(aura);
    }

    // Destello expansivo al recoger un poder
    if (pickupFlash_ > 0.f) {
        const float t = std::clamp(pickupFlash_ / 0.6f, 0.f, 1.f);
        const float rad = (20.f + (1.f - t) * 22.f) * k;
        sf::CircleShape ring(rad);
        ring.setOrigin(rad, rad);
        ring.setPosition(c);
        ring.setFillColor(
            sf::Color(pickupColor_.r, pickupColor_.g, pickupColor_.b, static_cast<sf::Uint8>(70.f * t)));
        ring.setOutlineThickness(2.4f * k);
        ring.setOutlineColor(
            sf::Color(pickupColor_.r, pickupColor_.g, pickupColor_.b, static_cast<sf::Uint8>(230.f * t)));
        target.draw(ring);
    }

    // 1. Sombra
    sf::CircleShape shadow(15.f * k);
    shadow.setOrigin(15.f * k, 15.f * k);
    shadow.setScale(1.1f, 0.42f);
    shadow.setPosition(c.x, c.y + 20.f * k + bob * 0.5f);
    shadow.setFillColor(sf::Color(0, 0, 0, 85));
    target.draw(shadow);

    // 2. Botas negras con ribete dorado + 3. Pantalón blanco con franja de shirt_
    for (int side : {-1, 1}) {
        const float footLift = (side < 0 ? stride : -stride) * 2.4f * k;
        const float lx = c.x + static_cast<float>(side) * 6.2f * k;
        const float ly = c.y + 11.5f * k + footLift;

        sf::RectangleShape pants({7.5f * k, 5.f * k});
        pants.setOrigin(3.75f * k, 0.f);
        pants.setPosition(lx, ly);
        pants.setFillColor(whiteFur);
        pants.setOutlineThickness(1.1f * k);
        pants.setOutlineColor(outline);
        target.draw(pants);

        sf::RectangleShape pantStripe({1.8f * k, 4.6f * k});
        pantStripe.setOrigin(0.9f * k, 0.f);
        pantStripe.setPosition(lx + static_cast<float>(side) * 2.f * k, ly + 0.2f * k);
        pantStripe.setFillColor(shirt_);
        target.draw(pantStripe);

        sf::RectangleShape boot({8.5f * k, 4.8f * k});
        boot.setOrigin(4.25f * k, 0.f);
        boot.setPosition(lx, ly + 4.4f * k);
        boot.setFillColor(sf::Color(24, 24, 30));
        boot.setOutlineThickness(1.2f * k);
        boot.setOutlineColor(outline);
        target.draw(boot);

        sf::RectangleShape trim({8.5f * k, 1.5f * k});
        trim.setOrigin(4.25f * k, 0.f);
        trim.setPosition(lx, ly + 4.4f * k);
        trim.setFillColor(cfg::kDorado);
        target.draw(trim);
    }

    // 4. Brazos: manga shirt_, puño blanco y guante blanco balanceándose
    for (int side : {-1, 1}) {
        const float armSwing = (side < 0 ? -stride : stride) * 2.5f * k;
        const float ax = c.x + static_cast<float>(side) * 14.5f * k;
        const float ay = c.y + 5.f * k + armSwing;

        sf::RectangleShape sleeve({5.8f * k, 9.5f * k});
        sleeve.setOrigin(2.9f * k, 4.75f * k);
        sleeve.setPosition(ax, ay - 0.5f * k);
        sleeve.setFillColor(jacketShade);
        sleeve.setOutlineThickness(1.2f * k);
        sleeve.setOutlineColor(outline);
        target.draw(sleeve);

        sf::RectangleShape cuff({6.2f * k, 2.6f * k});
        cuff.setOrigin(3.1f * k, 1.3f * k);
        cuff.setPosition(ax, ay + 4.2f * k);
        cuff.setFillColor(whiteFur);
        cuff.setOutlineThickness(0.9f * k);
        cuff.setOutlineColor(outline);
        target.draw(cuff);

        sf::CircleShape glove(2.8f * k);
        glove.setOrigin(2.8f * k, 2.8f * k);
        glove.setPosition(ax, ay + 7.f * k);
        glove.setFillColor(whiteFur);
        glove.setOutlineThickness(1.f * k);
        glove.setOutlineColor(outline);
        target.draw(glove);
    }

    // 5. Casaca militar shirt_ (26x18 k), hombreras doradas con 3 flecos, cinturón y botones
    sf::RectangleShape jacket({26.f * k, 18.f * k});
    jacket.setOrigin(13.f * k, 9.f * k);
    jacket.setPosition(c.x, c.y + 5.f * k);
    jacket.setFillColor(shirt_);
    jacket.setOutlineThickness(1.5f * k);
    jacket.setOutlineColor(outline);
    target.draw(jacket);

    for (float sx : {-1.f, 1.f}) {
        const float ex = c.x + sx * 12.f * k;
        const float ey = c.y - 2.5f * k;
        sf::RectangleShape epaulette({8.f * k, 4.f * k});
        epaulette.setOrigin(4.f * k, 2.f * k);
        epaulette.setPosition(ex, ey);
        epaulette.setFillColor(cfg::kDorado);
        epaulette.setOutlineThickness(1.f * k);
        epaulette.setOutlineColor(outline);
        target.draw(epaulette);

        for (int fi = -1; fi <= 1; ++fi) {
            sf::RectangleShape fringe({1.6f * k, 3.2f * k});
            fringe.setOrigin(0.8f * k, 0.f);
            fringe.setPosition(ex + static_cast<float>(fi) * 2.4f * k, ey + 2.f * k);
            fringe.setFillColor(cfg::kDorado);
            target.draw(fringe);
        }
    }

    sf::RectangleShape belt({26.f * k, 3.6f * k});
    belt.setOrigin(13.f * k, 1.8f * k);
    belt.setPosition(c.x, c.y + 10.5f * k);
    belt.setFillColor(whiteFur);
    belt.setOutlineThickness(1.f * k);
    belt.setOutlineColor(outline);
    target.draw(belt);

    if (facing_ != Direction::Up) {
        sf::RectangleShape buckle({5.2f * k, 4.2f * k});
        buckle.setOrigin(2.6f * k, 2.1f * k);
        buckle.setPosition(c.x, c.y + 10.5f * k);
        buckle.setFillColor(cfg::kDorado);
        buckle.setOutlineThickness(0.9f * k);
        buckle.setOutlineColor(outline);
        target.draw(buckle);

        for (int bi = 0; bi < 3; ++bi) {
            sf::CircleShape btn(1.5f * k);
            btn.setOrigin(1.5f * k, 1.5f * k);
            btn.setPosition(c.x, c.y - 0.5f * k + static_cast<float>(bi) * 3.6f * k);
            btn.setFillColor(cfg::kDorado);
            btn.setOutlineThickness(0.6f * k);
            btn.setOutlineColor(outline);
            target.draw(btn);
        }
    }

    // 6. Cabeza "de madera" rectangular 20x19 k
    const sf::Vector2f headCenter(c.x, c.y - 10.5f * k);
    sf::RectangleShape head({20.f * k, 19.f * k});
    head.setOrigin(10.f * k, 9.5f * k);
    head.setPosition(headCenter);
    head.setFillColor(woodSkin);
    head.setOutlineThickness(1.5f * k);
    head.setOutlineColor(outline);
    target.draw(head);

    if (facing_ != Direction::Up) {
        const float lookX = fx * 2.2f * k;
        const float lookY = fy * 1.1f * k;

        // Mejillas rosadas
        sf::CircleShape cheek(2.2f * k);
        cheek.setOrigin(2.2f * k, 2.2f * k);
        cheek.setFillColor(sf::Color(242, 132, 138, 170));
        cheek.setPosition(headCenter.x + lookX - 6.6f * k, headCenter.y + 0.5f * k + lookY);
        target.draw(cheek);
        cheek.setPosition(headCenter.x + lookX + 6.6f * k, headCenter.y + 0.5f * k + lookY);
        target.draw(cheek);

        // Ojos negros con brillo y cejas blancas
        for (float sx : {-1.f, 1.f}) {
            const float ex = headCenter.x + lookX + sx * 4.2f * k;
            const float ey = headCenter.y - 3.6f * k + lookY;

            sf::CircleShape eye(2.2f * k);
            eye.setOrigin(2.2f * k, 2.2f * k);
            eye.setPosition(ex, ey);
            eye.setFillColor(outline);
            target.draw(eye);

            sf::CircleShape glint(0.8f * k);
            glint.setOrigin(0.8f * k, 0.8f * k);
            glint.setPosition(ex - 0.6f * k, ey - 0.7f * k);
            glint.setFillColor(sf::Color::White);
            target.draw(glint);

            sf::RectangleShape brow({4.8f * k, 1.7f * k});
            brow.setOrigin(2.4f * k, 0.85f * k);
            brow.setPosition(ex, ey - 3.2f * k);
            brow.setFillColor(whiteFur);
            brow.setOutlineThickness(0.6f * k);
            brow.setOutlineColor(outline);
            target.draw(brow);
        }

        // Barba blanca a los lados y abajo
        sf::RectangleShape sideBeard({3.2f * k, 11.f * k});
        sideBeard.setOrigin(1.6f * k, 5.5f * k);
        sideBeard.setFillColor(whiteFur);
        sideBeard.setOutlineThickness(0.8f * k);
        sideBeard.setOutlineColor(outline);
        sideBeard.setPosition(headCenter.x - 9.f * k, headCenter.y + 4.f * k);
        target.draw(sideBeard);
        sideBeard.setPosition(headCenter.x + 9.f * k, headCenter.y + 4.f * k);
        target.draw(sideBeard);

        const float jawDrop = (moving && static_cast<int>(animTime_ * 9.f) % 2 == 0) ? 2.f * k : 0.f;

        sf::RectangleShape chinBeard({12.f * k, 4.2f * k});
        chinBeard.setOrigin(6.f * k, 2.1f * k);
        chinBeard.setPosition(headCenter.x + lookX * 0.5f, headCenter.y + 10.2f * k + jawDrop);
        chinBeard.setFillColor(whiteFur);
        chinBeard.setOutlineThickness(0.9f * k);
        chinBeard.setOutlineColor(outline);
        target.draw(chinBeard);

        // Boca oscura + mandíbula cuadrada 14x5 k que se abre al caminar
        sf::RectangleShape mouthGap({13.f * k, (2.2f * k) + jawDrop});
        mouthGap.setOrigin(6.5f * k, 1.f * k);
        mouthGap.setPosition(headCenter.x + lookX * 0.5f, headCenter.y + 3.5f * k);
        mouthGap.setFillColor(sf::Color(35, 20, 22));
        target.draw(mouthGap);

        sf::RectangleShape jaw({14.f * k, 5.f * k});
        jaw.setOrigin(7.f * k, 2.5f * k);
        jaw.setPosition(headCenter.x + lookX * 0.5f, headCenter.y + 6.8f * k + jawDrop);
        jaw.setFillColor(woodSkin);
        jaw.setOutlineThickness(1.1f * k);
        jaw.setOutlineColor(outline);
        target.draw(jaw);

        // Bigote blanco grande (dos elipses)
        for (float sx : {-1.f, 1.f}) {
            sf::CircleShape stache(3.6f * k);
            stache.setOrigin(3.6f * k, 3.6f * k);
            stache.setScale(1.45f, 0.65f);
            stache.setRotation(sx * 14.f);
            stache.setPosition(headCenter.x + lookX * 0.7f + sx * 4.2f * k, headCenter.y + 1.5f * k + lookY);
            stache.setFillColor(whiteFur);
            stache.setOutlineThickness(0.9f * k);
            stache.setOutlineColor(outline);
            target.draw(stache);
        }
    } else {
        // Nuca con pelo blanco cuando mira hacia arriba
        sf::RectangleShape backHair({19.f * k, 12.f * k});
        backHair.setOrigin(9.5f * k, 6.f * k);
        backHair.setPosition(headCenter.x, headCenter.y + 2.f * k);
        backHair.setFillColor(whiteFur);
        backHair.setOutlineThickness(1.f * k);
        backHair.setOutlineColor(outline);
        target.draw(backHair);
    }

    // 9. Chacó alto: cilindro negro 20x18 k, banda dorada, insignia circular dorada y pluma
    const sf::Vector2f shakoCenter(headCenter.x, headCenter.y - 16.5f * k);
    sf::RectangleShape shako({20.f * k, 18.f * k});
    shako.setOrigin(10.f * k, 9.f * k);
    shako.setPosition(shakoCenter);
    shako.setFillColor(sf::Color(22, 22, 28));
    shako.setOutlineThickness(1.4f * k);
    shako.setOutlineColor(outline);
    target.draw(shako);

    sf::RectangleShape goldBand({20.f * k, 3.4f * k});
    goldBand.setOrigin(10.f * k, 1.7f * k);
    goldBand.setPosition(shakoCenter.x, shakoCenter.y + 6.8f * k);
    goldBand.setFillColor(cfg::kDorado);
    goldBand.setOutlineThickness(0.9f * k);
    goldBand.setOutlineColor(outline);
    target.draw(goldBand);

    if (facing_ != Direction::Up) {
        sf::CircleShape badge(3.2f * k);
        badge.setOrigin(3.2f * k, 3.2f * k);
        badge.setPosition(shakoCenter.x + fx * 2.f * k, shakoCenter.y - 0.5f * k);
        badge.setFillColor(cfg::kDorado);
        badge.setOutlineThickness(0.9f * k);
        badge.setOutlineColor(outline);
        target.draw(badge);
    }

    sf::CircleShape plume(4.2f * k);
    plume.setOrigin(4.2f * k, 4.2f * k);
    plume.setScale(0.9f, 1.25f);
    plume.setPosition(shakoCenter.x, shakoCenter.y - 11.5f * k);
    plume.setFillColor(plumeColor);
    plume.setOutlineThickness(1.f * k);
    plume.setOutlineColor(outline);
    target.draw(plume);

    // Escudo UNSA pulsante con destellos orbitales
    if (shieldTime_ > 0.f && (shieldTime_ > 1.f || static_cast<int>(animTime_ * 10.f) % 2 == 0)) {
        const float pulse = 160.f + 80.f * std::sin(animTime_ * 10.f);
        const float sr = 27.f * k;
        sf::CircleShape ring(sr);
        ring.setOrigin(sr, sr);
        ring.setPosition(c);
        ring.setFillColor(sf::Color(232, 183, 55, 42));
        ring.setOutlineThickness(2.6f * k);
        ring.setOutlineColor(sf::Color(232, 183, 55, static_cast<sf::Uint8>(pulse)));
        target.draw(ring);

        for (float a : {0.f, 3.14159f}) {
            const float ang = animTime_ * 4.f + a;
            sf::CircleShape orb(2.8f * k);
            orb.setOrigin(2.8f * k, 2.8f * k);
            orb.setPosition(c.x + std::cos(ang) * sr, c.y + std::sin(ang) * sr);
            orb.setFillColor(cfg::kBlanco);
            target.draw(orb);
        }
    }
}

}  // namespace bm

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
    if (desired_ == Direction::None || progress_ < 1.f) return;

    facing_ = desired_;
    const Point next = tile_ + toVector(desired_);

    if (Bomb* bomb = world.bombAt(next)) {
        if (canKick_) bomb->kick(desired_, world);  // ¡empujar la bomba solo si tienes Patada!
        return;
    }
    if (world.canWalkFor(next, *this)) stepTo(next);
}

void Player::draw(sf::RenderTarget& target) const {
    if (alive_) drawAt(target, visualCenter());
}

void Player::drawAt(sf::RenderTarget& target, sf::Vector2f c, float scale) const {
    // Escala ampliada (1.18x) para que los personajes luzcan más anchos y detallados en el tablero.
    const float pop =
        (pickupFlash_ > 0.f) ? (1.f + 0.12f * std::sin((1.f - pickupFlash_ / 0.6f) * 3.14159f)) : 1.f;
    const float k = scale * 1.18f * pop * static_cast<float>(cfg::kTile) / 48.f;
    const bool moving = progress_ < 1.f;
    const float stride = moving ? std::sin(animTime_ * 14.f) : 0.f;
    const float bob = moving ? std::abs(stride) * 1.8f * k : std::sin(animTime_ * 3.f) * 0.6f * k;
    c.y -= bob;

    const sf::Color outline(26, 16, 22);
    const sf::Color skin(255, 218, 182);
    const sf::Color skinShade(235, 186, 148);
    const sf::Color sleeveColor = (id_ == 0) ? cfg::shade(shirt_, 0.78f) : sf::Color(200, 206, 220);
    const sf::Color pantsColor(36, 40, 58);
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

    // Sombra en el piso
    sf::CircleShape shadow(16.f * k);
    shadow.setOrigin(16.f * k, 16.f * k);
    shadow.setScale(1.1f, 0.42f);
    shadow.setPosition(c.x, c.y + 19.5f * k + bob * 0.5f);
    shadow.setFillColor(sf::Color(0, 0, 0, 80));
    target.draw(shadow);

    auto drawBackpack = [&]() {
        const float bx = c.x - fx * 9.5f * k;
        const float by = c.y + 5.5f * k - fy * 6.f * k;
        sf::RectangleShape pack({16.f * k, 17.f * k});
        pack.setOrigin(8.f * k, 8.5f * k);
        pack.setPosition(bx, by);
        pack.setFillColor(cfg::kDorado);
        pack.setOutlineThickness(1.5f * k);
        pack.setOutlineColor(outline);
        target.draw(pack);

        sf::RectangleShape flap({16.f * k, 5.5f * k});
        flap.setOrigin(8.f * k, 2.75f * k);
        flap.setPosition(bx, by - 5.f * k);
        flap.setFillColor(sf::Color(196, 146, 35));
        flap.setOutlineThickness(1.2f * k);
        flap.setOutlineColor(outline);
        target.draw(flap);

        sf::RectangleShape buckle({4.f * k, 3.5f * k});
        buckle.setOrigin(2.f * k, 1.75f * k);
        buckle.setPosition(bx, by - 1.5f * k);
        buckle.setFillColor(cfg::kBlanco);
        target.draw(buckle);
    };

    // Si mira hacia abajo o de lado, la mochila va detrás del torso
    if (facing_ != Direction::Up) drawBackpack();

    // Piernas + zapatillas con suela blanca
    for (int side : {-1, 1}) {
        const float footLift = (side < 0 ? stride : -stride) * 2.5f * k;
        const float lx = c.x + static_cast<float>(side) * 6.5f * k;
        const float ly = c.y + 12.f * k + footLift;

        sf::RectangleShape leg({7.5f * k, 6.f * k});
        leg.setOrigin(3.75f * k, 0.f);
        leg.setPosition(lx, ly);
        leg.setFillColor(pantsColor);
        leg.setOutlineThickness(1.2f * k);
        leg.setOutlineColor(outline);
        target.draw(leg);

        sf::RectangleShape shoe({9.f * k, 4.2f * k});
        shoe.setOrigin(4.5f * k, 0.f);
        shoe.setPosition(lx, ly + 4.5f * k);
        shoe.setFillColor(id_ == 0 ? cfg::kGuindaOscuro : sf::Color(52, 62, 86));
        shoe.setOutlineThickness(1.2f * k);
        shoe.setOutlineColor(outline);
        target.draw(shoe);

        sf::RectangleShape sole({9.f * k, 1.6f * k});
        sole.setOrigin(4.5f * k, 0.f);
        sole.setPosition(lx, ly + 7.4f * k);
        sole.setFillColor(cfg::kBlanco);
        target.draw(sole);
    }

    // Brazos y manos animadas
    for (int side : {-1, 1}) {
        const float armSwing = (side < 0 ? -stride : stride) * 2.5f * k;
        const float ax = c.x + static_cast<float>(side) * 14.f * k;
        const float ay = c.y + 5.5f * k + armSwing;

        sf::RectangleShape arm({5.8f * k, 11.5f * k});
        arm.setOrigin(2.9f * k, 5.75f * k);
        arm.setPosition(ax, ay);
        arm.setFillColor(sleeveColor);
        arm.setOutlineThickness(1.3f * k);
        arm.setOutlineColor(outline);
        target.draw(arm);

        sf::CircleShape hand(2.8f * k);
        hand.setOrigin(2.8f * k, 2.8f * k);
        hand.setPosition(ax, ay + 6.f * k);
        hand.setFillColor(skin);
        hand.setOutlineThickness(1.1f * k);
        hand.setOutlineColor(outline);
        target.draw(hand);
    }

    // Torso / Casaca universitaria UNSA más amplia
    sf::RectangleShape body({26.f * k, 18.f * k});
    body.setOrigin(13.f * k, 9.f * k);
    body.setPosition(c.x, c.y + 5.5f * k);
    body.setFillColor(shirt_);
    body.setOutlineThickness(1.6f * k);
    body.setOutlineColor(outline);
    target.draw(body);

    // Sombreado inferior de la casaca + franja dorada
    sf::RectangleShape shadeBand({25.f * k, 4.f * k});
    shadeBand.setOrigin(12.5f * k, 2.f * k);
    shadeBand.setPosition(c.x, c.y + 12.f * k);
    shadeBand.setFillColor(cfg::shade(shirt_, 0.80f));
    target.draw(shadeBand);

    sf::RectangleShape stripe({25.f * k, 3.8f * k});
    stripe.setOrigin(12.5f * k, 1.9f * k);
    stripe.setPosition(c.x, c.y + 7.2f * k);
    stripe.setFillColor(cfg::kDorado);
    target.draw(stripe);

    if (facing_ != Direction::Up) {
        // Cuello, cierre e insignia UNSA
        sf::RectangleShape collar({10.f * k, 3.2f * k});
        collar.setOrigin(5.f * k, 1.6f * k);
        collar.setPosition(c.x, c.y - 2.f * k);
        collar.setFillColor(cfg::kBlanco);
        target.draw(collar);

        sf::RectangleShape zipper({1.6f * k, 14.f * k});
        zipper.setOrigin(0.8f * k, 7.f * k);
        zipper.setPosition(c.x, c.y + 6.5f * k);
        zipper.setFillColor(sf::Color(225, 220, 215, 190));
        target.draw(zipper);

        sf::CircleShape crest(2.4f * k);
        crest.setOrigin(2.4f * k, 2.4f * k);
        crest.setPosition(c.x + 6.f * k, c.y + 2.2f * k);
        crest.setFillColor(cfg::kGuinda);
        crest.setOutlineThickness(0.9f * k);
        crest.setOutlineColor(cfg::kDorado);
        target.draw(crest);

        // Tirantes de la mochila en los hombros
        sf::RectangleShape strap({2.4f * k, 12.f * k});
        strap.setOrigin(1.2f * k, 6.f * k);
        strap.setFillColor(sf::Color(196, 146, 35));
        strap.setPosition(c.x - 8.5f * k, c.y + 4.f * k);
        target.draw(strap);
        strap.setPosition(c.x + 8.5f * k, c.y + 4.f * k);
        target.draw(strap);
    }

    // Si mira hacia arriba, la mochila queda al frente (sobre su espalda)
    if (facing_ == Direction::Up) drawBackpack();

    // Orejas laterales
    for (float sx : {-1.f, 1.f}) {
        sf::CircleShape ear(3.2f * k);
        ear.setOrigin(3.2f * k, 3.2f * k);
        ear.setPosition(c.x + sx * 11.f * k, c.y - 9.f * k);
        ear.setFillColor(skinShade);
        ear.setOutlineThickness(1.2f * k);
        ear.setOutlineColor(outline);
        target.draw(ear);
    }

    // Cabeza más amplia
    sf::CircleShape head(11.5f * k);
    head.setOrigin(11.5f * k, 11.5f * k);
    head.setPosition(c.x, c.y - 9.5f * k);
    head.setFillColor(skin);
    head.setOutlineThickness(1.6f * k);
    head.setOutlineColor(outline);
    target.draw(head);

    // Cabello base
    const sf::Color hairColor = (id_ == 0) ? sf::Color(55, 34, 24) : sf::Color(30, 35, 52);
    sf::RectangleShape hair({22.f * k, 6.5f * k});
    hair.setOrigin(11.f * k, 3.25f * k);
    hair.setPosition(c.x, c.y - 17.5f * k);
    hair.setFillColor(hairColor);
    hair.setOutlineThickness(1.2f * k);
    hair.setOutlineColor(outline);
    target.draw(hair);

    // Detalles faciales cuando no da la espalda
    if (facing_ != Direction::Up) {
        const float lookX = fx * 2.6f * k;
        const float lookY = fy * 1.4f * k;

        // Mejillas suaves
        sf::CircleShape blush(2.f * k);
        blush.setOrigin(2.f * k, 2.f * k);
        blush.setFillColor(sf::Color(245, 130, 125, 115));
        blush.setPosition(c.x + lookX - 6.2f * k, c.y - 6.f * k + lookY);
        target.draw(blush);
        blush.setPosition(c.x + lookX + 6.2f * k, c.y - 6.f * k + lookY);
        target.draw(blush);

        // Ojos detallados (esclerótica, pupila, brillo y cejas)
        for (float sx : {-1.f, 1.f}) {
            const float ex = c.x + lookX + sx * 4.2f * k;
            const float ey = c.y - 9.2f * k + lookY;

            sf::CircleShape sclera(2.6f * k);
            sclera.setOrigin(2.6f * k, 2.6f * k);
            sclera.setPosition(ex, ey);
            sclera.setFillColor(sf::Color::White);
            target.draw(sclera);

            sf::CircleShape pupil(1.5f * k);
            pupil.setOrigin(1.5f * k, 1.5f * k);
            pupil.setPosition(ex + fx * 0.5f * k, ey + fy * 0.4f * k);
            pupil.setFillColor(outline);
            target.draw(pupil);

            sf::CircleShape glint(0.65f * k);
            glint.setOrigin(0.65f * k, 0.65f * k);
            glint.setPosition(ex - 0.6f * k, ey - 0.7f * k);
            glint.setFillColor(sf::Color::White);
            target.draw(glint);

            sf::RectangleShape brow({4.2f * k, 1.2f * k});
            brow.setOrigin(2.1f * k, 0.6f * k);
            brow.setPosition(ex, ey - 3.6f * k);
            brow.setFillColor(hairColor);
            target.draw(brow);
        }
    }

    // Accesorio distintivo en la cabeza
    if (id_ == 0) {
        // Gorra universitaria guinda y dorada para Alumno 1
        sf::RectangleShape cap({22.f * k, 6.f * k});
        cap.setOrigin(11.f * k, 3.f * k);
        cap.setPosition(c.x, c.y - 19.5f * k);
        cap.setFillColor(cfg::kGuinda);
        cap.setOutlineThickness(1.3f * k);
        cap.setOutlineColor(outline);
        target.draw(cap);

        sf::RectangleShape visor({16.f * k, 3.2f * k});
        visor.setOrigin(8.f * k, 1.6f * k);
        visor.setPosition(c.x + fx * 5.f * k, c.y - 16.f * k + fy * 1.8f * k);
        visor.setFillColor(cfg::kDorado);
        visor.setOutlineThickness(1.1f * k);
        visor.setOutlineColor(outline);
        target.draw(visor);
    } else {
        // Visor tecnológico cian-dorado para Alumno 2 / IA UNSA
        if (facing_ != Direction::Up) {
            sf::RectangleShape visor({19.f * k, 4.8f * k});
            visor.setOrigin(9.5f * k, 2.4f * k);
            visor.setPosition(c.x + fx * 2.2f * k, c.y - 9.4f * k + fy * 1.2f * k);
            visor.setFillColor(sf::Color(50, 215, 250, 155));
            visor.setOutlineThickness(1.3f * k);
            visor.setOutlineColor(cfg::kDorado);
            target.draw(visor);
        } else {
            sf::RectangleShape band({22.f * k, 3.2f * k});
            band.setOrigin(11.f * k, 1.6f * k);
            band.setPosition(c.x, c.y - 12.f * k);
            band.setFillColor(cfg::kDorado);
            target.draw(band);
        }
    }

    // Escudo UNSA pulsante con destellos orbitales
    if (shieldTime_ > 0.f && (shieldTime_ > 1.f || static_cast<int>(animTime_ * 10.f) % 2 == 0)) {
        const float pulse = 160.f + 80.f * std::sin(animTime_ * 10.f);
        const float sr = 25.f * k;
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

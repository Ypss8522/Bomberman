#include "game/PowerUp.hpp"
#include <cmath>
#include <vector>
#include <SFML/Graphics.hpp>
#include "core/Exceptions.hpp"
#include "core/Random.hpp"
#include "game/Player.hpp"

namespace bm {

namespace {

class RangeUpEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.increaseRange(); }
    std::string name() const override { return "Alcance +1"; }
    sf::Color color() const override { return sf::Color(230, 90, 30); }
    PowerUpIcon icon() const override { return PowerUpIcon::Cross; }
};

class SpeedUpEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.increaseSpeed(); }
    std::string name() const override { return "Velocidad +"; }
    sf::Color color() const override { return sf::Color(40, 160, 220); }
    PowerUpIcon icon() const override { return PowerUpIcon::Arrow; }
};

class ExtraBombEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.increaseBombs(); }
    std::string name() const override { return "Bomba extra"; }
    sf::Color color() const override { return sf::Color(130, 80, 200); }
    PowerUpIcon icon() const override { return PowerUpIcon::Bomb; }
};

class ShieldEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.grantShield(cfg::kShieldTime); }
    std::string name() const override { return "Escudo UNSA"; }
    sf::Color color() const override { return sf::Color(214, 168, 40); }
    PowerUpIcon icon() const override { return PowerUpIcon::Ring; }
};

class KickEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.grantKick(); }
    std::string name() const override { return "Patada"; }
    sf::Color color() const override { return sf::Color(110, 200, 70); }
    PowerUpIcon icon() const override { return PowerUpIcon::Boot; }
};

class ClockBombEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.grantClockBomb(); }
    std::string name() const override { return "Bomba Reloj"; }
    sf::Color color() const override { return sf::Color(48, 105, 225); }
    PowerUpIcon icon() const override { return PowerUpIcon::Clock; }
    bool isRare() const override { return true; }
};

class HomingBombEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.grantHomingBomb(); }
    std::string name() const override { return "Bomba Sabueso"; }
    sf::Color color() const override { return sf::Color(195, 38, 68); }
    PowerUpIcon icon() const override { return PowerUpIcon::Radar; }
    bool isRare() const override { return true; }
};

class PiercingFlameEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.grantPiercingFlame(); }
    std::string name() const override { return "Fuego Perforante"; }
    sf::Color color() const override { return sf::Color(25, 185, 220); }
    PowerUpIcon icon() const override { return PowerUpIcon::Bolt; }
    bool isRare() const override { return true; }
};

class GhostStepEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override { p.grantGhostStep(); }
    std::string name() const override { return "Capa Fantasma"; }
    sf::Color color() const override { return sf::Color(40, 190, 145); }
    PowerUpIcon icon() const override { return PowerUpIcon::Ghost; }
    bool isRare() const override { return true; }
};

class DoublePowderEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override {
        p.increaseBombs();
        p.increaseRange();
    }
    std::string name() const override { return "Doble Polvora"; }
    sf::Color color() const override { return sf::Color(168, 105, 240); }
    PowerUpIcon icon() const override { return PowerUpIcon::DoubleBomb; }
    bool isRare() const override { return true; }
};

class TurboShieldEffect final : public PowerUpEffect {
public:
    void apply(Player& p) const override {
        p.increaseSpeed();
        p.grantShield(cfg::kShieldTime);
    }
    std::string name() const override { return "Botas + Escudo"; }
    sf::Color color() const override { return sf::Color(232, 183, 55); }
    PowerUpIcon icon() const override { return PowerUpIcon::TurboShield; }
    bool isRare() const override { return true; }
};

}  // namespace

std::unique_ptr<PowerUpEffect> PowerUpFactory::create(PowerUpType type) {
    switch (type) {
        case PowerUpType::Range:         return std::make_unique<RangeUpEffect>();
        case PowerUpType::Speed:         return std::make_unique<SpeedUpEffect>();
        case PowerUpType::ExtraBomb:     return std::make_unique<ExtraBombEffect>();
        case PowerUpType::Shield:        return std::make_unique<ShieldEffect>();
        case PowerUpType::Kick:          return std::make_unique<KickEffect>();
        case PowerUpType::ClockBomb:     return std::make_unique<ClockBombEffect>();
        case PowerUpType::HomingBomb:    return std::make_unique<HomingBombEffect>();
        case PowerUpType::PiercingFlame: return std::make_unique<PiercingFlameEffect>();
        case PowerUpType::GhostStep:     return std::make_unique<GhostStepEffect>();
        case PowerUpType::DoublePowder:  return std::make_unique<DoublePowderEffect>();
        case PowerUpType::TurboShield:   return std::make_unique<TurboShieldEffect>();
    }
    throw GameException("Tipo de power-up desconocido");
}

PowerUpType PowerUpFactory::randomType(const UnlockedBonuses& unlocked) {
    std::vector<PowerUpType> bonusPool;
    if (unlocked.clockBomb) bonusPool.push_back(PowerUpType::ClockBomb);
    if (unlocked.homingBomb) bonusPool.push_back(PowerUpType::HomingBomb);
    if (unlocked.piercingFlame) bonusPool.push_back(PowerUpType::PiercingFlame);
    if (unlocked.ghostStep) bonusPool.push_back(PowerUpType::GhostStep);
    if (unlocked.doublePowder) bonusPool.push_back(PowerUpType::DoublePowder);
    if (unlocked.turboShield) bonusPool.push_back(PowerUpType::TurboShield);

    // Si hay bonificadores de cartas desbloqueados, 55% de probabilidad de que caiga uno de ellos.
    if (!bonusPool.empty() && Random::instance().chance(0.55)) {
        const int idx = Random::instance().range(0, static_cast<int>(bonusPool.size()) - 1);
        return bonusPool[static_cast<std::size_t>(idx)];
    }

    const int roll = Random::instance().range(1, 100);
    if (roll <= 24) return PowerUpType::Range;
    if (roll <= 46) return PowerUpType::Speed;
    if (roll <= 70) return PowerUpType::ExtraBomb;
    if (roll <= 82) return PowerUpType::Shield;
    return PowerUpType::Kick;
}

void drawPowerUpIcon(sf::RenderTarget& target, PowerUpIcon icon, sf::Vector2f c, float k) {
    const sf::Color ink = cfg::kBlanco;
    switch (icon) {
        case PowerUpIcon::Cross: {
            sf::RectangleShape h({18.f * k, 5.f * k});
            h.setOrigin(9.f * k, 2.5f * k);
            h.setPosition(c);
            h.setFillColor(ink);
            sf::RectangleShape v({5.f * k, 18.f * k});
            v.setOrigin(2.5f * k, 9.f * k);
            v.setPosition(c);
            v.setFillColor(ink);
            target.draw(h);
            target.draw(v);
            break;
        }
        case PowerUpIcon::Arrow: {
            sf::ConvexShape a(3);
            a.setPoint(0, {-6.f * k, -8.f * k});
            a.setPoint(1, {8.f * k, 0.f});
            a.setPoint(2, {-6.f * k, 8.f * k});
            a.setPosition(c);
            a.setFillColor(ink);
            target.draw(a);
            break;
        }
        case PowerUpIcon::Bomb: {
            sf::CircleShape b(7.f * k);
            b.setOrigin(7.f * k, 7.f * k);
            b.setPosition(c);
            b.setFillColor(sf::Color(20, 20, 25));
            b.setOutlineThickness(1.5f * k);
            b.setOutlineColor(ink);
            target.draw(b);
            break;
        }
        case PowerUpIcon::Ring: {
            sf::CircleShape r(8.f * k);
            r.setOrigin(8.f * k, 8.f * k);
            r.setPosition(c);
            r.setFillColor(sf::Color::Transparent);
            r.setOutlineThickness(3.f * k);
            r.setOutlineColor(ink);
            target.draw(r);
            break;
        }
        case PowerUpIcon::Boot: {
            sf::RectangleShape shaft({5.f * k, 10.f * k});
            shaft.setOrigin(2.5f * k, 5.f * k);
            shaft.setPosition(c.x - 2.5f * k, c.y - 2.5f * k);
            shaft.setFillColor(ink);
            target.draw(shaft);

            sf::RectangleShape foot({12.f * k, 5.f * k});
            foot.setOrigin(6.f * k, 2.5f * k);
            foot.setPosition(c.x + 1.f * k, c.y + 3.f * k);
            foot.setFillColor(ink);
            target.draw(foot);

            sf::RectangleShape sole({12.f * k, 1.8f * k});
            sole.setOrigin(6.f * k, 0.9f * k);
            sole.setPosition(c.x + 1.f * k, c.y + 6.4f * k);
            sole.setFillColor(sf::Color(40, 65, 30));
            target.draw(sole);
            break;
        }
        case PowerUpIcon::Clock: {
            sf::CircleShape face(9.f * k);
            face.setOrigin(9.f * k, 9.f * k);
            face.setPosition(c);
            face.setFillColor(sf::Color(20, 40, 85));
            face.setOutlineThickness(2.f * k);
            face.setOutlineColor(ink);
            target.draw(face);

            sf::RectangleShape minHand({2.f * k, 6.f * k});
            minHand.setOrigin(1.f * k, 6.f * k);
            minHand.setPosition(c);
            minHand.setFillColor(ink);
            target.draw(minHand);

            sf::RectangleShape hrHand({5.f * k, 2.f * k});
            hrHand.setOrigin(0.f, 1.f * k);
            hrHand.setPosition(c);
            hrHand.setFillColor(cfg::kDorado);
            target.draw(hrHand);
            break;
        }
        case PowerUpIcon::Radar: {
            sf::CircleShape ring(8.f * k);
            ring.setOrigin(8.f * k, 8.f * k);
            ring.setPosition(c);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.f * k);
            ring.setOutlineColor(ink);
            target.draw(ring);

            sf::RectangleShape h({18.f * k, 1.8f * k});
            h.setOrigin(9.f * k, 0.9f * k);
            h.setPosition(c);
            h.setFillColor(ink);
            target.draw(h);

            sf::RectangleShape v({1.8f * k, 18.f * k});
            v.setOrigin(0.9f * k, 9.f * k);
            v.setPosition(c);
            v.setFillColor(ink);
            target.draw(v);

            sf::CircleShape dot(2.5f * k);
            dot.setOrigin(2.5f * k, 2.5f * k);
            dot.setPosition(c);
            dot.setFillColor(cfg::kDorado);
            target.draw(dot);
            break;
        }
        case PowerUpIcon::Bolt: {
            sf::ConvexShape bolt(6);
            bolt.setPoint(0, {2.f * k, -10.f * k});
            bolt.setPoint(1, {-6.f * k, 1.f * k});
            bolt.setPoint(2, {0.f * k, 1.f * k});
            bolt.setPoint(3, {-3.f * k, 10.f * k});
            bolt.setPoint(4, {6.f * k, -1.f * k});
            bolt.setPoint(5, {0.f * k, -1.f * k});
            bolt.setPosition(c);
            bolt.setFillColor(ink);
            target.draw(bolt);
            break;
        }
        case PowerUpIcon::Ghost: {
            sf::CircleShape dome(7.5f * k);
            dome.setOrigin(7.5f * k, 7.5f * k);
            dome.setPosition(c.x, c.y - 2.f * k);
            dome.setFillColor(ink);
            target.draw(dome);

            sf::RectangleShape skirt({15.f * k, 8.f * k});
            skirt.setOrigin(7.5f * k, 0.f);
            skirt.setPosition(c.x, c.y - 2.f * k);
            skirt.setFillColor(ink);
            target.draw(skirt);

            sf::CircleShape eye(1.6f * k);
            eye.setOrigin(1.6f * k, 1.6f * k);
            eye.setFillColor(sf::Color(20, 45, 45));
            eye.setPosition(c.x - 3.f * k, c.y - 2.5f * k);
            target.draw(eye);
            eye.setPosition(c.x + 3.f * k, c.y - 2.5f * k);
            target.draw(eye);
            break;
        }
        case PowerUpIcon::DoubleBomb: {
            for (float dx : {-4.5f * k, 4.5f * k}) {
                sf::CircleShape b(5.f * k);
                b.setOrigin(5.f * k, 5.f * k);
                b.setPosition(c.x + dx, c.y + 2.f * k);
                b.setFillColor(sf::Color(25, 20, 35));
                b.setOutlineThickness(1.5f * k);
                b.setOutlineColor(ink);
                target.draw(b);
            }
            sf::RectangleShape plus({8.f * k, 2.f * k});
            plus.setOrigin(4.f * k, 1.f * k);
            plus.setPosition(c.x, c.y - 7.f * k);
            plus.setFillColor(cfg::kDorado);
            target.draw(plus);
            sf::RectangleShape plusV({2.f * k, 8.f * k});
            plusV.setOrigin(1.f * k, 4.f * k);
            plusV.setPosition(c.x, c.y - 7.f * k);
            plusV.setFillColor(cfg::kDorado);
            target.draw(plusV);
            break;
        }
        case PowerUpIcon::TurboShield: {
            sf::CircleShape ring(9.f * k);
            ring.setOrigin(9.f * k, 9.f * k);
            ring.setPosition(c);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.2f * k);
            ring.setOutlineColor(ink);
            target.draw(ring);

            sf::ConvexShape arrow(3);
            arrow.setPoint(0, {-4.f * k, -5.f * k});
            arrow.setPoint(1, {6.f * k, 0.f});
            arrow.setPoint(2, {-4.f * k, 5.f * k});
            arrow.setPosition(c);
            arrow.setFillColor(ink);
            target.draw(arrow);
            break;
        }
    }
}

void PowerUp::draw(sf::RenderTarget& target) const {
    const float k = static_cast<float>(cfg::kTile) / 48.f;
    sf::Vector2f c = cfg::tileCenter(tile());
    c.y += std::sin(age_ * 4.f) * 2.f * k;

    if (effect_->isRare()) {
        const float pulseR = (19.5f + 1.5f * std::sin(age_ * 7.f)) * k;
        sf::CircleShape halo(pulseR);
        halo.setOrigin(pulseR, pulseR);
        halo.setPosition(c);
        halo.setFillColor(sf::Color::Transparent);
        halo.setOutlineThickness(2.f * k);
        halo.setOutlineColor(cfg::kDorado);
        target.draw(halo);
    }

    sf::CircleShape disc(16.f * k);
    disc.setOrigin(16.f * k, 16.f * k);
    disc.setPosition(c);
    disc.setFillColor(effect_->color());
    disc.setOutlineThickness(2.f * k);
    disc.setOutlineColor(cfg::kBlanco);
    target.draw(disc);

    drawPowerUpIcon(target, effect_->icon(), c, k);
}

}  // namespace bm

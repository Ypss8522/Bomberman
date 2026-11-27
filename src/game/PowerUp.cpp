#include "game/PowerUp.hpp"
#include <cmath>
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

}  // namespace

std::unique_ptr<PowerUpEffect> PowerUpFactory::create(PowerUpType type) {
    switch (type) {
        case PowerUpType::Range:     return std::make_unique<RangeUpEffect>();
        case PowerUpType::Speed:     return std::make_unique<SpeedUpEffect>();
        case PowerUpType::ExtraBomb: return std::make_unique<ExtraBombEffect>();
        case PowerUpType::Shield:    return std::make_unique<ShieldEffect>();
    }
    throw GameException("Tipo de power-up desconocido");
}

PowerUpType PowerUpFactory::randomType() {
    const int roll = Random::instance().range(1, 100);
    if (roll <= 30) return PowerUpType::Range;
    if (roll <= 58) return PowerUpType::Speed;
    if (roll <= 88) return PowerUpType::ExtraBomb;
    return PowerUpType::Shield;
}

void PowerUp::draw(sf::RenderTarget& target) const {
    const float k = static_cast<float>(cfg::kTile) / 48.f;
    sf::Vector2f c = cfg::tileCenter(tile());
    c.y += std::sin(age_ * 4.f) * 2.f * k;

    sf::CircleShape disc(16.f * k);
    disc.setOrigin(16.f * k, 16.f * k);
    disc.setPosition(c);
    disc.setFillColor(effect_->color());
    disc.setOutlineThickness(2.f * k);
    disc.setOutlineColor(cfg::kBlanco);
    target.draw(disc);

    const sf::Color ink = cfg::kBlanco;
    switch (effect_->icon()) {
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
    }
}

}  // namespace bm

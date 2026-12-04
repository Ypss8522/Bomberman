#include "game/PickupEffects.hpp"
#include <algorithm>
#include <cmath>
#include <variant>
#include "core/Config.hpp"
#include "core/Random.hpp"
#include "ui/Ui.hpp"

namespace bm {

PickupEffects::PickupEffects(EventBus& bus)
    : sub_(bus.subscribe([this](const GameEvent& e) { onEvent(e); })) {}

void PickupEffects::clear() {
    particles_.clear();
    rings_.clear();
    texts_.clear();
    boardFlash_ = 0.f;
    hudFlash_ = {0.f, 0.f};
}

void PickupEffects::spawnBurst(sf::Vector2f center, sf::Color color, int count, bool mixGold) {
    constexpr float kDegToRad = 3.14159265f / 180.f;
    for (int i = 0; i < count; ++i) {
        const float ang = static_cast<float>(Random::instance().range(0, 359)) * kDegToRad;
        const float speed = static_cast<float>(Random::instance().range(90, 200));
        const float life = static_cast<float>(Random::instance().range(50, 90)) / 100.f;
        const float sz = static_cast<float>(Random::instance().range(25, 45)) / 10.f;
        const sf::Color col = (mixGold && (i % 2 == 0)) ? cfg::kDorado : color;
        particles_.push_back({center, {std::cos(ang) * speed, std::sin(ang) * speed}, col, 0.f, life, sz});
    }
}

void PickupEffects::onEvent(const GameEvent& e) {
    std::visit(Overloaded{
                   [this](const PowerUpCollected& p) {
                       const sf::Vector2f c = cfg::tileCenter(p.tile);
                       const sf::Color col{p.r, p.g, p.b};

                       rings_.push_back({c, col, 0.f, 0.55f, p.rare ? 84.f : 60.f});
                       spawnBurst(c, col, p.rare ? 22 : 14, p.rare);

                       texts_.push_back({{c.x, c.y - 12.f}, "+" + p.name, col, 0.f, 1.3f, 20});
                       if (p.rare) {
                           texts_.push_back(
                               {{c.x, c.y - 34.f}, "¡PODER ESPECIAL!", cfg::kDorado, 0.f, 1.3f, 16});
                           boardFlash_ = 0.35f;
                           boardFlashColor_ = col;
                       }

                       if (p.player >= 0 && p.player < cfg::kMaxPlayers) {
                           hudFlash_[static_cast<std::size_t>(p.player)] = 0.8f;
                           hudColor_[static_cast<std::size_t>(p.player)] = col;
                       }
                   },
                   [this](const CoinCollected& c) {
                       const sf::Vector2f center = cfg::tileCenter(c.tile);
                       texts_.push_back(
                           {{center.x, center.y - 10.f}, "+" + std::to_string(c.amount), cfg::kDorado, 0.f, 0.9f, 16});
                       spawnBurst(center, cfg::kDorado, 6, false);
                   },
                   [](const auto&) {}},
               e);
}

void PickupEffects::update(float dt) {
    const float drag = std::pow(0.15f, dt);
    for (auto& pt : particles_) {
        pt.pos += pt.vel * dt;
        pt.vel.y += 140.f * dt;
        pt.vel *= drag;
        pt.age += dt;
    }
    for (auto& r : rings_) r.age += dt;
    for (auto& ft : texts_) {
        ft.age += dt;
        ft.pos.y -= (46.f / ft.life) * dt;
    }

    auto expired = [](const auto& item) { return item.age >= item.life; };
    particles_.erase(std::remove_if(particles_.begin(), particles_.end(), expired), particles_.end());
    rings_.erase(std::remove_if(rings_.begin(), rings_.end(), expired), rings_.end());
    texts_.erase(std::remove_if(texts_.begin(), texts_.end(), expired), texts_.end());

    boardFlash_ = std::max(0.f, boardFlash_ - dt);
    for (float& hf : hudFlash_) hf = std::max(0.f, hf - dt);
}

void PickupEffects::draw(sf::RenderTarget& target, const sf::Font* font) const {
    if (boardFlash_ > 0.f) {
        const float ratio = std::clamp(boardFlash_ / 0.35f, 0.f, 1.f);
        sf::RectangleShape flash({static_cast<float>(cfg::kWindowW), static_cast<float>(cfg::kRows * cfg::kTile)});
        flash.setPosition(0.f, static_cast<float>(cfg::kHudHeight));
        flash.setFillColor(sf::Color(boardFlashColor_.r, boardFlashColor_.g, boardFlashColor_.b,
                                     static_cast<sf::Uint8>(70.f * ratio)));
        target.draw(flash);
    }

    for (const auto& r : rings_) {
        const float t = std::clamp(r.age / r.life, 0.f, 1.f);
        const float ease = 1.f - (1.f - t) * (1.f - t);
        const float rad = 12.f + (r.maxR - 12.f) * ease;
        const auto alpha = static_cast<sf::Uint8>(230.f * (1.f - t));

        sf::CircleShape circle(rad);
        circle.setOrigin(rad, rad);
        circle.setPosition(r.center);
        circle.setFillColor(sf::Color::Transparent);
        circle.setOutlineThickness(3.f);
        circle.setOutlineColor(sf::Color(r.color.r, r.color.g, r.color.b, alpha));
        target.draw(circle);
    }

    for (const auto& pt : particles_) {
        const float t = std::clamp(pt.age / pt.life, 0.f, 1.f);
        const auto alpha = static_cast<sf::Uint8>(255.f * (1.f - t));
        sf::CircleShape dot(pt.size);
        dot.setOrigin(pt.size, pt.size);
        dot.setPosition(pt.pos);
        dot.setFillColor(sf::Color(pt.color.r, pt.color.g, pt.color.b, alpha));
        target.draw(dot);
    }

    for (const auto& ft : texts_) {
        const float rem = std::clamp(1.f - ft.age / ft.life, 0.f, 1.f);
        const float a = (rem < 0.4f) ? (rem / 0.4f) : 1.f;
        const auto alpha = static_cast<sf::Uint8>(255.f * a);
        const float scale = (ft.age < 0.15f) ? (1.4f - 0.4f * (ft.age / 0.15f)) : 1.f;
        const unsigned sz = static_cast<unsigned>(static_cast<float>(ft.size) * scale);

        ui::drawText(target, font, ft.text, sz, {ft.pos.x + 2.f, ft.pos.y + 2.f}, sf::Color(0, 0, 0, alpha),
                     ui::Align::Center, true);
        ui::drawText(target, font, ft.text, sz, ft.pos,
                     sf::Color(ft.color.r, ft.color.g, ft.color.b, alpha), ui::Align::Center, true);
    }
}

}  // namespace bm

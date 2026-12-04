#include "game/Stage.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "core/Config.hpp"
#include "core/Random.hpp"
#include "game/World.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

// ---- Escenario 1: Aula Clásica ----
class ClassicStage final : public Stage {
public:
    StageId id() const override { return StageId::Classic; }
    std::string name() const override { return "Aula Clasica"; }
    std::string description() const override {
        return "El tablero universitario tradicional de Bomberman UNSA, sin variaciones ambientales.";
    }
    MapTheme theme() const override { return classicMapTheme(); }
};

// ---- Escenario 2: Ojos que Vigilan (Spotlight) ----
class SpotlightStage final : public Stage {
public:
    StageId id() const override { return StageId::Spotlight; }
    std::string name() const override { return "Ojos que Vigilan"; }
    std::string description() const override {
        return "Tres reflectores recorren el teatro; si uno te enfoca, el resto se oscurece y no debes moverte.";
    }
    MapTheme theme() const override {
        return {
            sf::Color(48, 34, 58),
            sf::Color(40, 28, 50),
            sf::Color(110, 30, 60),
            cfg::kDorado,
            sf::Color(220, 198, 152),
            sf::Color(140, 100, 62),
            sf::Color(110, 30, 60),
        };
    }

    void reset() override {
        time_ = 0.f;
        phase_ = Phase::Wander;
        phaseTimer_ = static_cast<float>(Random::instance().range(60, 90)) / 10.f;
        target_ = -1;
        updateLightsPos();
    }

    void update(float dt, World& world) override {
        time_ += dt;
        phaseTimer_ -= dt;

        if (phase_ == Phase::Wander) {
            updateLightsPos();
            if (phaseTimer_ <= 0.f) {
                std::vector<int> alive;
                for (const auto& p : world.players()) {
                    if (p->isAlive()) alive.push_back(p->id());
                }
                if (!alive.empty()) {
                    const int idx = Random::instance().range(0, static_cast<int>(alive.size()) - 1);
                    target_ = alive[static_cast<std::size_t>(idx)];
                    startFocusPos_ = lights_[0];
                    phase_ = Phase::Warning;
                    phaseTimer_ = 1.6f;
                } else {
                    phaseTimer_ = 3.f;
                }
            }
            return;
        }

        const Player* tp = world.playerById(target_);
        if (!tp || !tp->isAlive()) {
            phase_ = Phase::Wander;
            phaseTimer_ = static_cast<float>(Random::instance().range(70, 110)) / 10.f;
            target_ = -1;
            return;
        }

        if (phase_ == Phase::Warning) {
            const float t = std::clamp(1.f - phaseTimer_ / 1.6f, 0.f, 1.f);
            const sf::Vector2f goal = cfg::tileCenter(tp->tile());
            lights_[0] = startFocusPos_ + (goal - startFocusPos_) * t;
            updateDecoyLights();

            if (phaseTimer_ <= 0.f) {
                phase_ = Phase::Lock;
                phaseTimer_ = 3.0f;
                lockTile_ = tp->tile();
                lights_[0] = cfg::tileCenter(lockTile_);
            }
            return;
        }

        // Phase::Lock: si el jugador cambia de casilla bajo el reflector, es eliminado.
        lights_[0] = cfg::tileCenter(tp->tile());
        updateDecoyLights();
        if (tp->tile() != lockTile_) {
            world.eliminatePlayer(target_);
            phase_ = Phase::Wander;
            phaseTimer_ = static_cast<float>(Random::instance().range(70, 110)) / 10.f;
            target_ = -1;
            return;
        }

        if (phaseTimer_ <= 0.f) {
            phase_ = Phase::Wander;
            phaseTimer_ = static_cast<float>(Random::instance().range(70, 110)) / 10.f;
            target_ = -1;
        }
    }

    void drawOver(sf::RenderTarget& target, const World&, const sf::Font* font) const override {
        if (phase_ == Phase::Lock) {
            // Anillo oscuro al 40% (alpha 102) dejando iluminado un círculo de radio 62 alrededor del reflector.
            constexpr int kSegments = 48;
            constexpr float kInnerR = 62.f;
            constexpr float kOuterR = 2400.f;
            constexpr float kTwoPi = 6.2831853f;
            const sf::Color shade(0, 0, 0, 102);

            sf::VertexArray ring(sf::TriangleStrip, static_cast<std::size_t>((kSegments + 1) * 2));
            for (int i = 0; i <= kSegments; ++i) {
                const float ang = static_cast<float>(i) * kTwoPi / static_cast<float>(kSegments);
                const sf::Vector2f dir(std::cos(ang), std::sin(ang));
                ring[static_cast<std::size_t>(i * 2)] = sf::Vertex(lights_[0] + dir * kInnerR, shade);
                ring[static_cast<std::size_t>(i * 2 + 1)] = sf::Vertex(lights_[0] + dir * kOuterR, shade);
            }
            target.draw(ring);
        }

        // Dibujar los 3 reflectores
        for (std::size_t i = 0; i < lights_.size(); ++i) {
            if (phase_ == Phase::Lock && i > 0) continue;
            const float rad = (i == 0 && phase_ != Phase::Wander) ? 62.f : 56.f;
            sf::CircleShape spot(rad);
            spot.setOrigin(rad, rad);
            spot.setPosition(lights_[i]);

            if (i == 0 && phase_ == Phase::Warning) {
                const bool blink = static_cast<int>(time_ * 12.f) % 2 == 0;
                spot.setFillColor(sf::Color(255, 110, 90, 48));
                spot.setOutlineThickness(3.f);
                spot.setOutlineColor(blink ? sf::Color(255, 85, 85) : cfg::kDorado);
            } else if (i == 0 && phase_ == Phase::Lock) {
                spot.setFillColor(sf::Color(255, 245, 180, 42));
                spot.setOutlineThickness(3.5f);
                spot.setOutlineColor(sf::Color(255, 70, 70));
            } else {
                spot.setFillColor(sf::Color(255, 245, 195, 28));
                spot.setOutlineThickness(1.5f);
                spot.setOutlineColor(sf::Color(255, 235, 150, 110));
            }
            target.draw(spot);
        }

        if (phase_ == Phase::Warning) {
            if (static_cast<int>(time_ * 10.f) % 2 == 0) {
                ui::drawText(target, font, "¡NO TE MUEVAS!", 20, {lights_[0].x, lights_[0].y - 86.f},
                             sf::Color(255, 95, 95), ui::Align::Center, true);
            }
        } else if (phase_ == Phase::Lock) {
            ui::drawText(target, font, "¡QUIETO!", 22, {lights_[0].x, lights_[0].y - 90.f}, sf::Color(255, 90, 90),
                         ui::Align::Center, true);

            const float ratio = std::clamp(phaseTimer_ / 3.0f, 0.f, 1.f);
            sf::RectangleShape barBg({76.f, 8.f});
            barBg.setOrigin(38.f, 4.f);
            barBg.setPosition(lights_[0].x, lights_[0].y + 74.f);
            barBg.setFillColor(sf::Color(25, 15, 22, 220));
            barBg.setOutlineThickness(1.f);
            barBg.setOutlineColor(cfg::kDorado);
            target.draw(barBg);

            sf::RectangleShape barFill({74.f * ratio, 6.f});
            barFill.setPosition(lights_[0].x - 37.f, lights_[0].y + 71.f);
            barFill.setFillColor(sf::Color(255, 80, 85));
            target.draw(barFill);
        }
    }

    void drawPreviewAccent(sf::RenderTarget& target, sf::FloatRect area, float t) const override {
        const float cx = area.left + area.width * 0.5f;
        const float cy = area.top + area.height * 0.5f;
        for (int i = 0; i < 3; ++i) {
            const float fi = static_cast<float>(i);
            const sf::Vector2f p(cx + std::sin(t * (1.2f + fi * 0.3f) + fi * 2.1f) * area.width * 0.3f,
                                 cy + std::cos(t * (1.5f + fi * 0.25f) + fi * 1.4f) * area.height * 0.28f);
            sf::CircleShape s(24.f);
            s.setOrigin(24.f, 24.f);
            s.setPosition(p);
            s.setFillColor(i == 0 ? sf::Color(255, 100, 95, 70) : sf::Color(255, 240, 175, 50));
            s.setOutlineThickness(2.f);
            s.setOutlineColor(i == 0 ? sf::Color(255, 95, 95) : cfg::kDorado);
            target.draw(s);
        }
    }

    bool isPlayerFrozen(int id) const override {
        return (phase_ == Phase::Warning || phase_ == Phase::Lock) && id == target_;
    }

private:
    enum class Phase { Wander, Warning, Lock };

    void updateLightsPos() {
        lights_[0] = lissajousPos(0);
        updateDecoyLights();
    }

    void updateDecoyLights() {
        lights_[1] = lissajousPos(1);
        lights_[2] = lissajousPos(2);
    }

    sf::Vector2f lissajousPos(int idx) const {
        const float w = static_cast<float>(cfg::kWindowW);
        const float boardH = static_cast<float>(cfg::kRows * cfg::kTile);
        const float cx = w * 0.5f;
        const float cy = static_cast<float>(cfg::kHudHeight) + boardH * 0.5f;
        const float rx = w * 0.38f;
        const float ry = boardH * 0.36f;
        const float fi = static_cast<float>(idx);
        return {cx + std::sin(time_ * (0.55f + fi * 0.17f) + fi * 2.1f) * rx,
                cy + std::cos(time_ * (0.72f + fi * 0.13f) + fi * 1.3f) * ry};
    }

    float time_{0.f};
    Phase phase_{Phase::Wander};
    float phaseTimer_{7.f};
    int target_{-1};
    Point lockTile_{};
    sf::Vector2f startFocusPos_{};
    std::array<sf::Vector2f, 3> lights_{};
};

// ---- Escenario 3: Lluvia de Regalos ----
class GiftRainStage final : public Stage {
public:
    StageId id() const override { return StageId::GiftRain; }
    std::string name() const override { return "Lluvia de Regalos"; }
    std::string description() const override {
        return "Regalos explosivos caen del cielo en oleadas sobre las casillas libres del tablero.";
    }
    MapTheme theme() const override {
        return {
            sf::Color(70, 96, 120),
            sf::Color(62, 86, 110),
            sf::Color(34, 98, 62),
            sf::Color(200, 40, 50),
            sf::Color(190, 50, 60),
            sf::Color(130, 32, 40),
            cfg::kDorado,
        };
    }

    void reset() override {
        time_ = 0.f;
        waveTimer_ = 4.0f;
    }

    void update(float dt, World& world) override {
        time_ += dt;
        waveTimer_ -= dt;
        if (waveTimer_ > 0.f) return;

        waveTimer_ = static_cast<float>(Random::instance().range(30, 45)) / 10.f;

        std::vector<const Player*> alive;
        for (const auto& p : world.players()) {
            if (p->isAlive()) alive.push_back(p.get());
        }

        int count = Random::instance().range(2, 4);
        if (world.players().size() >= 3) ++count;

        for (int g = 0; g < count; ++g) {
            for (int attempt = 0; attempt < 20; ++attempt) {
                Point p{};
                if (!alive.empty() && Random::instance().chance(0.5)) {
                    const Player* target = alive[static_cast<std::size_t>(
                        Random::instance().range(0, static_cast<int>(alive.size()) - 1))];
                    p = {target->tile().x + Random::instance().range(-2, 2),
                         target->tile().y + Random::instance().range(-2, 2)};
                } else {
                    p = {Random::instance().range(1, cfg::kCols - 2),
                         Random::instance().range(1, cfg::kRows - 2)};
                }

                if (!world.map().inBounds(p)) continue;
                if (world.map().at(p) != Tile::Empty) continue;
                if (world.bombAt(p) != nullptr) continue;

                world.spawnHazardBomb(p, 2, 1.7f);
                break;
            }
        }
    }

    void drawOver(sf::RenderTarget& target, const World&, const sf::Font*) const override {
        const float w = static_cast<float>(cfg::kWindowW);
        const float top = static_cast<float>(cfg::kHudHeight);
        const float h = static_cast<float>(cfg::kRows * cfg::kTile);
        for (int i = 0; i < 40; ++i) {
            const float fi = static_cast<float>(i);
            const float x = std::fmod(fi * 89.f + std::sin(time_ * 1.4f + fi) * 14.f + w, w);
            const float y = top + std::fmod(time_ * (36.f + (i % 5) * 9.f) + fi * 43.f, h);
            sf::CircleShape flake(2.f + static_cast<float>(i % 2));
            flake.setPosition(x, y);
            flake.setFillColor(sf::Color(245, 250, 255, 165));
            target.draw(flake);
        }
    }

    void drawPreviewAccent(sf::RenderTarget& target, sf::FloatRect area, float t) const override {
        const sf::Vector2f c(area.left + area.width * 0.5f,
                             area.top + area.height * 0.5f + std::sin(t * 3.f) * 6.f);
        sf::RectangleShape box({38.f, 38.f});
        box.setOrigin(19.f, 19.f);
        box.setPosition(c);
        box.setFillColor(sf::Color(200, 35, 50));
        box.setOutlineThickness(2.f);
        box.setOutlineColor(cfg::kDorado);
        target.draw(box);

        sf::RectangleShape rV({8.f, 38.f});
        rV.setOrigin(4.f, 19.f);
        rV.setPosition(c);
        rV.setFillColor(cfg::kDorado);
        target.draw(rV);

        sf::RectangleShape rH({38.f, 8.f});
        rH.setOrigin(19.f, 4.f);
        rH.setPosition(c);
        rH.setFillColor(cfg::kDorado);
        target.draw(rH);
    }

private:
    float time_{0.f};
    float waveTimer_{4.f};
};

// ---- Escenario 4: Lago Congelado ----
class FrozenLakeStage final : public Stage {
public:
    StageId id() const override { return StageId::FrozenLake; }
    std::string name() const override { return "Lago Congelado"; }
    std::string description() const override {
        return "El suelo de hielo hace que los cascanueces se deslicen una casilla extra al frenar.";
    }
    MapTheme theme() const override {
        return {
            sf::Color(150, 200, 230),
            sf::Color(135, 188, 222),
            sf::Color(60, 90, 140),
            sf::Color(235, 245, 255),
            sf::Color(225, 240, 250),
            sf::Color(120, 170, 210),
            sf::Color(60, 90, 140),
        };
    }
    bool iceFloor() const override { return true; }

    void reset() override { time_ = 0.f; }
    void update(float dt, World&) override { time_ += dt; }

    void drawOver(sf::RenderTarget& target, const World&, const sf::Font*) const override {
        const float w = static_cast<float>(cfg::kWindowW);
        const float top = static_cast<float>(cfg::kHudHeight);
        const float h = static_cast<float>(cfg::kRows * cfg::kTile);

        // Brillos diagonales suaves sobre el hielo
        for (int i = 0; i < 6; ++i) {
            const float fi = static_cast<float>(i);
            const float gx = std::fmod(time_ * 45.f + fi * 230.f, w + 140.f) - 100.f;
            sf::RectangleShape glint({90.f, 8.f});
            glint.setPosition(gx, top + 60.f + fi * 115.f);
            glint.setRotation(-25.f);
            glint.setFillColor(sf::Color(255, 255, 255, 38));
            target.draw(glint);
        }

        // Copos suaves
        for (int i = 0; i < 28; ++i) {
            const float fi = static_cast<float>(i);
            const float x = std::fmod(fi * 107.f + std::sin(time_ * 1.2f + fi) * 12.f + w, w);
            const float y = top + std::fmod(time_ * (28.f + (i % 4) * 8.f) + fi * 51.f, h);
            sf::CircleShape flake(2.2f);
            flake.setPosition(x, y);
            flake.setFillColor(sf::Color(245, 252, 255, 175));
            target.draw(flake);
        }
    }

    void drawPreviewAccent(sf::RenderTarget& target, sf::FloatRect area, float t) const override {
        const sf::Vector2f c(area.left + area.width * 0.5f, area.top + area.height * 0.5f);
        for (int a = 0; a < 3; ++a) {
            sf::RectangleShape arm({48.f, 4.f});
            arm.setOrigin(24.f, 2.f);
            arm.setPosition(c);
            arm.setRotation(static_cast<float>(a) * 60.f + t * 18.f);
            arm.setFillColor(sf::Color(235, 248, 255));
            target.draw(arm);
        }
    }

private:
    float time_{0.f};
};

// ---- Escenario 5: Medianoche ----
class MidnightStage final : public Stage {
public:
    StageId id() const override { return StageId::Midnight; }
    std::string name() const override { return "Medianoche"; }
    std::string description() const override {
        return "Al llegar la medianoche (35s), los muros se cierran en espiral aplastando todo a su paso.";
    }
    MapTheme theme() const override {
        return {
            sf::Color(36, 40, 64),
            sf::Color(30, 34, 56),
            sf::Color(90, 70, 120),
            cfg::kDorado,
            sf::Color(150, 130, 95),
            sf::Color(92, 76, 54),
            sf::Color(90, 70, 120),
        };
    }

    void reset() override {
        elapsed_ = 0.f;
        crushTimer_ = 0.f;
        spiralIndex_ = 0;
        buildSpiral();
    }

    void update(float dt, World& world) override {
        elapsed_ += dt;
        if (elapsed_ < kMidnightStart) return;

        crushTimer_ -= dt;
        while (crushTimer_ <= 0.f && spiralIndex_ < spiral_.size()) {
            crushTimer_ += 0.45f;
            const Point p = spiral_[spiralIndex_++];
            if (world.map().at(p) == Tile::Wall) continue;
            world.crushTile(p);
            break;
        }
    }

    void drawOver(sf::RenderTarget& target, const World& world, const sf::Font* font) const override {
        // Oscurecimiento progresivo hasta alpha 70
        const float darkRatio = std::clamp(elapsed_ / kMidnightStart, 0.f, 1.f);
        sf::RectangleShape dark({static_cast<float>(cfg::kWindowW), static_cast<float>(cfg::kRows * cfg::kTile)});
        dark.setPosition(0.f, static_cast<float>(cfg::kHudHeight));
        dark.setFillColor(sf::Color(5, 6, 18, static_cast<sf::Uint8>(70.f * darkRatio)));
        target.draw(dark);

        // Contorno rojo pulsante en las próximas 3 casillas de la espiral (cuando faltan <= 3s o ya empezó)
        if (elapsed_ >= kMidnightStart - 3.f) {
            const auto pulseA = static_cast<sf::Uint8>(140.f + 100.f * std::sin(elapsed_ * 12.f));
            sf::RectangleShape warn({static_cast<float>(cfg::kTile - 4), static_cast<float>(cfg::kTile - 4)});
            warn.setFillColor(sf::Color(220, 35, 45, 45));
            warn.setOutlineThickness(2.5f);
            warn.setOutlineColor(sf::Color(255, 65, 70, pulseA));

            int shown = 0;
            for (std::size_t i = spiralIndex_; i < spiral_.size() && shown < 3; ++i) {
                const Point p = spiral_[i];
                if (world.map().at(p) == Tile::Wall) continue;
                warn.setPosition(static_cast<float>(p.x * cfg::kTile + 2),
                                 static_cast<float>(cfg::kHudHeight + p.y * cfg::kTile + 2));
                target.draw(warn);
                ++shown;
            }
        }

        // Reloj / aviso de medianoche
        const float cx = static_cast<float>(cfg::kWindowW) * 0.5f;
        const float top = static_cast<float>(cfg::kHudHeight) + 8.f;
        if (elapsed_ < kMidnightStart) {
            const int secs = std::max(1, static_cast<int>(std::ceil(kMidnightStart - elapsed_)));
            ui::drawText(target, font, "Medianoche en " + std::to_string(secs) + "s", 16, {cx, top}, cfg::kDorado,
                         ui::Align::Center, true);
            if (elapsed_ >= kMidnightStart - 3.f && static_cast<int>(elapsed_ * 8.f) % 2 == 0) {
                ui::drawText(target, font, "¡Se acerca la medianoche!", 24, {cx, top + 24.f},
                             sf::Color(255, 95, 95), ui::Align::Center, true);
            }
        } else {
            ui::drawText(target, font, "¡MEDIANOCHE!", 18, {cx, top}, sf::Color(255, 85, 90), ui::Align::Center, true);
        }
    }

    void drawPreviewAccent(sf::RenderTarget& target, sf::FloatRect area, float t) const override {
        const sf::Vector2f c(area.left + area.width * 0.5f, area.top + area.height * 0.5f);
        sf::CircleShape dial(26.f);
        dial.setOrigin(26.f, 26.f);
        dial.setPosition(c);
        dial.setFillColor(sf::Color(28, 30, 52));
        dial.setOutlineThickness(3.f);
        dial.setOutlineColor(cfg::kDorado);
        target.draw(dial);

        sf::RectangleShape hand({2.5f, 18.f});
        hand.setOrigin(1.25f, 18.f);
        hand.setPosition(c);
        hand.setRotation(t * 70.f);
        hand.setFillColor(sf::Color(255, 90, 95));
        target.draw(hand);
    }

private:
    static constexpr float kMidnightStart = 35.f;

    void buildSpiral() {
        spiral_.clear();
        int left = 1;
        int right = cfg::kCols - 2;
        int top = 1;
        int bottom = cfg::kRows - 2;
        while (left <= right && top <= bottom) {
            for (int x = left; x <= right; ++x) spiral_.push_back({x, top});
            ++top;
            for (int y = top; y <= bottom; ++y) spiral_.push_back({right, y});
            --right;
            if (top <= bottom) {
                for (int x = right; x >= left; --x) spiral_.push_back({x, bottom});
                --bottom;
            }
            if (left <= right) {
                for (int y = bottom; y >= top; --y) spiral_.push_back({left, y});
                ++left;
            }
        }
    }

    float elapsed_{0.f};
    float crushTimer_{0.f};
    std::vector<Point> spiral_;
    std::size_t spiralIndex_{0};
};

}  // namespace

std::unique_ptr<Stage> StageFactory::create(StageId id) {
    switch (id) {
        case StageId::Classic:    return std::make_unique<ClassicStage>();
        case StageId::Spotlight:  return std::make_unique<SpotlightStage>();
        case StageId::GiftRain:   return std::make_unique<GiftRainStage>();
        case StageId::FrozenLake: return std::make_unique<FrozenLakeStage>();
        case StageId::Midnight:   return std::make_unique<MidnightStage>();
    }
    return std::make_unique<ClassicStage>();
}

StageId StageFactory::fromIndex(int idx) {
    const int wrapped = ((idx % 5) + 5) % 5;
    switch (wrapped) {
        case 0: return StageId::Classic;
        case 1: return StageId::Spotlight;
        case 2: return StageId::GiftRain;
        case 3: return StageId::FrozenLake;
        default: return StageId::Midnight;
    }
}

int StageFactory::toIndex(StageId id) {
    switch (id) {
        case StageId::Classic:    return 0;
        case StageId::Spotlight:  return 1;
        case StageId::GiftRain:   return 2;
        case StageId::FrozenLake: return 3;
        case StageId::Midnight:   return 4;
    }
    return 0;
}

}  // namespace bm

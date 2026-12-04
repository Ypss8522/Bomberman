#pragma once
#include <array>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "core/Config.hpp"
#include "core/EventBus.hpp"

namespace bm {

// OBSERVER #3: feedback visual rico al recoger poderes y monedas (anillos, partículas, texto flotante y destellos).
class PickupEffects {
public:
    explicit PickupEffects(EventBus& bus);
    PickupEffects(const PickupEffects&) = delete;
    PickupEffects& operator=(const PickupEffects&) = delete;

    void clear();
    void update(float dt);
    void draw(sf::RenderTarget& target, const sf::Font* font) const;

    float hudFlash(int id) const {
        return (id >= 0 && id < cfg::kMaxPlayers) ? hudFlash_[static_cast<std::size_t>(id)] : 0.f;
    }
    sf::Color hudFlashColor(int id) const {
        return (id >= 0 && id < cfg::kMaxPlayers) ? hudColor_[static_cast<std::size_t>(id)] : sf::Color::White;
    }

private:
    struct Particle {
        sf::Vector2f pos;
        sf::Vector2f vel;
        sf::Color color;
        float age{0.f};
        float life{0.6f};
        float size{3.f};
    };

    struct Ring {
        sf::Vector2f center;
        sf::Color color;
        float age{0.f};
        float life{0.55f};
        float maxR{60.f};
    };

    struct FloatText {
        sf::Vector2f pos;
        std::string text;
        sf::Color color;
        float age{0.f};
        float life{1.3f};
        unsigned size{20};
    };

    void onEvent(const GameEvent& e);
    void spawnBurst(sf::Vector2f center, sf::Color color, int count, bool mixGold);

    std::vector<Particle> particles_;
    std::vector<Ring> rings_;
    std::vector<FloatText> texts_;
    float boardFlash_{0.f};
    sf::Color boardFlashColor_{sf::Color::White};
    std::array<float, cfg::kMaxPlayers> hudFlash_{};
    std::array<sf::Color, cfg::kMaxPlayers> hudColor_{
        sf::Color::White, sf::Color::White, sf::Color::White, sf::Color::White};
    EventBus::Subscription sub_;
};

}  // namespace bm

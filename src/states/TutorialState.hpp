#pragma once
#include <array>
#include <memory>
#include <string>
#include "core/Config.hpp"
#include "core/EventBus.hpp"
#include "core/SoundEffects.hpp"
#include "game/HelpOverlay.hpp"
#include "game/InputHandler.hpp"
#include "game/Observers.hpp"
#include "game/PickupEffects.hpp"
#include "game/PowerUp.hpp"
#include "game/ShopCard.hpp"
#include "game/World.hpp"
#include "states/State.hpp"

namespace bm {

// Modo tutorial guiado en 4 mini-lecciones interactivas usando Map::fromLayout.
class TutorialState final : public State {
public:
    explicit TutorialState(Game& game);
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    void loadStep(int stepIdx);
    void drawTutorialHud(sf::RenderTarget& target) const;
    void drawCompletionOverlay(sf::RenderTarget& target) const;

    static sf::FloatRect helpButtonRect();
    static sf::FloatRect resetButtonRect();
    static sf::FloatRect nextButtonRect();
    static sf::FloatRect menuButtonRect();
    static sf::FloatRect finishPlayRect();
    static sf::FloatRect finishMenuRect();

    EventBus bus_;
    MessageFeed feed_;
    PickupEffects fx_;
    SoundObserver soundObs_;
    EventBus::Subscription sub_;
    std::unique_ptr<World> world_;
    std::array<PlayerLoadout, cfg::kMaxPlayers> loadouts_{};
    UnlockedBonuses unlocked_{};
    InputHandler input_;
    AlmanacView shop_;
    HelpOverlay help_;

    int step_{0};
    bool completedAll_{false};
    bool stepDone_{false};
    float stepAdvanceTimer_{0.f};
    float respawnTimer_{-1.f};
    float animTime_{0.f};

    int blocksDestroyed_{0};
    int coinsCollected_{0};
    int bombsExploded_{0};
    bool bombKicked_{false};
};

}  // namespace bm

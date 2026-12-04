#pragma once
#include <array>
#include <memory>
#include <set>
#include <string>
#include "core/Config.hpp"
#include "core/EventBus.hpp"
#include "core/SoundEffects.hpp"
#include "game/BotController.hpp"
#include "game/HelpOverlay.hpp"
#include "game/InputHandler.hpp"
#include "game/MatchConfig.hpp"
#include "game/Observers.hpp"
#include "game/PickupEffects.hpp"
#include "game/Player.hpp"
#include "game/PowerUp.hpp"
#include "game/ShopCard.hpp"
#include "game/Stage.hpp"
#include "game/World.hpp"
#include "states/State.hpp"

namespace bm {

class PlayState final : public State {
public:
    PlayState(Game& game, MatchConfig config);
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    void startRound();
    void syncCoinsFromWorld();
    void awardRoundCoins(int winnerId);
    bool isHumanPlayer(int id) const { return !config_.vsAI || id == 0; }
    void drawHud(sf::RenderTarget& target) const;
    void drawPlayerPanel(sf::RenderTarget& target, int playerId, float x, ui::Align align, bool compact) const;
    void drawCountdown(sf::RenderTarget& target) const;
    void drawBanner(sf::RenderTarget& target, const std::string& title, const std::string& subtitle) const;
    static sf::FloatRect helpButtonRect();

    MatchConfig config_;
    EventBus bus_;
    Scoreboard scoreboard_;
    MessageFeed feed_;
    PickupEffects fx_;
    SoundObserver soundObs_;
    EventBus::Subscription tipSub_;
    std::array<PlayerLoadout, cfg::kMaxPlayers> loadouts_{};
    std::array<std::string, cfg::kMaxPlayers> names_{};
    UnlockedBonuses unlocked_{};
    std::unique_ptr<Stage> stage_;
    std::unique_ptr<World> world_;
    AlmanacView shop_;
    HelpOverlay help_;
    std::array<InputHandler, cfg::kMaxPlayers> inputs_;
    std::array<BotController, cfg::kMaxPlayers> bots_{};
    std::set<std::string> shownTips_;
    std::string tipText_;
    float tipTimer_{0.f};

    float hudAnim_{0.f};
    float countdownTimer_{0.f};
    float goBannerTimer_{0.f};
    float endTimer_{-1.f};
    int roundWinner_{-1};
    int round_{0};
    int played_{0};
    bool paused_{false};
};

}  // namespace bm

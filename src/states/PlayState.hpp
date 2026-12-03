#pragma once
#include <array>
#include <memory>
#include <string>
#include "core/EventBus.hpp"
#include "game/BotController.hpp"
#include "game/InputHandler.hpp"
#include "game/Observers.hpp"
#include "game/PickupEffects.hpp"
#include "game/Player.hpp"
#include "game/PowerUp.hpp"
#include "game/ShopCard.hpp"
#include "game/World.hpp"
#include "states/State.hpp"

namespace bm {

class PlayState final : public State {
public:
    explicit PlayState(Game& game, bool vsAI = true);
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    void startRound();
    void syncCoinsFromWorld();
    void awardRoundCoins(int winnerId);
    void drawHud(sf::RenderTarget& target) const;
    void drawPlayerPanel(sf::RenderTarget& target, int playerId, float x, ui::Align align) const;
    void drawCountdown(sf::RenderTarget& target) const;
    void drawBanner(sf::RenderTarget& target, const std::string& title, const std::string& subtitle) const;

    // Ojo con el orden: el bus se declara primero para que viva más que sus observadores.
    EventBus bus_;
    Scoreboard scoreboard_;
    MessageFeed feed_;
    PickupEffects fx_;
    std::array<PlayerLoadout, 2> loadouts_{};
    UnlockedBonuses unlocked_{};
    std::unique_ptr<World> world_;
    AlmanacView shop_;
    InputHandler input1_;
    InputHandler input2_;
    BotController bot_;

    bool vsAI_;
    float hudAnim_{0.f};
    float countdownTimer_{0.f};  // > 0: conteo regresivo 3, 2, 1 antes de iniciar el movimiento
    float goBannerTimer_{0.f};   // > 0: cartel breve "¡YA!" al terminar el conteo
    float endTimer_{-1.f};       // < 0: ronda en curso; >= 0: cuenta regresiva para la siguiente ronda
    int roundWinner_{-1};
    int round_{0};
    bool paused_{false};
};

}  // namespace bm

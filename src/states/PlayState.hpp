#pragma once
#include <memory>
#include <string>
#include "core/EventBus.hpp"
#include "game/InputHandler.hpp"
#include "game/Observers.hpp"
#include "game/World.hpp"
#include "states/State.hpp"

namespace bm {

class PlayState final : public State {
public:
    explicit PlayState(Game& game);
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    void startRound();
    void drawHud(sf::RenderTarget& target) const;
    void drawPlayerPanel(sf::RenderTarget& target, int playerId, float x, ui::Align align) const;
    void drawBanner(sf::RenderTarget& target, const std::string& title, const std::string& subtitle) const;

    // Ojo con el orden: el bus se declara primero para que viva más que sus observadores.
    EventBus bus_;
    Scoreboard scoreboard_;
    MessageFeed feed_;
    std::unique_ptr<World> world_;
    InputHandler input1_;
    InputHandler input2_;

    float endTimer_{-1.f};  // < 0: ronda en curso; >= 0: cuenta regresiva para la siguiente ronda
    int roundWinner_{-1};
    int round_{0};
    bool paused_{false};
};

}  // namespace bm

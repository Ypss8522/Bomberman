#pragma once
#include "game/Player.hpp"
#include "states/State.hpp"

namespace bm {

class MatchOverState final : public State {
public:
    MatchOverState(Game& game, int winnerId);
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    int winnerId_;
    Player champion_;
    float time_{0.f};
};

}  // namespace bm

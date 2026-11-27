#pragma once
#include "game/Player.hpp"
#include "states/State.hpp"

namespace bm {

class MenuState final : public State {
public:
    explicit MenuState(Game& game);
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    Player student1_;
    Player student2_;
    float time_{0.f};
};

}  // namespace bm

#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "game/MatchConfig.hpp"
#include "game/Player.hpp"
#include "states/State.hpp"

namespace bm {

class MatchOverState final : public State {
public:
    MatchOverState(Game& game, MatchConfig config, int winnerId, std::string winnerName, sf::Color shirt);
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    static sf::FloatRect rematchRect();
    static sf::FloatRect menuRect();

    MatchConfig config_;
    std::string winnerName_;
    Player champion_;
    int selected_{0};
    float time_{0.f};
};

}  // namespace bm

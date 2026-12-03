#pragma once
#include <array>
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
    enum class View { Main, Catalog, Controls };

    void activateMainOption(int idx);
    void drawBackground(sf::RenderTarget& target) const;
    void drawMainView(sf::RenderTarget& target) const;
    void drawCatalogView(sf::RenderTarget& target) const;
    void drawControlsView(sf::RenderTarget& target) const;

    static sf::FloatRect mainButtonRect(int idx);
    static sf::FloatRect backButtonRect();

    Player student1_;
    Player student2_;
    View view_{View::Main};
    int selectedBtn_{0};
    int catalogIndex_{0};
    float time_{0.f};
};

}  // namespace bm

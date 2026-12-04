#pragma once
#include <array>
#include <memory>
#include "core/Config.hpp"
#include "game/MatchConfig.hpp"
#include "game/Player.hpp"
#include "game/Stage.hpp"
#include "states/State.hpp"

namespace bm {

// Submenú para configurar rival (IA/Humanos), número de jugadores (2-4), escenario (1-5) y rondas impares.
class MatchSetupState final : public State {
public:
    explicit MatchSetupState(Game& game);
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    void adjustRow(int row, int delta);
    void refreshStagePreview();

    static sf::FloatRect rowRect(int row);
    static sf::FloatRect arrowRect(int row, bool right);
    static sf::FloatRect backButtonRect();
    static sf::FloatRect startButtonRect();

    MatchConfig config_{};
    std::unique_ptr<Stage> previewStage_;
    std::array<Player, cfg::kMaxPlayers> previews_;
    int focusRow_{0};  // 0..3 = opciones, 4 = Comenzar
    float time_{0.f};
};

}  // namespace bm

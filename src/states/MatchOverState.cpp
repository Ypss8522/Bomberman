#include "states/MatchOverState.hpp"
#include <cmath>
#include "app/Game.hpp"
#include "states/MenuState.hpp"
#include "states/PlayState.hpp"
#include "ui/Ui.hpp"

namespace bm {

MatchOverState::MatchOverState(Game& game, int winnerId)
    : State(game),
      winnerId_(winnerId),
      champion_(winnerId, "Alumno " + std::to_string(winnerId + 1), Point{0, 0},
                winnerId == 0 ? cfg::kAlumno1 : cfg::kAlumno2) {}

void MatchOverState::handleEvent(const sf::Event& e) {
    if (e.type != sf::Event::KeyPressed) return;
    if (e.key.code == sf::Keyboard::Return) game_.changeState<PlayState>();
    else if (e.key.code == sf::Keyboard::Escape) game_.changeState<MenuState>();
}

void MatchOverState::draw(sf::RenderTarget& t) {
    const sf::Font* font = game_.resources().font();
    const float cx = static_cast<float>(cfg::kWindowW) / 2.f;

    ui::drawLogo(t, game_.resources(), {cx, 110.f}, 120.f);
    ui::drawText(t, font, "CAMPEON", 48, {cx, 190.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font, "Alumno " + std::to_string(winnerId_ + 1), 30, {cx, 255.f}, cfg::kBlanco,
                 ui::Align::Center, true);

    champion_.drawAt(t, {cx, 380.f + std::sin(time_ * 5.f) * 6.f}, 3.f);

    if (static_cast<int>(time_ * 2.f) % 2 == 0)
        ui::drawText(t, font, "ENTER = otra partida     ESC = menu", 22, {cx, 560.f}, cfg::kDorado,
                     ui::Align::Center, true);
}

}  // namespace bm

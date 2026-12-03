#include "states/MatchOverState.hpp"
#include <cmath>
#include "app/Game.hpp"
#include "states/MenuState.hpp"
#include "states/PlayState.hpp"
#include "ui/Ui.hpp"

namespace bm {

MatchOverState::MatchOverState(Game& game, int winnerId, bool vsAI)
    : State(game),
      winnerId_(winnerId),
      vsAI_(vsAI),
      champion_(winnerId,
                (winnerId == 1 && vsAI) ? "IA UNSA" : ("Alumno " + std::to_string(winnerId + 1)),
                Point{0, 0},
                winnerId == 0 ? cfg::kAlumno1 : cfg::kAlumno2) {}

sf::FloatRect MatchOverState::rematchRect() {
    return {static_cast<float>(cfg::kWindowW) / 2.f - 250.f, 540.f, 230.f, 48.f};
}

sf::FloatRect MatchOverState::menuRect() {
    return {static_cast<float>(cfg::kWindowW) / 2.f + 20.f, 540.f, 230.f, 48.f};
}

void MatchOverState::handleEvent(const sf::Event& e) {
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mp(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y));
        if (rematchRect().contains(mp)) {
            game_.changeState<PlayState>(vsAI_);
            return;
        }
        if (menuRect().contains(mp)) {
            game_.changeState<MenuState>();
            return;
        }
    }

    if (e.type != sf::Event::KeyPressed) return;
    if (e.key.code == sf::Keyboard::Left || e.key.code == sf::Keyboard::A) {
        selected_ = 0;
    } else if (e.key.code == sf::Keyboard::Right || e.key.code == sf::Keyboard::D) {
        selected_ = 1;
    } else if (e.key.code == sf::Keyboard::Return || e.key.code == sf::Keyboard::Space) {
        if (selected_ == 0) game_.changeState<PlayState>(vsAI_);
        else game_.changeState<MenuState>();
    } else if (e.key.code == sf::Keyboard::Escape) {
        game_.changeState<MenuState>();
    }
}

void MatchOverState::draw(sf::RenderTarget& t) {
    const sf::Font* font = game_.resources().font();
    const float w = static_cast<float>(cfg::kWindowW);
    const float cx = w / 2.f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    for (int i = 0; i < 20; ++i) {
        const float angle = static_cast<float>(i) * 0.314f + time_ * 0.8f;
        const float dist = 120.f + 35.f * std::sin(time_ * 2.5f + static_cast<float>(i));
        sf::CircleShape spark(3.5f);
        spark.setOrigin(3.5f, 3.5f);
        spark.setPosition(cx + std::cos(angle) * dist, 370.f + std::sin(angle) * dist * 0.55f);
        spark.setFillColor(i % 2 == 0 ? cfg::kDorado : sf::Color(255, 240, 175));
        t.draw(spark);
    }

    ui::drawLogo(t, game_.resources(), {cx, 108.f}, 116.f);
    ui::drawText(t, font, "CAMPEON DE LA PARTIDA", 42, {cx, 186.f}, cfg::kDorado, ui::Align::Center, true);
    const std::string champName = (winnerId_ == 1 && vsAI_) ? "IA UNSA" : ("Alumno " + std::to_string(winnerId_ + 1));
    ui::drawText(t, font, champName, 30, {cx, 246.f}, cfg::kBlanco, ui::Align::Center, true);

    champion_.drawAt(t, {cx, 376.f + std::sin(time_ * 5.f) * 6.f}, 3.1f);

    const sf::FloatRect r1 = rematchRect();
    const sf::FloatRect r2 = menuRect();
    ui::drawButton(t, font, r1, "Otra Partida", 18, selected_ == 0, r1.contains(mp), cfg::kDorado);
    ui::drawButton(t, font, r2, "Volver al Menu", 18, selected_ == 1, r2.contains(mp), cfg::kDorado);
}

}  // namespace bm

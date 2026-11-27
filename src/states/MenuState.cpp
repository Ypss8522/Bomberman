#include "states/MenuState.hpp"
#include <cmath>
#include "app/Game.hpp"
#include "states/PlayState.hpp"
#include "ui/Ui.hpp"

namespace bm {

MenuState::MenuState(Game& game)
    : State(game),
      student1_(0, "Alumno 1", Point{1, 1}, cfg::kAlumno1),
      student2_(1, "Alumno 2", Point{13, 11}, cfg::kAlumno2) {}

void MenuState::handleEvent(const sf::Event& e) {
    if (e.type != sf::Event::KeyPressed) return;
    if (e.key.code == sf::Keyboard::Return) game_.changeState<PlayState>();
    else if (e.key.code == sf::Keyboard::Escape) game_.quit();
}

void MenuState::draw(sf::RenderTarget& t) {
    const sf::Font* font = game_.resources().font();
    const float cx = static_cast<float>(cfg::kWindowW) / 2.f;

    ui::drawLogo(t, game_.resources(), {cx, 130.f}, 150.f);
    ui::drawText(t, font, "BOMBERMAN UNSA", 46, {cx, 215.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font, "Proyecto final - Tecnologia de Objetos", 20, {cx, 275.f}, cfg::kBlanco,
                 ui::Align::Center);

    const float bob = std::sin(time_ * 4.f) * 4.f;
    student1_.drawAt(t, {cx - 110.f, 375.f + bob}, 2.2f);
    student2_.drawAt(t, {cx + 110.f, 375.f - bob}, 2.2f);

    ui::drawText(t, font, "Alumno 1:  W A S D  +  ESPACIO", 18, {cx, 450.f}, cfg::kBlanco, ui::Align::Center);
    ui::drawText(t, font, "Alumno 2:  Flechas  +  ENTER", 18, {cx, 478.f}, cfg::kBlanco, ui::Align::Center);
    ui::drawText(t, font, "Camina hacia una bomba para empujarla. Gana el mejor de 3.", 15, {cx, 520.f},
                 sf::Color(200, 190, 190), ui::Align::Center);

    if (static_cast<int>(time_ * 2.f) % 2 == 0)
        ui::drawText(t, font, "ENTER = jugar     ESC = salir", 22, {cx, 600.f}, cfg::kDorado, ui::Align::Center, true);
}

}  // namespace bm

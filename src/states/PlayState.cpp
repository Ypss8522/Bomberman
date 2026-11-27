#include "states/PlayState.hpp"
#include <cmath>
#include "app/Game.hpp"
#include "core/Config.hpp"
#include "states/MatchOverState.hpp"
#include "states/MenuState.hpp"
#include "ui/Ui.hpp"

namespace bm {

PlayState::PlayState(Game& game)
    : State(game),
      scoreboard_(bus_),
      feed_(bus_),
      input1_(InputHandler::wasd()),
      input2_(InputHandler::arrows()) {
    startRound();
}

void PlayState::startRound() {
    ++round_;
    endTimer_ = -1.f;
    roundWinner_ = -1;

    const std::vector<PlayerSpec> specs = {
        {0, "Alumno 1", cfg::kAlumno1, Point{1, 1}},
        {1, "Alumno 2", cfg::kAlumno2, Point{cfg::kCols - 2, cfg::kRows - 2}},
    };
    world_ = std::make_unique<World>(bus_, specs);
}

void PlayState::handleEvent(const sf::Event& e) {
    if (e.type != sf::Event::KeyPressed) return;

    if (e.key.code == sf::Keyboard::Escape) {
        game_.changeState<MenuState>();
        return;
    }
    if (e.key.code == sf::Keyboard::P) {
        paused_ = !paused_;
        return;
    }
    if (paused_) return;

    if (Player* p = world_->playerById(0)) input1_.onKeyPressed(e.key.code, *p, *world_);
    if (Player* p = world_->playerById(1)) input2_.onKeyPressed(e.key.code, *p, *world_);
}

void PlayState::update(float dt) {
    if (paused_) return;

    if (Player* p = world_->playerById(0)) input1_.applyHeld(*p, *world_);
    if (Player* p = world_->playerById(1)) input2_.applyHeld(*p, *world_);

    world_->update(dt);
    feed_.update(dt);

    if (endTimer_ < 0.f) {
        if (world_->isRoundOver()) {
            roundWinner_ = world_->winnerId();
            bus_.publish(RoundEnded{roundWinner_});  // el Scoreboard (observer) suma el punto
            endTimer_ = cfg::kRoundEndDelay;
        }
        return;
    }

    endTimer_ -= dt;
    if (endTimer_ <= 0.f) {
        for (int id = 0; id < 2; ++id) {
            if (scoreboard_.wins(id) >= cfg::kWinsNeeded) {
                game_.changeState<MatchOverState>(id);
                return;
            }
        }
        startRound();
    }
}

void PlayState::draw(sf::RenderTarget& t) {
    world_->draw(t);
    feed_.draw(t, game_.resources().font(), static_cast<float>(cfg::kWindowH) - 10.f);
    drawHud(t);

    if (paused_) {
        drawBanner(t, "PAUSA", "P = continuar     ESC = menu");
    } else if (endTimer_ >= 0.f) {
        drawBanner(t, roundWinner_ >= 0 ? "Ronda para Alumno " + std::to_string(roundWinner_ + 1) : "Empate",
                   "Siguiente ronda en un momento...");
    }
}

void PlayState::drawHud(sf::RenderTarget& t) const {
    sf::RectangleShape bar({static_cast<float>(cfg::kWindowW), static_cast<float>(cfg::kHudHeight)});
    bar.setFillColor(cfg::kGuindaOscuro);
    t.draw(bar);

    sf::RectangleShape line({static_cast<float>(cfg::kWindowW), 3.f});
    line.setPosition(0.f, static_cast<float>(cfg::kHudHeight) - 3.f);
    line.setFillColor(cfg::kDorado);
    t.draw(line);

    drawPlayerPanel(t, 0, 14.f, ui::Align::Left);
    drawPlayerPanel(t, 1, static_cast<float>(cfg::kWindowW) - 14.f, ui::Align::Right);

    ui::drawLogo(t, game_.resources(), {static_cast<float>(cfg::kWindowW) / 2.f, 34.f}, 54.f);
    ui::drawText(t, game_.resources().font(), "Ronda " + std::to_string(round_), 13,
                 {static_cast<float>(cfg::kWindowW) / 2.f, 56.f}, cfg::kBlanco, ui::Align::Center);
}

void PlayState::drawPlayerPanel(sf::RenderTarget& t, int id, float x, ui::Align align) const {
    const Player* p = world_->playerById(id);
    if (!p) return;
    const sf::Font* font = game_.resources().font();

    const sf::Color color = id == 0 ? cfg::kAlumno1 : cfg::kAlumno2;
    const std::string name = p->isAlive() ? p->name() : p->name() + " (fuera)";
    ui::drawText(t, font, name, 18, {x, 6.f}, p->isAlive() ? color : sf::Color(150, 140, 140), align, true);

    const auto& s = p->stats();
    const int speedLevel = static_cast<int>(std::lround((s.speed - cfg::kBaseSpeed) / cfg::kSpeedStep));
    const std::string stats = "Bombas " + std::to_string(s.maxBombs) + "   Alcance " + std::to_string(s.range) +
                              "   Vel +" + std::to_string(speedLevel);
    ui::drawText(t, font, stats, 13, {x, 32.f}, cfg::kBlanco, align);

    // Rondas ganadas: círculos dorados
    const float r = 6.f;
    for (int i = 0; i < cfg::kWinsNeeded; ++i) {
        sf::CircleShape pip(r);
        pip.setOutlineThickness(2.f);
        pip.setOutlineColor(cfg::kDorado);
        pip.setFillColor(i < scoreboard_.wins(id) ? cfg::kDorado : sf::Color::Transparent);
        const float off = static_cast<float>(i) * (2.f * r + 8.f);
        pip.setPosition(align == ui::Align::Left ? x + off : x - 2.f * r - off, 52.f);
        t.draw(pip);
    }
}

void PlayState::drawBanner(sf::RenderTarget& t, const std::string& title, const std::string& subtitle) const {
    const float w = static_cast<float>(cfg::kWindowW);
    sf::RectangleShape shade({w, static_cast<float>(cfg::kRows * cfg::kTile)});
    shade.setPosition(0.f, static_cast<float>(cfg::kHudHeight));
    shade.setFillColor(sf::Color(0, 0, 0, 150));
    t.draw(shade);

    const sf::Font* font = game_.resources().font();
    const float cy = static_cast<float>(cfg::kHudHeight) + static_cast<float>(cfg::kRows * cfg::kTile) / 2.f;
    ui::drawText(t, font, title, 44, {w / 2.f, cy - 50.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font, subtitle, 20, {w / 2.f, cy + 14.f}, cfg::kBlanco, ui::Align::Center);
}

}  // namespace bm

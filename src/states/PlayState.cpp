#include "states/PlayState.hpp"
#include <cmath>
#include <vector>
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
    shop_.open(true, false, "Ronda 1 — Compra tus primeras cartas especiales con 5 monedas");
}

void PlayState::startRound() {
    ++round_;
    endTimer_ = -1.f;
    roundWinner_ = -1;

    const std::vector<PlayerSpec> specs = {
        {0, "Alumno 1", cfg::kAlumno1, Point{1, 1}, loadouts_[0]},
        {1, "Alumno 2", cfg::kAlumno2, Point{cfg::kCols - 2, cfg::kRows - 2}, loadouts_[1]},
    };
    world_ = std::make_unique<World>(bus_, specs);
}

void PlayState::syncLoadoutsFromWorld() {
    if (!world_) return;
    for (int id = 0; id < 2; ++id) {
        if (const Player* p = world_->playerById(id)) {
            PlayerLoadout& l = loadouts_[static_cast<std::size_t>(id)];
            l.coins = p->coins();
            if (p->hasClockBomb()) l.clockBomb = true;
            if (p->hasHomingBomb()) l.homingBomb = true;
            if (p->hasPiercingFlame()) l.piercingFlame = true;
            if (p->hasGhostStep()) l.ghostStep = true;
        }
    }
}

void PlayState::awardRoundCoins(int winnerId) {
    syncLoadoutsFromWorld();
    if (winnerId >= 0 && winnerId < 2) {
        loadouts_[static_cast<std::size_t>(winnerId)].coins += cfg::kWinRoundCoins;
        loadouts_[static_cast<std::size_t>(1 - winnerId)].coins += cfg::kLoseRoundCoins;
    } else {
        loadouts_[0].coins += cfg::kLoseRoundCoins;
        loadouts_[1].coins += cfg::kLoseRoundCoins;
    }
}

void PlayState::handleEvent(const sf::Event& e) {
    if (shop_.isOpen()) {
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) {
            if (shop_.isMidRound()) {
                shop_.close();
            } else {
                game_.changeState<MenuState>();
            }
            return;
        }
        std::array<Player*, 2> live{world_->playerById(0), world_->playerById(1)};
        shop_.handleEvent(e, loadouts_, live, bus_);
        if (!shop_.isOpen() && !shop_.isMidRound()) {
            // Al iniciar ronda desde la tienda pre-ronda, aplicamos cualquier compra hecha en loadouts_
            for (int id = 0; id < 2; ++id) {
                if (Player* p = world_->playerById(id)) {
                    p->applyLoadout(loadouts_[static_cast<std::size_t>(id)], true);
                }
            }
        }
        return;
    }

    if (e.type != sf::Event::KeyPressed) return;

    if (e.key.code == sf::Keyboard::Escape) {
        game_.changeState<MenuState>();
        return;
    }
    if (e.key.code == sf::Keyboard::P) {
        paused_ = !paused_;
        return;
    }
    if (e.key.code == sf::Keyboard::T && endTimer_ < 0.f) {
        syncLoadoutsFromWorld();
        shop_.open(false, true, "Tienda en partida (Pausa) — Pulsa T o ESC para volver");
        return;
    }
    if (paused_) return;

    if (Player* p = world_->playerById(0)) input1_.onKeyPressed(e.key.code, *p, *world_);
    if (Player* p = world_->playerById(1)) input2_.onKeyPressed(e.key.code, *p, *world_);
}

void PlayState::update(float dt) {
    hudAnim_ += dt;
    if (shop_.isOpen()) {
        shop_.update(dt);
        feed_.update(dt);
        return;
    }
    if (paused_) return;

    if (Player* p = world_->playerById(0)) input1_.applyHeld(*p, *world_);
    if (Player* p = world_->playerById(1)) input2_.applyHeld(*p, *world_);

    world_->update(dt);
    feed_.update(dt);

    if (endTimer_ < 0.f) {
        if (world_->isRoundOver()) {
            roundWinner_ = world_->winnerId();
            bus_.publish(RoundEnded{roundWinner_});  // el Scoreboard (observer) suma el punto
            awardRoundCoins(roundWinner_);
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
        const std::string sub = "Ronda " + std::to_string(round_) + " — Ganador anterior +" +
                                std::to_string(cfg::kWinRoundCoins) + " mon., rival +" +
                                std::to_string(cfg::kLoseRoundCoins) + " mon.";
        shop_.open(false, false, sub);
    }
}

void PlayState::draw(sf::RenderTarget& t) {
    world_->draw(t);
    feed_.draw(t, game_.resources().font(), static_cast<float>(cfg::kWindowH) - 10.f);
    drawHud(t);

    if (shop_.isOpen()) {
        shop_.draw(t, game_.resources().font(), loadouts_, game_.mousePos());
        return;
    }

    if (paused_) {
        drawBanner(t, "PAUSA", "P = continuar     T = tienda     ESC = menu");
    } else if (endTimer_ >= 0.f) {
        drawBanner(t, roundWinner_ >= 0 ? "Ronda para Alumno " + std::to_string(roundWinner_ + 1) : "Empate",
                   "Abriendo tienda para la siguiente ronda...");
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

    const float cx = static_cast<float>(cfg::kWindowW) / 2.f;
    ui::drawLogo(t, game_.resources(), {cx, 28.f}, 46.f);
    ui::drawText(t, game_.resources().font(), "Ronda " + std::to_string(round_) + "  |  [T] Tienda", 12,
                 {cx, 55.f}, cfg::kBlanco, ui::Align::Center, true);
}

void PlayState::drawPlayerPanel(sf::RenderTarget& t, int id, float x, ui::Align align) const {
    const Player* p = world_->playerById(id);
    if (!p) return;
    const sf::Font* font = game_.resources().font();

    const sf::Color color = id == 0 ? cfg::kAlumno1 : cfg::kAlumno2;
    const std::string name = p->isAlive() ? p->name() : p->name() + " (fuera)";
    ui::drawText(t, font, name, 17, {x, 5.f}, p->isAlive() ? color : sf::Color(150, 140, 140), align, true);

    // Monedas al lado del nombre
    const float coinX = (align == ui::Align::Left) ? (x + 122.f) : (x - 148.f);
    ui::drawCoinIcon(t, font, {coinX, 15.f}, 8.5f, hudAnim_, 1);
    ui::drawText(t, font, std::to_string(p->coins()), 15, {coinX + 14.f, 5.f}, cfg::kDorado, ui::Align::Left, true);

    const auto& s = p->stats();
    const int speedLevel = static_cast<int>(std::lround((s.speed - cfg::kBaseSpeed) / cfg::kSpeedStep));
    const std::string stats = "Bombas " + std::to_string(s.maxBombs) + "   Alcance " + std::to_string(s.range) +
                              "   Vel +" + std::to_string(speedLevel);
    ui::drawText(t, font, stats, 12, {x, 29.f}, cfg::kBlanco, align);

    // Rondas ganadas: círculos dorados
    const float r = 5.5f;
    for (int i = 0; i < cfg::kWinsNeeded; ++i) {
        sf::CircleShape pip(r);
        pip.setOutlineThickness(2.f);
        pip.setOutlineColor(cfg::kDorado);
        pip.setFillColor(i < scoreboard_.wins(id) ? cfg::kDorado : sf::Color::Transparent);
        const float off = static_cast<float>(i) * (2.f * r + 6.f);
        pip.setPosition(align == ui::Align::Left ? x + off : x - 2.f * r - off, 54.f);
        t.draw(pip);
    }

    // Etiquetas de poderes especiales activos
    std::string perks;
    if (p->hasClockBomb()) perks += (id == 0 ? "[Reloj:E] " : "[Reloj:Shift/M] ");
    if (p->hasHomingBomb()) perks += "[Sabueso] ";
    if (p->hasPiercingFlame()) perks += "[Perforante] ";
    if (p->hasGhostStep()) perks += "[Fantasma] ";
    if (!perks.empty()) {
        const float pipsWidth = static_cast<float>(cfg::kWinsNeeded) * (2.f * r + 6.f) + 8.f;
        const float perkX = (align == ui::Align::Left) ? (x + pipsWidth) : (x - pipsWidth);
        ui::drawText(t, font, perks, 11, {perkX, 52.f}, sf::Color(150, 235, 255), align, true);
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

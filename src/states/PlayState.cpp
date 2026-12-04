#include "states/PlayState.hpp"
#include <algorithm>
#include <cmath>
#include <variant>
#include <vector>
#include "app/Game.hpp"
#include "core/Config.hpp"
#include "states/MatchOverState.hpp"
#include "states/MenuState.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

sf::Color playerColor(int id) {
    switch (id) {
        case 0: return cfg::kAlumno1;
        case 1: return cfg::kAlumno2;
        case 2: return cfg::kAlumno3;
        default: return cfg::kAlumno4;
    }
}

Point playerSpawn(int id) {
    switch (id) {
        case 0: return {1, 1};
        case 1: return {cfg::kCols - 2, cfg::kRows - 2};
        case 2: return {cfg::kCols - 2, 1};
        default: return {1, cfg::kRows - 2};
    }
}

}  // namespace

PlayState::PlayState(Game& game, MatchConfig config)
    : State(game),
      config_(config),
      scoreboard_(bus_),
      feed_(bus_),
      fx_(bus_),
      soundObs_(bus_, game.sfx()),
      tipSub_(bus_.subscribe([this](const GameEvent& ev) {
          std::visit(Overloaded{
                         [this](const PowerUpCollected& p) {
                             if (!isHumanPlayer(p.player)) return;
                             const std::string tip = HelpOverlay::tipForPickup(p.name);
                             if (!tip.empty() && shownTips_.insert(p.name).second) {
                                 tipText_ = tip;
                                 tipTimer_ = 4.8f;
                             }
                         },
                         [](const auto&) {}},
                     ev);
      })),
      stage_(StageFactory::create(config_.stage)),
      inputs_{InputHandler::wasd(), InputHandler::arrows(), InputHandler::ijkl(), InputHandler::numpad()} {
    config_.players = std::clamp(config_.players, 2, cfg::kMaxPlayers);
    for (int i = 0; i < cfg::kMaxPlayers; ++i) {
        names_[static_cast<std::size_t>(i)] =
            isHumanPlayer(i) ? ("Jugador " + std::to_string(i + 1)) : ("IA " + std::to_string(i + 1));
    }
    feed_.setNames(names_);
    game_.music().playStage(StageFactory::toIndex(config_.stage) + 1);
    startRound();
}

void PlayState::startRound() {
    ++round_;
    countdownTimer_ = 3.0f;
    goBannerTimer_ = 0.f;
    endTimer_ = -1.f;
    roundWinner_ = -1;
    for (auto& b : bots_) b.reset();
    fx_.clear();
    stage_->reset();
    game_.sfx().play(SfxId::CountdownTick, 0.9f);

    std::vector<PlayerSpec> specs;
    specs.reserve(static_cast<std::size_t>(config_.players));
    for (int id = 0; id < config_.players; ++id) {
        specs.push_back({id, names_[static_cast<std::size_t>(id)], playerColor(id), playerSpawn(id),
                         loadouts_[static_cast<std::size_t>(id)]});
    }
    world_ = std::make_unique<World>(bus_, specs, unlocked_, stage_->theme(), stage_->iceFloor());
}

void PlayState::syncCoinsFromWorld() {
    if (!world_) return;
    for (int id = 0; id < config_.players; ++id) {
        if (const Player* p = world_->playerById(id)) {
            loadouts_[static_cast<std::size_t>(id)].coins = p->coins();
        }
    }
}

void PlayState::awardRoundCoins(int winnerId) {
    syncCoinsFromWorld();
    for (int id = 0; id < config_.players; ++id) {
        const int bonus = (winnerId >= 0 && id == winnerId) ? cfg::kWinRoundCoins : cfg::kLoseRoundCoins;
        loadouts_[static_cast<std::size_t>(id)].coins += bonus;
    }
}

void PlayState::handleEvent(const sf::Event& e) {
    if (help_.isOpen()) {
        help_.handleEvent(e);
        if (!help_.isOpen()) game_.sfx().play(SfxId::UiMove);
        return;
    }

    if (shop_.isOpen()) {
        shop_.handleEvent(e, &loadouts_, &unlocked_, world_.get(), &bus_);
        return;
    }

    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mp(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y));
        if (helpButtonRect().contains(mp)) {
            game_.sfx().play(SfxId::UiConfirm);
            help_.open();
        }
        return;
    }

    if (e.type != sf::Event::KeyPressed) return;

    if (e.key.code == sf::Keyboard::Escape) {
        game_.changeState<MenuState>();
        return;
    }
    if (e.key.code == sf::Keyboard::H || e.key.code == sf::Keyboard::F1) {
        game_.sfx().play(SfxId::UiConfirm);
        help_.open();
        return;
    }
    if (countdownTimer_ > 0.f) return;

    if (e.key.code == sf::Keyboard::P) {
        paused_ = !paused_;
        return;
    }
    if (e.key.code == sf::Keyboard::T && endTimer_ < 0.f) {
        syncCoinsFromWorld();
        const int humanBuyers = config_.vsAI ? 1 : config_.players;
        shop_.open(AlmanacView::Mode::Shop, humanBuyers);
        return;
    }
    if (paused_) return;

    for (int id = 0; id < config_.players; ++id) {
        if (!isHumanPlayer(id)) continue;
        if (Player* p = world_->playerById(id)) {
            inputs_[static_cast<std::size_t>(id)].onKeyPressed(e.key.code, *p, *world_);
        }
    }
}

void PlayState::update(float dt) {
    hudAnim_ += dt;
    if (help_.isOpen()) {
        help_.update(dt);
        return;
    }
    if (shop_.isOpen()) {
        shop_.update(dt);
        feed_.update(dt);
        return;
    }
    if (paused_) return;

    if (tipTimer_ > 0.f) tipTimer_ = std::max(0.f, tipTimer_ - dt);

    if (countdownTimer_ > 0.f) {
        const int prevCount = static_cast<int>(std::ceil(countdownTimer_));
        countdownTimer_ -= dt;
        if (countdownTimer_ <= 0.f) {
            countdownTimer_ = 0.f;
            goBannerTimer_ = 0.65f;
            game_.sfx().play(SfxId::CountdownGo, 1.0f);
            if (round_ == 1 && tipText_.empty()) {
                tipText_ = "Tip: Pulsa [?] o H en cualquier momento para ver tus poderes y controles";
                tipTimer_ = 4.2f;
            }
        } else if (static_cast<int>(std::ceil(countdownTimer_)) < prevCount) {
            game_.sfx().play(SfxId::CountdownTick, 0.9f);
        }
        return;
    }

    if (goBannerTimer_ > 0.f) goBannerTimer_ = std::max(0.f, goBannerTimer_ - dt);

    for (int id = 0; id < config_.players; ++id) {
        Player* p = world_->playerById(id);
        if (!p) continue;
        if (isHumanPlayer(id)) {
            inputs_[static_cast<std::size_t>(id)].applyHeld(*p, *world_);
        } else {
            bots_[static_cast<std::size_t>(id)].update(dt, *p, *world_, stage_->isPlayerFrozen(id));
        }
    }

    world_->update(dt);
    if (endTimer_ < 0.f) stage_->update(dt, *world_);
    fx_.update(dt);
    feed_.update(dt);

    if (endTimer_ < 0.f) {
        if (world_->isRoundOver()) {
            ++played_;
            roundWinner_ = world_->winnerId();
            bus_.publish(RoundEnded{roundWinner_});
            awardRoundCoins(roundWinner_);
            endTimer_ = cfg::kRoundEndDelay;
        }
        return;
    }

    endTimer_ -= dt;
    if (endTimer_ <= 0.f) {
        int bestWins = -1;
        int secondWins = 0;
        int leaders = 0;
        int leaderId = 0;
        for (int id = 0; id < config_.players; ++id) {
            const int w = scoreboard_.wins(id);
            if (w > bestWins) {
                secondWins = std::max(0, bestWins);
                bestWins = w;
                leaders = 1;
                leaderId = id;
            } else if (w == bestWins) {
                ++leaders;
                secondWins = bestWins;
            } else if (w > secondWins) {
                secondWins = w;
            }
        }

        const int remaining = std::max(0, config_.rounds - played_);
        if (leaders == 1 && bestWins > secondWins + remaining) {
            game_.changeState<MatchOverState>(config_, leaderId, names_[static_cast<std::size_t>(leaderId)],
                                              playerColor(leaderId));
            return;
        }

        startRound();
    }
}

void PlayState::draw(sf::RenderTarget& t) {
    world_->draw(t);
    stage_->drawOver(t, *world_, game_.resources().font());
    fx_.draw(t, game_.resources().font());
    feed_.draw(t, game_.resources().font(), static_cast<float>(cfg::kWindowH) - 10.f);
    drawHud(t);

    if (tipTimer_ > 0.f && !tipText_.empty() && !help_.isOpen() && !shop_.isOpen() && !paused_) {
        const float w = static_cast<float>(cfg::kWindowW);
        const float alphaF = std::min(1.f, tipTimer_ / 0.6f);
        const auto a = static_cast<sf::Uint8>(235.f * alphaF);
        const float bw = 640.f;
        sf::RectangleShape pill({bw, 34.f});
        pill.setPosition((w - bw) * 0.5f, static_cast<float>(cfg::kHudHeight) + 10.f);
        pill.setFillColor(sf::Color(28, 14, 24, a));
        pill.setOutlineThickness(1.8f);
        pill.setOutlineColor(sf::Color(cfg::kDorado.r, cfg::kDorado.g, cfg::kDorado.b, a));
        t.draw(pill);
        ui::drawText(t, game_.resources().font(), tipText_, 14,
                     {w * 0.5f, static_cast<float>(cfg::kHudHeight) + 18.f},
                     sf::Color(cfg::kDorado.r, cfg::kDorado.g, cfg::kDorado.b, a), ui::Align::Center, true);
    }

    if (help_.isOpen()) {
        help_.draw(t, game_.resources().font(), *world_, stage_->name(), stage_->description(), config_.vsAI,
                   config_.players, game_.mousePos());
        return;
    }

    if (shop_.isOpen()) {
        shop_.draw(t, game_.resources().font(), &loadouts_, &unlocked_, game_.mousePos());
        return;
    }

    if (paused_) {
        drawBanner(t, "PAUSA", "P = continuar  |  H = ayuda  |  T = tienda  |  F10 = audio  |  F11 = pantalla  |  ESC = menu");
    } else if (countdownTimer_ > 0.f) {
        drawCountdown(t);
    } else if (goBannerTimer_ > 0.f) {
        const float alphaF = std::clamp(goBannerTimer_ / 0.65f, 0.f, 1.f);
        const auto a = static_cast<sf::Uint8>(255.f * alphaF);
        const float w = static_cast<float>(cfg::kWindowW);
        const float cy = static_cast<float>(cfg::kHudHeight) + static_cast<float>(cfg::kRows * cfg::kTile) / 2.f;
        ui::drawText(t, game_.resources().font(), "¡YA!", 74, {w / 2.f + 3.f, cy - 45.f + 3.f},
                     sf::Color(0, 0, 0, a), ui::Align::Center, true);
        ui::drawText(t, game_.resources().font(), "¡YA!", 74, {w / 2.f, cy - 45.f},
                     sf::Color(cfg::kDorado.r, cfg::kDorado.g, cfg::kDorado.b, a), ui::Align::Center, true);
    } else if (endTimer_ >= 0.f) {
        const std::string title =
            (roundWinner_ >= 0 && roundWinner_ < config_.players)
                ? ("Ronda para " + names_[static_cast<std::size_t>(roundWinner_)])
                : "Empate";
        drawBanner(t, title, "Siguiente ronda en un momento...");
    }
}

sf::FloatRect PlayState::helpButtonRect() {
    const float cx = static_cast<float>(cfg::kWindowW) * 0.5f;
    return {cx + 22.f, 10.f, 32.f, 32.f};
}

void PlayState::drawHud(sf::RenderTarget& t) const {
    const float w = static_cast<float>(cfg::kWindowW);
    sf::RectangleShape bar({w, static_cast<float>(cfg::kHudHeight)});
    bar.setFillColor(cfg::kGuindaOscuro);
    t.draw(bar);

    sf::RectangleShape line({w, 3.f});
    line.setPosition(0.f, static_cast<float>(cfg::kHudHeight) - 3.f);
    line.setFillColor(cfg::kDorado);
    t.draw(line);

    const bool compact = config_.players >= 3;
    if (!compact) {
        drawPlayerPanel(t, 0, 16.f, ui::Align::Left, false);
        drawPlayerPanel(t, 1, w - 16.f, ui::Align::Right, false);
    } else {
        drawPlayerPanel(t, 0, 16.f, ui::Align::Left, true);
        drawPlayerPanel(t, 1, w - 16.f, ui::Align::Right, true);
        if (config_.players >= 3) drawPlayerPanel(t, 2, 276.f, ui::Align::Left, true);
        if (config_.players >= 4) drawPlayerPanel(t, 3, w - 276.f, ui::Align::Right, true);
    }

    const float cx = w * 0.5f;
    ui::drawLogo(t, game_.resources(), {cx - 10.f, 27.f}, 42.f);

    const sf::FloatRect hr = helpButtonRect();
    const sf::Vector2i mpRaw = game_.mousePos();
    const bool hovered = hr.contains(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));
    const float rad = hr.width * 0.5f;
    sf::CircleShape helpBtn(rad);
    helpBtn.setPosition(hr.left, hr.top);
    helpBtn.setFillColor((hovered || help_.isOpen()) ? cfg::kGuinda : sf::Color(48, 16, 30));
    helpBtn.setOutlineThickness(2.f);
    helpBtn.setOutlineColor(cfg::kDorado);
    t.draw(helpBtn);
    ui::drawText(t, game_.resources().font(), "?", 19, {hr.left + rad, hr.top + 3.f}, cfg::kDorado,
                 ui::Align::Center, true);

    const std::string roundStr = (round_ > config_.rounds)
                                     ? "Desempate"
                                     : ("Ronda " + std::to_string(round_) + "/" + std::to_string(config_.rounds));
    ui::drawText(t, game_.resources().font(), roundStr + " | [T] | [H]", 12, {cx, 56.f}, cfg::kBlanco,
                 ui::Align::Center, true);
}

void PlayState::drawPlayerPanel(sf::RenderTarget& t, int id, float x, ui::Align align, bool compact) const {
    const Player* p = world_->playerById(id);
    if (!p) return;
    const sf::Font* font = game_.resources().font();

    if (fx_.hudFlash(id) > 0.f) {
        const float a = std::clamp(fx_.hudFlash(id) / 0.8f, 0.f, 1.f);
        const sf::Color fc = fx_.hudFlashColor(id);
        const float fw = compact ? 250.f : 340.f;
        sf::RectangleShape flash({fw, static_cast<float>(cfg::kHudHeight - 8)});
        flash.setPosition(align == ui::Align::Left ? (x - 8.f) : (x - fw + 8.f), 4.f);
        flash.setFillColor(sf::Color(fc.r, fc.g, fc.b, static_cast<sf::Uint8>(90.f * a)));
        flash.setOutlineThickness(2.f);
        flash.setOutlineColor(sf::Color(fc.r, fc.g, fc.b, static_cast<sf::Uint8>(255.f * a)));
        t.draw(flash);
    }

    const sf::Color color = playerColor(id);
    const std::string name = p->isAlive() ? p->name() : p->name() + " (X)";
    ui::drawText(t, font, name, compact ? 15u : 18u, {x, 5.f},
                 p->isAlive() ? color : sf::Color(150, 140, 140), align, true);

    const float coinX = compact
                            ? ((align == ui::Align::Left) ? (x + 112.f) : (x - 134.f))
                            : ((align == ui::Align::Left) ? (x + 132.f) : (x - 158.f));
    ui::drawCoinIcon(t, font, {coinX, 15.f}, compact ? 7.5f : 9.f, hudAnim_, 1);
    ui::drawText(t, font, std::to_string(p->coins()), compact ? 14u : 16u, {coinX + 12.f, 4.f}, cfg::kDorado,
                 ui::Align::Left, true);

    const auto& s = p->stats();
    const int speedLevel = static_cast<int>(std::lround((s.speed - cfg::kBaseSpeed) / cfg::kSpeedStep));
    const std::string stats =
        compact ? ("B" + std::to_string(s.maxBombs) + " A" + std::to_string(s.range) + " V+" +
                   std::to_string(speedLevel))
                : ("Bombas " + std::to_string(s.maxBombs) + "   Alcance " + std::to_string(s.range) + "   Vel +" +
                   std::to_string(speedLevel));
    ui::drawText(t, font, stats, compact ? 11u : 13u, {x, 28.f}, cfg::kBlanco, align);

    const int pipCount = config_.rounds / 2 + 1;
    const float r = compact ? 4.8f : 5.8f;
    const float spacing = compact ? 4.f : 6.f;
    for (int i = 0; i < pipCount; ++i) {
        sf::CircleShape pip(r);
        pip.setOutlineThickness(1.8f);
        pip.setOutlineColor(cfg::kDorado);
        pip.setFillColor(i < scoreboard_.wins(id) ? cfg::kDorado : sf::Color::Transparent);
        const float off = static_cast<float>(i) * (2.f * r + spacing);
        pip.setPosition(align == ui::Align::Left ? x + off : x - 2.f * r - off, 54.f);
        t.draw(pip);
    }

    std::string perks;
    if (compact) {
        if (p->hasKick()) perks += "[Pat]";
        if (p->hasClockBomb()) perks += "[Rel]";
        if (p->hasHomingBomb()) perks += "[Sab]";
        if (p->hasPiercingFlame()) perks += "[Per]";
        if (p->hasGhostStep()) perks += "[Fan]";
    } else {
        if (p->hasKick()) perks += "[Patada] ";
        if (p->hasClockBomb()) perks += (id == 0 ? "[Reloj:E] " : "[Reloj] ");
        if (p->hasHomingBomb()) perks += "[Sabueso] ";
        if (p->hasPiercingFlame()) perks += "[Perforante] ";
        if (p->hasGhostStep()) perks += "[Fantasma] ";
    }
    if (!perks.empty()) {
        const float pipsWidth = static_cast<float>(pipCount) * (2.f * r + spacing) + 6.f;
        const float perkX = (align == ui::Align::Left) ? (x + pipsWidth) : (x - pipsWidth);
        ui::drawText(t, font, perks, compact ? 10u : 12u, {perkX, 52.f}, sf::Color(150, 235, 255), align, true);
    }
}

void PlayState::drawCountdown(sf::RenderTarget& t) const {
    const float w = static_cast<float>(cfg::kWindowW);
    const float boardH = static_cast<float>(cfg::kRows * cfg::kTile);
    const float cx = w / 2.f;
    const float cy = static_cast<float>(cfg::kHudHeight) + boardH / 2.f;

    sf::RectangleShape shade({w, boardH});
    shade.setPosition(0.f, static_cast<float>(cfg::kHudHeight));
    shade.setFillColor(sf::Color(10, 6, 12, 135));
    t.draw(shade);

    const int count = std::max(1, static_cast<int>(std::ceil(countdownTimer_)));
    const float frac = countdownTimer_ - std::floor(countdownTimer_);
    const float pulse = 1.f + 0.14f * std::sin(frac * 3.14159f);
    const float radius = 74.f * pulse;

    sf::CircleShape ring(radius);
    ring.setOrigin(radius, radius);
    ring.setPosition(cx, cy);
    ring.setFillColor(sf::Color(84, 12, 28, 230));
    ring.setOutlineThickness(4.f);
    ring.setOutlineColor(cfg::kDorado);
    t.draw(ring);

    const sf::Font* font = game_.resources().font();
    const std::string title =
        (round_ > config_.rounds) ? "DESEMPATE" : ("RONDA " + std::to_string(round_));
    ui::drawText(t, font, title, 24, {cx, cy - 122.f}, cfg::kBlanco, ui::Align::Center, true);
    ui::drawText(t, font, std::to_string(count), 74, {cx, cy - 48.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font, stage_->name(), 20, {cx, cy + 96.f}, cfg::kBlanco, ui::Align::Center, true);
}

void PlayState::drawBanner(sf::RenderTarget& t, const std::string& title, const std::string& subtitle) const {
    const float w = static_cast<float>(cfg::kWindowW);
    sf::RectangleShape shade({w, static_cast<float>(cfg::kRows * cfg::kTile)});
    shade.setPosition(0.f, static_cast<float>(cfg::kHudHeight));
    shade.setFillColor(sf::Color(0, 0, 0, 150));
    t.draw(shade);

    const sf::Font* font = game_.resources().font();
    const float cy = static_cast<float>(cfg::kHudHeight) + static_cast<float>(cfg::kRows * cfg::kTile) / 2.f;
    ui::drawText(t, font, title, 46, {w / 2.f, cy - 52.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font, subtitle, 20, {w / 2.f, cy + 14.f}, cfg::kBlanco, ui::Align::Center);
}

}  // namespace bm

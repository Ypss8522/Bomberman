#include "states/TutorialState.hpp"
#include <algorithm>
#include <variant>
#include <vector>
#include "app/Game.hpp"
#include "game/Map.hpp"
#include "states/MatchSetupState.hpp"
#include "states/MenuState.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

constexpr int kTotalSteps = 4;

std::vector<std::string> makeBlankArena(int x0, int y0, int x1, int y1) {
    std::vector<std::string> grid(static_cast<std::size_t>(cfg::kRows),
                                  std::string(static_cast<std::size_t>(cfg::kCols), '#'));
    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            grid[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] = '.';
        }
    }
    return grid;
}

std::string stepTitle(int step) {
    switch (step) {
        case 0: return "Paso 1/4: Moverte y romper libros";
        case 1: return "Paso 2/4: Monedas, Poderes y Tienda [T]";
        case 2: return "Paso 3/4: Empujar bombas (Patada)";
        default: return "Paso 4/4: Bomba Reloj [E] y Escudo";
    }
}

std::string stepInstruction(int step) {
    switch (step) {
        case 0:
            return "Muevete con W A S D, coloca una bomba con ESPACIO y cubrete tras un muro (#) para romper un libro.";
        case 1:
            return "Recoge la Patada (bota verde) y al menos 2 monedas. Puedes pulsar [T] para mirar el Almanaque.";
        case 2:
            return "Pon una bomba en el pasillo y camina hacia ella para PATEARLA y destruir los libros del fondo.";
        default:
            return "Recoge la Bomba Reloj (azul) y el Escudo, pon una bomba con ESPACIO y detonalo pulsando E!";
    }
}

}  // namespace

TutorialState::TutorialState(Game& game)
    : State(game),
      feed_(bus_),
      fx_(bus_),
      soundObs_(bus_, game.sfx()),
      sub_(bus_.subscribe([this](const GameEvent& ev) {
          std::visit(Overloaded{
                         [this](const BlockDestroyed&) { ++blocksDestroyed_; },
                         [this](const CoinCollected&) { ++coinsCollected_; },
                         [this](const BombKicked&) { bombKicked_ = true; },
                         [this](const BombExploded&) { ++bombsExploded_; },
                         [](const auto&) {}},
                     ev);
      })),
      input_(InputHandler::wasd()) {
    feed_.setNames({"Alumno", "J2", "J3", "J4"});
    game_.music().playStage(1);
    loadStep(0);
}

void TutorialState::loadStep(int stepIdx) {
    step_ = std::clamp(stepIdx, 0, kTotalSteps - 1);
    completedAll_ = false;
    stepDone_ = false;
    stepAdvanceTimer_ = 0.f;
    respawnTimer_ = -1.f;
    blocksDestroyed_ = 0;
    coinsCollected_ = 0;
    bombsExploded_ = 0;
    bombKicked_ = false;
    fx_.clear();

    std::vector<std::string> layout;
    Point spawn{6, 7};

    if (step_ == 0) {
        layout = makeBlankArena(5, 5, 17, 9);
        layout[6][8] = '#';
        layout[8][8] = '#';
        layout[6][12] = '+';
        layout[7][12] = '+';
        layout[8][12] = '+';
    } else if (step_ == 1) {
        layout = makeBlankArena(5, 5, 17, 9);
        layout[6][11] = '#';
        layout[8][11] = '#';
        layout[7][15] = '+';
    } else if (step_ == 2) {
        layout = makeBlankArena(5, 5, 17, 9);
        // Nichos seguros arriba/abajo al inicio para esquivar tras patear
        layout[5][7] = '#';
        layout[5][9] = '#';
        layout[9][7] = '#';
        layout[9][9] = '#';
        layout[6][15] = '+';
        layout[7][15] = '+';
        layout[8][15] = '+';
        layout[7][16] = '+';
    } else {
        layout = makeBlankArena(5, 5, 17, 9);
        layout[6][9] = '#';
        layout[8][9] = '#';
        layout[6][14] = '+';
        layout[7][14] = '+';
        layout[8][14] = '+';
    }

    const std::vector<PlayerSpec> specs = {{0, "Alumno", cfg::kAlumno1, spawn, loadouts_[0]}};
    world_ = std::make_unique<World>(bus_, Map::fromLayout(layout), specs, unlocked_, false);
    world_->setBlockDropsEnabled(false);

    Player* p = world_->playerById(0);
    if (step_ == 1) {
        world_->spawnPowerUp({9, 7}, PowerUpType::Kick);
        world_->spawnPowerUp({13, 7}, PowerUpType::Range);
        world_->spawnCoin({10, 6}, 1);
        world_->spawnCoin({10, 8}, 1);
        world_->spawnCoin({12, 7}, 2);
    } else if (step_ == 2) {
        if (p) {
            p->grantKick();
            p->increaseBombs();
        }
    } else if (step_ == 3) {
        world_->spawnPowerUp({8, 7}, PowerUpType::ClockBomb);
        world_->spawnPowerUp({10, 7}, PowerUpType::Shield);
        if (p) p->increaseRange();
    }
}

sf::FloatRect TutorialState::helpButtonRect() {
    return {static_cast<float>(cfg::kWindowW) - 344.f, 22.f, 36.f, 36.f};
}

sf::FloatRect TutorialState::resetButtonRect() {
    return {static_cast<float>(cfg::kWindowW) - 298.f, 22.f, 92.f, 36.f};
}

sf::FloatRect TutorialState::nextButtonRect() {
    return {static_cast<float>(cfg::kWindowW) - 198.f, 22.f, 92.f, 36.f};
}

sf::FloatRect TutorialState::menuButtonRect() {
    return {static_cast<float>(cfg::kWindowW) - 98.f, 22.f, 84.f, 36.f};
}

sf::FloatRect TutorialState::finishPlayRect() {
    const float cx = static_cast<float>(cfg::kWindowW) * 0.5f;
    return {cx - 230.f, 490.f, 215.f, 52.f};
}

sf::FloatRect TutorialState::finishMenuRect() {
    const float cx = static_cast<float>(cfg::kWindowW) * 0.5f;
    return {cx + 15.f, 490.f, 215.f, 52.f};
}

void TutorialState::handleEvent(const sf::Event& e) {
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
        if (completedAll_) {
            if (finishPlayRect().contains(mp)) {
                game_.sfx().play(SfxId::UiConfirm);
                game_.changeState<MatchSetupState>();
            } else if (finishMenuRect().contains(mp)) {
                game_.sfx().play(SfxId::UiConfirm);
                game_.changeState<MenuState>();
            }
            return;
        }
        if (helpButtonRect().contains(mp)) {
            game_.sfx().play(SfxId::UiConfirm);
            help_.open();
            return;
        }
        if (resetButtonRect().contains(mp)) {
            game_.sfx().play(SfxId::UiMove);
            loadStep(step_);
            return;
        }
        if (nextButtonRect().contains(mp)) {
            game_.sfx().play(SfxId::UiConfirm);
            if (step_ + 1 < kTotalSteps) loadStep(step_ + 1);
            else completedAll_ = true;
            return;
        }
        if (menuButtonRect().contains(mp)) {
            game_.sfx().play(SfxId::UiMove);
            game_.changeState<MenuState>();
            return;
        }
    }

    if (e.type != sf::Event::KeyPressed) return;

    if (completedAll_) {
        if (e.key.code == sf::Keyboard::Return || e.key.code == sf::Keyboard::Space) {
            game_.sfx().play(SfxId::UiConfirm);
            game_.changeState<MatchSetupState>();
        } else if (e.key.code == sf::Keyboard::Escape) {
            game_.changeState<MenuState>();
        }
        return;
    }

    switch (e.key.code) {
        case sf::Keyboard::Escape:
            game_.changeState<MenuState>();
            return;
        case sf::Keyboard::H:
        case sf::Keyboard::F1:
            game_.sfx().play(SfxId::UiConfirm);
            help_.open();
            return;
        case sf::Keyboard::R:
            game_.sfx().play(SfxId::UiMove);
            loadStep(step_);
            return;
        case sf::Keyboard::N:
            game_.sfx().play(SfxId::UiConfirm);
            if (step_ + 1 < kTotalSteps) loadStep(step_ + 1);
            else completedAll_ = true;
            return;
        case sf::Keyboard::T:
            if (Player* p = world_->playerById(0)) loadouts_[0].coins = p->coins();
            shop_.open(AlmanacView::Mode::Shop, 1);
            return;
        default:
            break;
    }

    if (Player* p = world_->playerById(0)) {
        input_.onKeyPressed(e.key.code, *p, *world_);
    }
}

void TutorialState::update(float dt) {
    animTime_ += dt;
    if (help_.isOpen()) {
        help_.update(dt);
        return;
    }
    if (shop_.isOpen()) {
        shop_.update(dt);
        feed_.update(dt);
        return;
    }
    if (completedAll_) return;

    if (Player* p = world_->playerById(0)) {
        input_.applyHeld(*p, *world_);
    }

    world_->update(dt);
    fx_.update(dt);
    feed_.update(dt);

    const Player* p = world_->playerById(0);
    if (p && !p->isAlive()) {
        if (respawnTimer_ < 0.f) respawnTimer_ = 1.0f;
        respawnTimer_ -= dt;
        if (respawnTimer_ <= 0.f) {
            loadStep(step_);
        }
        return;
    }

    if (!stepDone_ && p) {
        bool ok = false;
        if (step_ == 0) {
            ok = (blocksDestroyed_ >= 1);
        } else if (step_ == 1) {
            ok = p->hasKick() && coinsCollected_ >= 2;
        } else if (step_ == 2) {
            ok = bombKicked_ && blocksDestroyed_ >= 1;
            if (!bombKicked_ && blocksDestroyed_ >= 4) {
                loadStep(2);
                return;
            }
        } else {
            ok = p->hasClockBomb() && bombsExploded_ >= 1 && blocksDestroyed_ >= 1;
        }

        if (ok) {
            stepDone_ = true;
            stepAdvanceTimer_ = 1.25f;
            game_.sfx().play(SfxId::RoundWin, 0.9f);
            loadouts_[0].coins = p->coins();
        }
    }

    if (stepDone_) {
        stepAdvanceTimer_ -= dt;
        if (stepAdvanceTimer_ <= 0.f) {
            if (step_ + 1 < kTotalSteps) loadStep(step_ + 1);
            else completedAll_ = true;
        }
    }
}

void TutorialState::drawTutorialHud(sf::RenderTarget& t) const {
    const float w = static_cast<float>(cfg::kWindowW);
    const sf::Font* font = game_.resources().font();
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    sf::RectangleShape bar({w, static_cast<float>(cfg::kHudHeight)});
    bar.setFillColor(cfg::kGuindaOscuro);
    t.draw(bar);

    sf::RectangleShape line({w, 3.f});
    line.setPosition(0.f, static_cast<float>(cfg::kHudHeight) - 3.f);
    line.setFillColor(cfg::kDorado);
    t.draw(line);

    ui::drawLogo(t, game_.resources(), {38.f, 40.f}, 44.f);
    ui::drawText(t, font, stepTitle(step_), 20, {72.f, 10.f}, cfg::kDorado, ui::Align::Left, true);
    ui::drawText(t, font, stepInstruction(step_), 14, {72.f, 44.f}, cfg::kBlanco, ui::Align::Left);

    const sf::FloatRect hr = helpButtonRect();
    ui::drawButton(t, font, hr, "?", 18, false, hr.contains(mp), cfg::kDorado);

    const sf::FloatRect rr = resetButtonRect();
    ui::drawButton(t, font, rr, "Reiniciar", 13, false, rr.contains(mp), cfg::kDorado);

    const sf::FloatRect nr = nextButtonRect();
    ui::drawButton(t, font, nr, step_ + 1 < kTotalSteps ? "Saltar" : "Finalizar", 13, false, nr.contains(mp),
                   cfg::kDorado);

    const sf::FloatRect mr = menuButtonRect();
    ui::drawButton(t, font, mr, "Menu", 13, false, mr.contains(mp), sf::Color(235, 110, 115));
}

void TutorialState::drawCompletionOverlay(sf::RenderTarget& t) const {
    const float w = static_cast<float>(cfg::kWindowW);
    const float h = static_cast<float>(cfg::kWindowH);
    const float cx = w * 0.5f;
    const sf::Font* font = game_.resources().font();
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    sf::RectangleShape shade({w, h});
    shade.setFillColor(sf::Color(10, 6, 14, 195));
    t.draw(shade);

    sf::RectangleShape card({620.f, 340.f});
    card.setPosition(cx - 310.f, 240.f);
    card.setFillColor(sf::Color(36, 18, 29, 250));
    card.setOutlineThickness(3.f);
    card.setOutlineColor(cfg::kDorado);
    t.draw(card);

    ui::drawText(t, font, "¡TUTORIAL COMPLETADO!", 36, {cx, 272.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawWrappedText(
        t, font,
        "Ya dominas lo esencial: romper libros, recoger monedas y poderes, patear bombas y detonar la Bomba Reloj. "
        "Recuerda que puedes pulsar [?] o H durante cualquier partida para ver tus poderes activos.",
        16, {cx - 270.f, 342.f, 540.f, 120.f}, cfg::kBlanco, ui::Align::Center, 5.f);

    ui::drawButton(t, font, finishPlayRect(), "Jugar Partida", 18, true, finishPlayRect().contains(mp), cfg::kDorado);
    ui::drawButton(t, font, finishMenuRect(), "Volver al Menu", 18, false, finishMenuRect().contains(mp), cfg::kBlanco);
}

void TutorialState::draw(sf::RenderTarget& t) {
    world_->draw(t);
    fx_.draw(t, game_.resources().font());
    feed_.draw(t, game_.resources().font(), static_cast<float>(cfg::kWindowH) - 10.f);
    drawTutorialHud(t);

    const float w = static_cast<float>(cfg::kWindowW);
    const sf::Font* font = game_.resources().font();

    if (respawnTimer_ >= 0.f) {
        ui::drawText(t, font, "Cuidado con la llama! Reintentando paso...", 26, {w * 0.5f, 130.f},
                     sf::Color(255, 170, 90), ui::Align::Center, true);
    } else if (stepDone_ && !completedAll_) {
        ui::drawText(t, font, "¡BIEN HECHO!", 38, {w * 0.5f, 125.f}, sf::Color(120, 240, 130), ui::Align::Center,
                     true);
    }

    if (help_.isOpen()) {
        help_.draw(t, font, *world_, "Sala de Entrenamiento",
                   "Practica libremente: si te quemas, el paso se reinicia automaticamente.", true, 1,
                   game_.mousePos());
        return;
    }

    if (shop_.isOpen()) {
        shop_.draw(t, font, &loadouts_, &unlocked_, game_.mousePos());
        return;
    }

    if (completedAll_) {
        drawCompletionOverlay(t);
    }
}

}  // namespace bm

#include "states/MatchSetupState.hpp"
#include <algorithm>
#include <cmath>
#include "app/Game.hpp"
#include "states/MenuState.hpp"
#include "states/PlayState.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

constexpr int kOptionRows = 4;

const char* rowLabel(int row) {
    switch (row) {
        case 0: return "Rival";
        case 1: return "Jugadores";
        case 2: return "Escenario";
        case 3: return "Rondas";
        default: return "";
    }
}

const char* controlHint(int idx) {
    switch (idx) {
        case 0: return "WASD + Espacio";
        case 1: return "Flechas + Enter";
        case 2: return "IJKL + U";
        default: return "Num 8456 + Num0";
    }
}

}  // namespace

MatchSetupState::MatchSetupState(Game& game)
    : State(game),
      previewStage_(StageFactory::create(config_.stage)),
      previews_{
          Player(0, "J1", {0, 0}, cfg::kAlumno1),
          Player(1, "J2", {0, 0}, cfg::kAlumno2),
          Player(2, "J3", {0, 0}, cfg::kAlumno3),
          Player(3, "J4", {0, 0}, cfg::kAlumno4),
      } {
    game_.music().playMenu();
}

sf::FloatRect MatchSetupState::rowRect(int row) {
    return {120.f, 140.f + static_cast<float>(row) * 100.f, 520.f, 80.f};
}

sf::FloatRect MatchSetupState::arrowRect(int row, bool right) {
    const sf::FloatRect r = rowRect(row);
    return right ? sf::FloatRect{r.left + 460.f, r.top + 16.f, 48.f, 48.f}
                 : sf::FloatRect{r.left + 260.f, r.top + 16.f, 48.f, 48.f};
}

sf::FloatRect MatchSetupState::backButtonRect() {
    return {260.f, 730.f, 260.f, 54.f};
}

sf::FloatRect MatchSetupState::startButtonRect() {
    return {676.f, 730.f, 260.f, 54.f};
}

void MatchSetupState::refreshStagePreview() {
    previewStage_ = StageFactory::create(config_.stage);
}

void MatchSetupState::adjustRow(int row, int delta) {
    switch (row) {
        case 0:
            config_.vsAI = !config_.vsAI;
            break;
        case 1:
            config_.players = 2 + ((config_.players - 2 + delta + 3) % 3);
            break;
        case 2: {
            const int n = StageFactory::count();
            const int cur = StageFactory::toIndex(config_.stage);
            config_.stage = StageFactory::fromIndex((cur + delta + n) % n);
            refreshStagePreview();
            break;
        }
        case 3: {
            constexpr int kChoices[] = {1, 3, 5, 7, 9};
            int idx = 1;
            for (int i = 0; i < 5; ++i) {
                if (kChoices[i] == config_.rounds) idx = i;
            }
            config_.rounds = kChoices[(idx + delta + 5) % 5];
            break;
        }
        default:
            break;
    }
}

void MatchSetupState::handleEvent(const sf::Event& e) {
    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mp(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y));
        if (backButtonRect().contains(mp)) {
            game_.changeState<MenuState>();
            return;
        }
        if (startButtonRect().contains(mp)) {
            game_.changeState<PlayState>(config_);
            return;
        }
        for (int row = 0; row < kOptionRows; ++row) {
            if (arrowRect(row, false).contains(mp)) {
                focusRow_ = row;
                adjustRow(row, -1);
                return;
            }
            if (arrowRect(row, true).contains(mp)) {
                focusRow_ = row;
                adjustRow(row, 1);
                return;
            }
            if (rowRect(row).contains(mp)) {
                focusRow_ = row;
                adjustRow(row, 1);
                return;
            }
        }
        return;
    }

    if (e.type != sf::Event::KeyPressed) return;

    switch (e.key.code) {
        case sf::Keyboard::Up:
        case sf::Keyboard::W:
            focusRow_ = (focusRow_ + 4) % 5;
            break;
        case sf::Keyboard::Down:
        case sf::Keyboard::S:
            focusRow_ = (focusRow_ + 1) % 5;
            break;
        case sf::Keyboard::Left:
        case sf::Keyboard::A:
            if (focusRow_ < kOptionRows) adjustRow(focusRow_, -1);
            break;
        case sf::Keyboard::Right:
        case sf::Keyboard::D:
            if (focusRow_ < kOptionRows) adjustRow(focusRow_, 1);
            break;
        case sf::Keyboard::Return:
        case sf::Keyboard::Space:
            game_.changeState<PlayState>(config_);
            break;
        case sf::Keyboard::Escape:
            game_.changeState<MenuState>();
            break;
        default:
            break;
    }
}

void MatchSetupState::draw(sf::RenderTarget& t) {
    const sf::Font* font = game_.resources().font();
    const float w = static_cast<float>(cfg::kWindowW);
    const float cx = w * 0.5f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    // Fondo cuadriculado sutil
    const float step = 52.f;
    const float offset = std::fmod(time_ * 10.f, step);
    sf::RectangleShape cell({step - 2.f, step - 2.f});
    for (float y = -step + offset; y < static_cast<float>(cfg::kWindowH); y += step) {
        for (float x = 0.f; x < w; x += step) {
            const int ix = static_cast<int>(x / step);
            const int iy = static_cast<int>((y - offset) / step);
            cell.setPosition(x + 1.f, y + 1.f);
            cell.setFillColor(((ix + iy) % 2 == 0) ? sf::Color(28, 16, 24) : sf::Color(23, 13, 20));
            t.draw(cell);
        }
    }

    ui::drawText(t, font, "CONFIGURAR PARTIDA", 38, {cx, 44.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font, "Elige tu rival, jugadores, escenario y cantidad de rondas", 15, {cx, 92.f}, cfg::kBlanco,
                 ui::Align::Center);

    // 4 filas de opciones a la izquierda
    for (int row = 0; row < kOptionRows; ++row) {
        const sf::FloatRect r = rowRect(row);
        const bool active = (focusRow_ == row) || r.contains(mp);

        sf::RectangleShape box({r.width, r.height});
        box.setPosition(r.left, r.top);
        box.setFillColor(active ? sf::Color(56, 26, 40, 245) : sf::Color(36, 19, 30, 235));
        box.setOutlineThickness(active ? 2.8f : 1.6f);
        box.setOutlineColor(active ? cfg::kDorado : sf::Color(115, 78, 92));
        t.draw(box);

        ui::drawText(t, font, rowLabel(row), 20, {r.left + 22.f, r.top + (row == 3 ? 16.f : 26.f)}, cfg::kDorado,
                     ui::Align::Left, true);
        if (row == 3) {
            ui::drawText(t, font, "Gana quien gane mas rondas", 12, {r.left + 22.f, r.top + 46.f},
                         sf::Color(200, 195, 205), ui::Align::Left);
        }

        const sf::FloatRect lArr = arrowRect(row, false);
        const sf::FloatRect rArr = arrowRect(row, true);
        ui::drawButton(t, font, lArr, "<", 22, false, lArr.contains(mp), cfg::kDorado);
        ui::drawButton(t, font, rArr, ">", 22, false, rArr.contains(mp), cfg::kDorado);

        std::string val;
        if (row == 0) val = config_.vsAI ? "Contra IA" : "Contra Humanos";
        else if (row == 1) val = std::to_string(config_.players);
        else if (row == 2) val = "Escenario " + std::to_string(StageFactory::toIndex(config_.stage) + 1);
        else val = std::to_string(config_.rounds);

        ui::drawText(t, font, val, 20, {r.left + 384.f, r.top + 26.f}, cfg::kBlanco, ui::Align::Center, true);
    }

    // Panel de vista previa del escenario a la derecha
    sf::RectangleShape previewBox({400.f, 380.f});
    previewBox.setPosition(680.f, 140.f);
    previewBox.setFillColor(sf::Color(34, 18, 28, 240));
    previewBox.setOutlineThickness(2.2f);
    previewBox.setOutlineColor(cfg::kDorado);
    t.draw(previewBox);

    ui::drawText(t, font, previewStage_->name(), 22, {880.f, 148.f}, cfg::kDorado, ui::Align::Center, true);

    // Mini tablero 11x7 en {700, 180, 360, 200}
    const sf::FloatRect miniArea{700.f, 180.f, 360.f, 200.f};
    const MapTheme theme = previewStage_->theme();
    constexpr int kMC = 11;
    constexpr int kMR = 7;
    const float cw = miniArea.width / static_cast<float>(kMC);
    const float ch = miniArea.height / static_cast<float>(kMR);
    sf::RectangleShape tile({cw, ch});
    for (int y = 0; y < kMR; ++y) {
        for (int x = 0; x < kMC; ++x) {
            tile.setPosition(miniArea.left + static_cast<float>(x) * cw,
                             miniArea.top + static_cast<float>(y) * ch);
            const bool isWall = (x == 0 || y == 0 || x == kMC - 1 || y == kMR - 1 || (x % 2 == 0 && y % 2 == 0));
            const bool isBlock = !isWall && ((x * 7 + y * 3) % 4 == 0);
            if (isWall) tile.setFillColor(theme.wall);
            else if (isBlock) tile.setFillColor(theme.block);
            else tile.setFillColor(((x + y) % 2 == 0) ? theme.floorA : theme.floorB);
            t.draw(tile);
        }
    }
    sf::RectangleShape miniBorder({miniArea.width, miniArea.height});
    miniBorder.setPosition(miniArea.left, miniArea.top);
    miniBorder.setFillColor(sf::Color::Transparent);
    miniBorder.setOutlineThickness(2.f);
    miniBorder.setOutlineColor(theme.wallTrim);
    t.draw(miniBorder);

    previewStage_->drawPreviewAccent(t, miniArea, time_);

    ui::drawWrappedText(t, font, previewStage_->description(), 15, {700.f, 396.f, 360.f, 112.f}, cfg::kBlanco,
                        ui::Align::Center, 5.f);

    // Franja de 4 jugadores (cascanueces con controles / IA / vacío)
    for (int i = 0; i < cfg::kMaxPlayers; ++i) {
        const float px = 240.f + static_cast<float>(i) * 240.f;
        const float py = 610.f;
        const bool used = (i < config_.players);
        const bool isHuman = !config_.vsAI || i == 0;

        sf::RectangleShape card({212.f, 124.f});
        card.setOrigin(106.f, 62.f);
        card.setPosition(px, py);
        card.setFillColor(used ? sf::Color(42, 22, 34, 240) : sf::Color(24, 15, 22, 190));
        card.setOutlineThickness(used ? 2.f : 1.2f);
        card.setOutlineColor(used ? cfg::kDorado : sf::Color(70, 52, 65));
        t.draw(card);

        if (!used) {
            ui::drawText(t, font, "Vacio", 18, {px, py - 12.f}, sf::Color(110, 100, 110), ui::Align::Center, true);
            continue;
        }

        const float bob = std::sin(time_ * 3.5f + static_cast<float>(i)) * 2.f;
        previews_[static_cast<std::size_t>(i)].drawAt(t, {px, py - 12.f + bob}, 1.3f);

        const std::string role =
            isHuman ? ("J" + std::to_string(i + 1) + " Humano") : ("IA " + std::to_string(i + 1));
        ui::drawText(t, font, role, 14, {px, py + 24.f}, cfg::kDorado, ui::Align::Center, true);
        const std::string ctrl = isHuman ? controlHint(i) : "Bot cazador";
        ui::drawText(t, font, ctrl, 12, {px, py + 42.f}, cfg::kBlanco, ui::Align::Center);
    }

    const sf::FloatRect backR = backButtonRect();
    const sf::FloatRect startR = startButtonRect();
    ui::drawButton(t, font, backR, "Volver", 18, false, backR.contains(mp), sf::Color(235, 130, 130));
    ui::drawButton(t, font, startR, "¡Comenzar!", 20, focusRow_ == 4, startR.contains(mp), cfg::kDorado);

    ui::drawText(t, font, "W/S elegir fila  |  A/D cambiar opcion  |  ENTER comenzar  |  ESC volver", 13,
                 {cx, 812.f}, sf::Color(195, 185, 190), ui::Align::Center);
}

}  // namespace bm

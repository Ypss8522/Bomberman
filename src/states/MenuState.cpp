#include "states/MenuState.hpp"
#include <cmath>
#include "app/Game.hpp"
#include "core/Config.hpp"
#include "states/MatchSetupState.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

constexpr int kMainButtonCount = 4;

const char* mainButtonLabel(int idx) {
    switch (idx) {
        case 0: return "Jugar";
        case 1: return "Almanaque de Cartas y Poderes";
        case 2: return "Controles y Reglas";
        case 3: return "Salir";
        default: return "";
    }
}

}  // namespace

MenuState::MenuState(Game& game)
    : State(game),
      student1_(0, "Cascanueces 1", Point{1, 1}, cfg::kAlumno1),
      student2_(1, "Cascanueces 2", Point{13, 11}, cfg::kAlumno2) {
    game_.music().playMenu();
}

sf::FloatRect MenuState::mainButtonRect(int idx) {
    const float bw = 370.f;
    const float bh = 52.f;
    const float gap = 14.f;
    const float x = (static_cast<float>(cfg::kWindowW) - bw) * 0.5f;
    const float y = 462.f + static_cast<float>(idx) * (bh + gap);
    return {x, y, bw, bh};
}

sf::FloatRect MenuState::backButtonRect() {
    return {(static_cast<float>(cfg::kWindowW) - 260.f) * 0.5f, 730.f, 260.f, 48.f};
}

void MenuState::activateMainOption(int idx) {
    switch (idx) {
        case 0:
            game_.changeState<MatchSetupState>();
            break;
        case 1:
            almanac_.open(AlmanacView::Mode::Catalog, 0);
            view_ = View::Catalog;
            break;
        case 2:
            view_ = View::Controls;
            break;
        case 3:
            game_.quit();
            break;
        default:
            break;
    }
}

void MenuState::handleEvent(const sf::Event& e) {
    if (view_ == View::Catalog) {
        almanac_.handleEvent(e, nullptr, nullptr, nullptr, nullptr);
        if (!almanac_.isOpen()) view_ = View::Main;
        return;
    }

    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mp(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y));
        if (view_ == View::Main) {
            for (int i = 0; i < kMainButtonCount; ++i) {
                if (mainButtonRect(i).contains(mp)) {
                    selectedBtn_ = i;
                    activateMainOption(i);
                    return;
                }
            }
        } else if (backButtonRect().contains(mp)) {
            view_ = View::Main;
        }
        return;
    }

    if (e.type != sf::Event::KeyPressed) return;

    if (view_ == View::Main) {
        switch (e.key.code) {
            case sf::Keyboard::Up:
            case sf::Keyboard::W:
                selectedBtn_ = (selectedBtn_ + kMainButtonCount - 1) % kMainButtonCount;
                break;
            case sf::Keyboard::Down:
            case sf::Keyboard::S:
                selectedBtn_ = (selectedBtn_ + 1) % kMainButtonCount;
                break;
            case sf::Keyboard::Return:
            case sf::Keyboard::Space:
                activateMainOption(selectedBtn_);
                break;
            case sf::Keyboard::Escape:
                game_.quit();
                break;
            default:
                break;
        }
        return;
    }

    if (view_ == View::Controls) {
        if (e.key.code == sf::Keyboard::Escape || e.key.code == sf::Keyboard::Return ||
            e.key.code == sf::Keyboard::Space) {
            view_ = View::Main;
        }
    }
}

void MenuState::drawBackground(sf::RenderTarget& t) const {
    const float w = static_cast<float>(cfg::kWindowW);
    const float h = static_cast<float>(cfg::kWindowH);

    const float step = 52.f;
    const float offset = std::fmod(time_ * 14.f, step);
    sf::RectangleShape cell({step - 2.f, step - 2.f});
    for (float y = -step + offset; y < h; y += step) {
        for (float x = 0.f; x < w; x += step) {
            const int ix = static_cast<int>(x / step);
            const int iy = static_cast<int>((y - offset) / step);
            cell.setPosition(x + 1.f, y + 1.f);
            cell.setFillColor(((ix + iy) % 2 == 0) ? sf::Color(30, 17, 26) : sf::Color(25, 14, 22));
            t.draw(cell);
        }
    }

    sf::RectangleShape topBand({w, 12.f});
    topBand.setFillColor(cfg::kGuinda);
    t.draw(topBand);
    sf::RectangleShape goldLine({w, 3.f});
    goldLine.setPosition(0.f, 12.f);
    goldLine.setFillColor(cfg::kDorado);
    t.draw(goldLine);

    for (int i = 0; i < 22; ++i) {
        const float fi = static_cast<float>(i);
        const float px = std::fmod(fi * 113.f + 40.f, w);
        const float py = h - std::fmod(time_ * (24.f + fi * 2.5f) + fi * 53.f, h + 40.f);
        sf::CircleShape dot(2.5f + (i % 3));
        dot.setPosition(px, py);
        dot.setFillColor(sf::Color(232, 183, 55, static_cast<sf::Uint8>(45 + (i % 4) * 20)));
        t.draw(dot);
    }
}

void MenuState::drawMainView(sf::RenderTarget& t) const {
    const sf::Font* font = game_.resources().font();
    const float w = static_cast<float>(cfg::kWindowW);
    const float cx = w * 0.5f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    const float haloR = 88.f + 4.f * std::sin(time_ * 3.f);
    sf::CircleShape halo(haloR);
    halo.setOrigin(haloR, haloR);
    halo.setPosition(cx, 128.f);
    halo.setFillColor(sf::Color(155, 28, 49, 42));
    halo.setOutlineThickness(2.f);
    halo.setOutlineColor(sf::Color(232, 183, 55, 110));
    t.draw(halo);

    ui::drawLogo(t, game_.resources(), {cx, 128.f}, 136.f);
    ui::drawText(t, font, "BOMBERMAN UNSA", 52, {cx, 212.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font, "Edicion Cascanueces", 20, {cx, 274.f}, cfg::kBlanco, ui::Align::Center, true);

    const float bob = std::sin(time_ * 4.f) * 5.f;
    student1_.drawAt(t, {cx - 245.f, 374.f + bob}, 2.4f);
    student2_.drawAt(t, {cx + 245.f, 374.f - bob}, 2.4f);
    drawCardArtwork(t, CardId::ClockBomb, {cx - 122.f, 372.f}, 0.85f, time_);
    drawCardArtwork(t, CardId::HomingBomb, {cx + 122.f, 372.f}, 0.85f, time_);
    ui::drawCoinIcon(t, font, {cx, 374.f}, 16.f, time_, 2);

    for (int i = 0; i < kMainButtonCount; ++i) {
        const sf::FloatRect r = mainButtonRect(i);
        const sf::Color accent = (i == 3) ? sf::Color(235, 110, 115) : cfg::kDorado;
        ui::drawButton(t, font, r, mainButtonLabel(i), 19, selectedBtn_ == i, r.contains(mp), accent);
    }

    ui::drawText(t, font, "W/S o Flechas + ENTER, o clic con el mouse   |   F11: Pantalla completa / Ventana", 14,
                 {cx, 780.f}, sf::Color(195, 185, 190), ui::Align::Center);
}

void MenuState::drawControlsView(sf::RenderTarget& t) const {
    const sf::Font* font = game_.resources().font();
    const float cx = static_cast<float>(cfg::kWindowW) * 0.5f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    ui::drawText(t, font, "CONTROLES Y REGLAS DEL JUEGO", 32, {cx, 40.f}, cfg::kDorado, ui::Align::Center, true);

    struct Scheme {
        const char* title;
        sf::Color color;
        const char* move;
        const char* bomb;
        const char* detonate;
    };
    const Scheme schemes[4] = {
        {"JUGADOR 1 (Rojo)", cfg::kAlumno1, "Mover: W A S D", "Bomba: ESPACIO", "Reloj: E / Shift Izq"},
        {"JUGADOR 2 (Blanco / IA)", cfg::kAlumno2, "Mover: Flechas", "Bomba: ENTER", "Reloj: Shift Der / M"},
        {"JUGADOR 3 (Verde / IA)", cfg::kAlumno3, "Mover: I J K L", "Bomba: U", "Reloj: O"},
        {"JUGADOR 4 (Azul / IA)", cfg::kAlumno4, "Mover: Num 8 4 5 6", "Bomba: Num 0", "Reloj: Num 1"},
    };

    for (int i = 0; i < 4; ++i) {
        const float px = (i % 2 == 0) ? (cx - 405.f) : (cx + 15.f);
        const float py = (i < 2) ? 100.f : 260.f;
        sf::RectangleShape box({390.f, 150.f});
        box.setPosition(px, py);
        box.setFillColor(sf::Color(36, 19, 30, 240));
        box.setOutlineThickness(2.f);
        box.setOutlineColor(schemes[i].color);
        t.draw(box);

        ui::drawText(t, font, schemes[i].title, 18, {px + 195.f, py + 12.f}, schemes[i].color, ui::Align::Center,
                     true);
        ui::drawText(t, font, schemes[i].move, 15, {px + 28.f, py + 48.f}, cfg::kBlanco);
        ui::drawText(t, font, schemes[i].bomb, 15, {px + 28.f, py + 78.f}, cfg::kBlanco);
        ui::drawText(t, font, schemes[i].detonate, 15, {px + 28.f, py + 108.f}, cfg::kDorado);
    }

    sf::RectangleShape rulesBox({810.f, 276.f});
    rulesBox.setPosition(cx - 405.f, 430.f);
    rulesBox.setFillColor(sf::Color(30, 16, 26, 240));
    rulesBox.setOutlineThickness(2.f);
    rulesBox.setOutlineColor(cfg::kDorado);
    t.draw(rulesBox);

    ui::drawText(t, font, "ESCENARIOS, RONDAS Y TIENDA", 20, {cx, 444.f}, cfg::kDorado, ui::Align::Center, true);
    const std::string lines[] = {
        "- Configura en Jugar: rival (IA o Humanos), 2-4 jugadores, 5 escenarios y 1/3/5/7/9 rondas.",
        "- Gana la partida quien acumule mas rondas ganadas (con desempate si igualan arriba).",
        "- Cada escenario tiene su mecanica: Aula Clasica, Ojos que Vigilan, Lluvia de Regalos, Lago Congelado y Medianoche.",
        "- Rompe libros para ganar monedas y poderes (Patada = empujar bombas). Pulsa [T] para abrir la tienda.",
        "- F11 = pantalla completa / ventana  |  P = pausa  |  ESC = volver al menu.",
    };
    float ly = 484.f;
    for (const std::string& l : lines) {
        ui::drawText(t, font, l, 14, {cx - 385.f, ly}, cfg::kBlanco, ui::Align::Left);
        ly += 40.f;
    }

    const sf::FloatRect backR = backButtonRect();
    ui::drawButton(t, font, backR, "Volver al Menu", 18, true, backR.contains(mp), cfg::kDorado);
}

void MenuState::draw(sf::RenderTarget& t) {
    drawBackground(t);
    switch (view_) {
        case View::Main:
            drawMainView(t);
            break;
        case View::Catalog:
            almanac_.draw(t, game_.resources().font(), nullptr, nullptr, game_.mousePos());
            break;
        case View::Controls:
            drawControlsView(t);
            break;
    }
}

}  // namespace bm

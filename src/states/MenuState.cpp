#include "states/MenuState.hpp"
#include <cmath>
#include "app/Game.hpp"
#include "core/Config.hpp"
#include "game/ShopCard.hpp"
#include "states/PlayState.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

constexpr int kMainButtonCount = 5;

const char* mainButtonLabel(int idx) {
    switch (idx) {
        case 0: return "Jugar vs IA (1 Jugador)";
        case 1: return "Jugar 2 Jugadores (Local)";
        case 2: return "Catalogo de Cartas y Mejoras";
        case 3: return "Controles y Reglas";
        case 4: return "Salir";
        default: return "";
    }
}

sf::FloatRect catalogNavRect(bool right) {
    const float cx = static_cast<float>(cfg::kWindowW) * 0.5f;
    return right ? sf::FloatRect{cx + 347.f, 326.f, 58.f, 68.f}
                 : sf::FloatRect{cx - 405.f, 326.f, 58.f, 68.f};
}

}  // namespace

MenuState::MenuState(Game& game)
    : State(game),
      student1_(0, "Alumno 1", Point{1, 1}, cfg::kAlumno1),
      student2_(1, "IA UNSA", Point{13, 11}, cfg::kAlumno2) {}

sf::FloatRect MenuState::mainButtonRect(int idx) {
    const float bw = 370.f;
    const float bh = 48.f;
    const float gap = 12.f;
    const float x = (static_cast<float>(cfg::kWindowW) - bw) * 0.5f;
    const float y = 445.f + static_cast<float>(idx) * (bh + gap);
    return {x, y, bw, bh};
}

sf::FloatRect MenuState::backButtonRect() {
    return {(static_cast<float>(cfg::kWindowW) - 260.f) * 0.5f, 700.f, 260.f, 48.f};
}

void MenuState::activateMainOption(int idx) {
    switch (idx) {
        case 0:
            game_.changeState<PlayState>(true);
            break;
        case 1:
            game_.changeState<PlayState>(false);
            break;
        case 2:
            view_ = View::Catalog;
            break;
        case 3:
            view_ = View::Controls;
            break;
        case 4:
            game_.quit();
            break;
        default:
            break;
    }
}

void MenuState::handleEvent(const sf::Event& e) {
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
        } else {
            if (backButtonRect().contains(mp)) {
                view_ = View::Main;
                return;
            }
            if (view_ == View::Catalog) {
                const int n = static_cast<int>(allCards().size());
                if (catalogNavRect(false).contains(mp)) {
                    catalogIndex_ = (catalogIndex_ + n - 1) % n;
                    return;
                }
                if (catalogNavRect(true).contains(mp)) {
                    catalogIndex_ = (catalogIndex_ + 1) % n;
                    return;
                }
            }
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

    if (view_ == View::Catalog) {
        const int n = static_cast<int>(allCards().size());
        if (e.key.code == sf::Keyboard::Left || e.key.code == sf::Keyboard::A) {
            catalogIndex_ = (catalogIndex_ + n - 1) % n;
        } else if (e.key.code == sf::Keyboard::Right || e.key.code == sf::Keyboard::D) {
            catalogIndex_ = (catalogIndex_ + 1) % n;
        } else if (e.key.code == sf::Keyboard::Escape || e.key.code == sf::Keyboard::Return ||
                   e.key.code == sf::Keyboard::Space) {
            view_ = View::Main;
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
    ui::drawText(t, font, "Edicion IA + Cartas en Libros  |  Tecnologia de Objetos", 18, {cx, 274.f}, cfg::kBlanco,
                 ui::Align::Center);

    const float bob = std::sin(time_ * 4.f) * 5.f;
    student1_.drawAt(t, {cx - 245.f, 366.f + bob}, 2.4f);
    student2_.drawAt(t, {cx + 245.f, 366.f - bob}, 2.4f);
    drawCardArtwork(t, CardId::ClockBomb, {cx - 122.f, 364.f}, 0.85f, time_);
    drawCardArtwork(t, CardId::HomingBomb, {cx + 122.f, 364.f}, 0.85f, time_);
    ui::drawCoinIcon(t, font, {cx, 366.f}, 16.f, time_, 2);

    for (int i = 0; i < kMainButtonCount; ++i) {
        const sf::FloatRect r = mainButtonRect(i);
        const sf::Color accent = (i == 4) ? sf::Color(235, 110, 115) : cfg::kDorado;
        ui::drawButton(t, font, r, mainButtonLabel(i), 18, selectedBtn_ == i, r.contains(mp), accent);
    }

    ui::drawText(t, font, "W/S o Flechas + ENTER, o clic con el mouse   |   F11: Pantalla completa / Ventana", 14,
                 {cx, 780.f}, sf::Color(195, 185, 190), ui::Align::Center);
}

void MenuState::drawCatalogView(sf::RenderTarget& t) const {
    const sf::Font* font = game_.resources().font();
    const float cx = static_cast<float>(cfg::kWindowW) * 0.5f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));
    const auto& cards = allCards();
    const CardDef& card = cards[static_cast<std::size_t>(catalogIndex_)];

    ui::drawText(t, font, "CATALOGO DE CARTAS Y BONIFICADORES", 32, {cx, 54.f}, cfg::kDorado, ui::Align::Center,
                 true);
    ui::drawText(t, font,
                 "Junta monedas en la partida y compra cartas [T] para que estos bonificadores caigan de los libros.",
                 15, {cx, 98.f}, cfg::kBlanco, ui::Align::Center);

    const sf::FloatRect cardR{cx - 315.f, 170.f, 240.f, 380.f};
    drawCardWidget(t, font, cardR, card, time_, false, false, true, false, false, true);

    sf::RectangleShape detail({380.f, 380.f});
    detail.setPosition(cx - 45.f, 170.f);
    detail.setFillColor(sf::Color(36, 19, 30, 240));
    detail.setOutlineThickness(2.f);
    detail.setOutlineColor(card.accent);
    t.draw(detail);

    ui::drawText(t, font, card.name, 28, {cx - 20.f, 192.f}, card.accent, ui::Align::Left, true);
    ui::drawText(t, font, "Rareza: " + card.rarity, 15, {cx - 20.f, 232.f}, cfg::kDorado, ui::Align::Left, true);
    ui::drawCoinIcon(t, font, {cx - 8.f, 274.f}, 12.f, time_, 1);
    ui::drawText(t, font, "Costo para desbloquear: " + std::to_string(card.cost) + " mon.", 16,
                 {cx + 14.f, 262.f}, cfg::kBlanco, ui::Align::Left, true);

    ui::drawWrappedText(t, font, card.longDesc, 17, {cx - 20.f, 310.f, 330.f, 175.f}, cfg::kBlanco, ui::Align::Left,
                        6.f);

    ui::drawWrappedText(t, font,
                        "Nota: ninguna carta se equipa al inicio; desbloquean bonificadores en los libros destruidos.",
                        14, {cx - 20.f, 476.f, 330.f, 55.f}, sf::Color(165, 225, 255), ui::Align::Left, 4.f);

    const sf::FloatRect leftR = catalogNavRect(false);
    const sf::FloatRect rightR = catalogNavRect(true);
    ui::drawButton(t, font, leftR, "<", 24, false, leftR.contains(mp), cfg::kDorado);
    ui::drawButton(t, font, rightR, ">", 24, false, rightR.contains(mp), cfg::kDorado);

    const std::string counter =
        "Carta " + std::to_string(catalogIndex_ + 1) + " de " + std::to_string(cards.size()) + "  (Izq / Der)";
    ui::drawText(t, font, counter, 16, {cx, 594.f}, cfg::kDorado, ui::Align::Center, true);

    const sf::FloatRect backR = backButtonRect();
    ui::drawButton(t, font, backR, "Volver al Menu", 18, true, backR.contains(mp), cfg::kDorado);
}

void MenuState::drawControlsView(sf::RenderTarget& t) const {
    const sf::Font* font = game_.resources().font();
    const float cx = static_cast<float>(cfg::kWindowW) * 0.5f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    ui::drawText(t, font, "CONTROLES Y REGLAS DEL JUEGO", 32, {cx, 52.f}, cfg::kDorado, ui::Align::Center, true);

    for (int p = 0; p < 2; ++p) {
        const float px = p == 0 ? (cx - 405.f) : (cx + 15.f);
        const sf::Color pCol = p == 0 ? cfg::kAlumno1 : cfg::kAlumno2;
        sf::RectangleShape box({390.f, 250.f});
        box.setPosition(px, 125.f);
        box.setFillColor(sf::Color(36, 19, 30, 240));
        box.setOutlineThickness(2.f);
        box.setOutlineColor(pCol);
        t.draw(box);

        ui::drawText(t, font, p == 0 ? "ALUMNO 1 (Rojo)" : "ALUMNO 2 / IA UNSA", 21, {px + 195.f, 140.f}, pCol,
                     ui::Align::Center, true);
        if (p == 0) {
            student1_.drawAt(t, {px + 64.f, 240.f}, 1.55f);
            ui::drawText(t, font, "Mover:  W A S D", 17, {px + 125.f, 192.f}, cfg::kBlanco);
            ui::drawText(t, font, "Bomba:  ESPACIO", 17, {px + 125.f, 224.f}, cfg::kBlanco);
            ui::drawText(t, font, "Detonar Reloj:  E / Shift Izq", 16, {px + 125.f, 256.f}, cfg::kDorado);
            ui::drawText(t, font, "Tienda: [T] durante partida", 15, {px + 125.f, 292.f}, sf::Color(195, 225, 255));
        } else {
            student2_.drawAt(t, {px + 64.f, 240.f}, 1.55f);
            ui::drawText(t, font, "En modo 1P: la IA te caza", 16, {px + 125.f, 190.f}, cfg::kDorado, ui::Align::Left,
                         true);
            ui::drawText(t, font, "En 2P Local: Flechas", 16, {px + 125.f, 224.f}, cfg::kBlanco);
            ui::drawText(t, font, "Bomba:  ENTER", 16, {px + 125.f, 254.f}, cfg::kBlanco);
            ui::drawText(t, font, "Detonar Reloj:  Shift Der / M", 15, {px + 125.f, 286.f}, cfg::kDorado);
        }
    }

    sf::RectangleShape rulesBox({810.f, 250.f});
    rulesBox.setPosition(cx - 405.f, 400.f);
    rulesBox.setFillColor(sf::Color(30, 16, 26, 240));
    rulesBox.setOutlineThickness(2.f);
    rulesBox.setOutlineColor(cfg::kDorado);
    t.draw(rulesBox);

    ui::drawText(t, font, "ECONOMIA, TIENDA Y MECANICAS", 20, {cx, 418.f}, cfg::kDorado, ui::Align::Center, true);
    const std::string lines[] = {
        "- Cada ronda comienza tras el conteo 3, 2, 1; rompes libros para ganar monedas y mejoras.",
        "- Las cartas de la tienda [T] desbloquean nuevos bonificadores para que caigan de los libros.",
        "- Al terminar cada ronda: ganador +3 monedas, rival +2 monedas (gana el mejor de 5).",
        "- La IA UNSA persigue al Jugador 1, abre camino con bombas y esquiva explosiones.",
        "- F11 = pantalla completa / ventana  |  P = pausa  |  ESC = volver al menu.",
    };
    float ly = 460.f;
    for (const std::string& l : lines) {
        ui::drawText(t, font, l, 16, {cx - 380.f, ly}, cfg::kBlanco, ui::Align::Left);
        ly += 35.f;
    }

    const sf::FloatRect backR = backButtonRect();
    ui::drawButton(t, font, backR, "Volver al Menu", 18, true, backR.contains(mp), cfg::kDorado);
}

void MenuState::draw(sf::RenderTarget& t) {
    drawBackground(t);
    switch (view_) {
        case View::Main:     drawMainView(t); break;
        case View::Catalog:  drawCatalogView(t); break;
        case View::Controls: drawControlsView(t); break;
    }
}

}  // namespace bm

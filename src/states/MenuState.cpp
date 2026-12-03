#include "states/MenuState.hpp"
#include <cmath>
#include "app/Game.hpp"
#include "core/Config.hpp"
#include "game/ShopCard.hpp"
#include "states/PlayState.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

constexpr int kMainButtonCount = 4;

const char* mainButtonLabel(int idx) {
    switch (idx) {
        case 0: return "Jugar Partida (2 Jugadores)";
        case 1: return "Catalogo de Cartas y Mejoras";
        case 2: return "Controles y Reglas";
        case 3: return "Salir";
        default: return "";
    }
}

sf::FloatRect catalogNavRect(bool right) {
    const float w = static_cast<float>(cfg::kWindowW);
    return right ? sf::FloatRect{w - 110.f, 290.f, 54.f, 64.f} : sf::FloatRect{56.f, 290.f, 54.f, 64.f};
}

}  // namespace

MenuState::MenuState(Game& game)
    : State(game),
      student1_(0, "Alumno 1", Point{1, 1}, cfg::kAlumno1),
      student2_(1, "Alumno 2", Point{13, 11}, cfg::kAlumno2) {}

sf::FloatRect MenuState::mainButtonRect(int idx) {
    const float bw = 340.f;
    const float bh = 46.f;
    const float gap = 12.f;
    const float x = (static_cast<float>(cfg::kWindowW) - bw) / 2.f;
    const float y = 392.f + static_cast<float>(idx) * (bh + gap);
    return {x, y, bw, bh};
}

sf::FloatRect MenuState::backButtonRect() {
    return {(static_cast<float>(cfg::kWindowW) - 240.f) / 2.f, 628.f, 240.f, 44.f};
}

void MenuState::activateMainOption(int idx) {
    switch (idx) {
        case 0:
            game_.changeState<PlayState>();
            break;
        case 1:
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

    // Cuadrícula sutil animada estilo tablero UNSA
    const float step = 48.f;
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

    // Banda superior guinda y borde dorado
    sf::RectangleShape topBand({w, 12.f});
    topBand.setFillColor(cfg::kGuinda);
    t.draw(topBand);
    sf::RectangleShape goldLine({w, 3.f});
    goldLine.setPosition(0.f, 12.f);
    goldLine.setFillColor(cfg::kDorado);
    t.draw(goldLine);

    // Partículas doradas ascendentes
    for (int i = 0; i < 16; ++i) {
        const float fi = static_cast<float>(i);
        const float px = std::fmod(fi * 97.f + 40.f, w);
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
    const float cx = w / 2.f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    // Halo detrás del escudo UNSA
    const float haloR = 82.f + 4.f * std::sin(time_ * 3.f);
    sf::CircleShape halo(haloR);
    halo.setOrigin(haloR, haloR);
    halo.setPosition(cx, 118.f);
    halo.setFillColor(sf::Color(155, 28, 49, 42));
    halo.setOutlineThickness(2.f);
    halo.setOutlineColor(sf::Color(232, 183, 55, 110));
    t.draw(halo);

    ui::drawLogo(t, game_.resources(), {cx, 118.f}, 126.f);
    ui::drawText(t, font, "BOMBERMAN UNSA", 46, {cx, 194.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font, "Edicion Tienda de Cartas  |  Tecnologia de Objetos", 17, {cx, 250.f}, cfg::kBlanco,
                 ui::Align::Center);

    // Personajes y arte lateral animado
    const float bob = std::sin(time_ * 4.f) * 5.f;
    student1_.drawAt(t, {cx - 210.f, 322.f + bob}, 2.1f);
    student2_.drawAt(t, {cx + 210.f, 322.f - bob}, 2.1f);
    drawCardArtwork(t, CardId::ClockBomb, {cx - 105.f, 320.f}, 0.8f, time_);
    drawCardArtwork(t, CardId::HomingBomb, {cx + 105.f, 320.f}, 0.8f, time_);
    ui::drawCoinIcon(t, font, {cx, 322.f}, 15.f, time_, 2);

    // 4 botones principales
    for (int i = 0; i < kMainButtonCount; ++i) {
        const sf::FloatRect r = mainButtonRect(i);
        const sf::Color accent = (i == 3) ? sf::Color(235, 110, 115) : cfg::kDorado;
        ui::drawButton(t, font, r, mainButtonLabel(i), 18, selectedBtn_ == i, r.contains(mp), accent);
    }

    ui::drawText(t, font, "Usa W/S o Flechas + ENTER, o haz clic con el mouse", 13, {cx, 650.f},
                 sf::Color(195, 185, 190), ui::Align::Center);
}

void MenuState::drawCatalogView(sf::RenderTarget& t) const {
    const sf::Font* font = game_.resources().font();
    const float w = static_cast<float>(cfg::kWindowW);
    const float cx = w / 2.f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));
    const auto& cards = allCards();
    const CardDef& card = cards[static_cast<std::size_t>(catalogIndex_)];

    ui::drawText(t, font, "CATALOGO DE CARTAS Y MEJORAS", 30, {cx, 38.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(t, font,
                 "Encuentra monedas rompiendo libros y compra cartas en la tienda antes o durante la partida.", 14,
                 {cx, 78.f}, cfg::kBlanco, ui::Align::Center);

    // Carta grande destacada a la izquierda + detalle extendido a la derecha
    const sf::FloatRect cardR{135.f, 130.f, 220.f, 355.f};
    drawCardWidget(t, font, cardR, card, time_, false, false, true, false, false, true);

    sf::RectangleShape detail({330.f, 355.f});
    detail.setPosition(385.f, 130.f);
    detail.setFillColor(sf::Color(36, 19, 30, 240));
    detail.setOutlineThickness(2.f);
    detail.setOutlineColor(card.accent);
    t.draw(detail);

    ui::drawText(t, font, card.name, 26, {410.f, 152.f}, card.accent, ui::Align::Left, true);
    ui::drawText(t, font, "Rareza: " + card.rarity, 14, {410.f, 188.f}, cfg::kDorado, ui::Align::Left, true);
    ui::drawCoinIcon(t, font, {422.f, 226.f}, 11.f, time_, 1);
    ui::drawText(t, font, "Costo en tienda: " + std::to_string(card.cost) + " monedas", 15, {442.f, 215.f},
                 cfg::kBlanco, ui::Align::Left, true);

    ui::drawWrappedText(t, font, card.longDesc, 16, {410.f, 260.f, 282.f, 175.f}, cfg::kBlanco, ui::Align::Left,
                        5.f);

    const std::string tip = card.uniquePerPlayer
                                ? "Tambien puede aparecer como hallazgo raro al romper libros en el mapa."
                                : "Carta acumulable: puedes comprarla varias veces durante la partida.";
    ui::drawWrappedText(t, font, tip, 13, {410.f, 418.f, 282.f, 55.f}, sf::Color(165, 225, 255), ui::Align::Left,
                        3.f);

    // Botones anterior / siguiente
    const sf::FloatRect leftR = catalogNavRect(false);
    const sf::FloatRect rightR = catalogNavRect(true);
    ui::drawButton(t, font, leftR, "<", 24, false, leftR.contains(mp), cfg::kDorado);
    ui::drawButton(t, font, rightR, ">", 24, false, rightR.contains(mp), cfg::kDorado);

    // Indicadores de página
    const std::string counter =
        "Carta " + std::to_string(catalogIndex_ + 1) + " de " + std::to_string(cards.size()) + "  (Izq / Der)";
    ui::drawText(t, font, counter, 15, {cx, 515.f}, cfg::kDorado, ui::Align::Center, true);

    const sf::FloatRect backR = backButtonRect();
    ui::drawButton(t, font, backR, "Volver al Menu", 17, true, backR.contains(mp), cfg::kDorado);
}

void MenuState::drawControlsView(sf::RenderTarget& t) const {
    const sf::Font* font = game_.resources().font();
    const float w = static_cast<float>(cfg::kWindowW);
    const float cx = w / 2.f;
    const sf::Vector2i mpRaw = game_.mousePos();
    const sf::Vector2f mp(static_cast<float>(mpRaw.x), static_cast<float>(mpRaw.y));

    ui::drawText(t, font, "CONTROLES Y REGLAS DEL JUEGO", 30, {cx, 36.f}, cfg::kDorado, ui::Align::Center, true);

    // Tarjeta Alumno 1 y Alumno 2
    for (int p = 0; p < 2; ++p) {
        const float px = p == 0 ? 52.f : 424.f;
        const sf::Color pCol = p == 0 ? cfg::kAlumno1 : cfg::kAlumno2;
        sf::RectangleShape box({340.f, 230.f});
        box.setPosition(px, 102.f);
        box.setFillColor(sf::Color(36, 19, 30, 240));
        box.setOutlineThickness(2.f);
        box.setOutlineColor(pCol);
        t.draw(box);

        ui::drawText(t, font, p == 0 ? "ALUMNO 1 (Rojo)" : "ALUMNO 2 (Blanco)", 20, {px + 170.f, 116.f}, pCol,
                     ui::Align::Center, true);
        if (p == 0) {
            student1_.drawAt(t, {px + 54.f, 200.f}, 1.4f);
            ui::drawText(t, font, "Mover:  W A S D", 16, {px + 105.f, 162.f}, cfg::kBlanco);
            ui::drawText(t, font, "Bomba:  ESPACIO", 16, {px + 105.f, 192.f}, cfg::kBlanco);
            ui::drawText(t, font, "Detonar Reloj:  E / Shift Izq", 15, {px + 105.f, 222.f}, cfg::kDorado);
            ui::drawText(t, font, "Tienda: A / D + ESPACIO", 14, {px + 105.f, 256.f}, sf::Color(195, 225, 255));
        } else {
            student2_.drawAt(t, {px + 54.f, 200.f}, 1.4f);
            ui::drawText(t, font, "Mover:  Flechas", 16, {px + 105.f, 162.f}, cfg::kBlanco);
            ui::drawText(t, font, "Bomba:  ENTER", 16, {px + 105.f, 192.f}, cfg::kBlanco);
            ui::drawText(t, font, "Detonar Reloj:  Shift Der / M", 15, {px + 105.f, 222.f}, cfg::kDorado);
            ui::drawText(t, font, "Tienda: Flechas + ENTER", 14, {px + 105.f, 256.f}, sf::Color(195, 225, 255));
        }
    }

    // Reglas y economía
    sf::RectangleShape rulesBox({712.f, 240.f});
    rulesBox.setPosition(52.f, 356.f);
    rulesBox.setFillColor(sf::Color(30, 16, 26, 240));
    rulesBox.setOutlineThickness(2.f);
    rulesBox.setOutlineColor(cfg::kDorado);
    t.draw(rulesBox);

    ui::drawText(t, font, "ECONOMIA, TIENDA Y MECANICAS", 18, {cx, 372.f}, cfg::kDorado, ui::Align::Center, true);
    const std::string lines[] = {
        "- Empiezas con 5 monedas. Al terminar cada ronda: ganador +3 mon., rival +2 mon.",
        "- Romper libros suelta monedas (+1 o +2) y power-ups clasicos o raros.",
        "- Pulsa [T] en cualquier momento de la partida para abrir la Tienda de Cartas.",
        "- Camina hacia una bomba para empujarla; gana el primero en conseguir 3 rondas.",
        "- P = pausar partida   |   ESC = volver al menu   |   Mouse soportado en tienda.",
    };
    float ly = 412.f;
    for (const std::string& l : lines) {
        ui::drawText(t, font, l, 15, {78.f, ly}, cfg::kBlanco, ui::Align::Left);
        ly += 33.f;
    }

    const sf::FloatRect backR = backButtonRect();
    ui::drawButton(t, font, backR, "Volver al Menu", 17, true, backR.contains(mp), cfg::kDorado);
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

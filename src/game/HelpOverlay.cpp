#include "game/HelpOverlay.hpp"
#include <vector>
#include "core/Config.hpp"
#include "game/Player.hpp"
#include "game/PowerUp.hpp"
#include "game/ShopCard.hpp"
#include "game/World.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

struct ActiveTipEntry {
    CardId art;
    std::string title;
    std::string howToUse;
    sf::Color accent;
};

std::vector<ActiveTipEntry> collectActiveTips(const World& world, bool vsAI, int playerCount) {
    bool kick = false;
    bool clockB = false;
    bool homing = false;
    bool piercing = false;
    bool ghost = false;
    bool shield = false;

    const int limit = vsAI ? 1 : playerCount;
    for (int id = 0; id < limit; ++id) {
        const Player* p = world.playerById(id);
        if (!p || !p->isAlive()) continue;
        kick = kick || p->hasKick();
        clockB = clockB || p->hasClockBomb();
        homing = homing || p->hasHomingBomb();
        piercing = piercing || p->hasPiercingFlame();
        ghost = ghost || p->hasGhostStep();
        shield = shield || p->isShielded();
    }

    std::vector<ActiveTipEntry> out;
    if (kick) {
        out.push_back({CardId::Kick, "Patada", "Camina contra una bomba para empujarla por el pasillo.",
                       sf::Color(110, 200, 70)});
    }
    if (clockB) {
        out.push_back({CardId::ClockBomb, "Bomba Reloj",
                       vsAI ? "Pon una bomba y pulsa E o Shift Izq para detonarla al instante."
                            : "Pon una bomba y pulsa E (J1), M/ShiftDer (J2), O (J3) o Num1 (J4).",
                       sf::Color(70, 145, 255)});
    }
    if (homing) {
        out.push_back({CardId::HomingBomb, "Bomba Sabueso",
                       "Tus bombas persiguen solas al rival vivo mas cercano.", sf::Color(220, 70, 95)});
    }
    if (piercing) {
        out.push_back({CardId::PiercingFlame, "Fuego Perforante",
                       "Tus llamas azules atraviesan varios libros seguidos sin frenar.",
                       sf::Color(60, 200, 255)});
    }
    if (ghost) {
        out.push_back({CardId::GhostStep, "Capa Fantasma",
                       "Puedes caminar atravesando libros destructibles (+).", sf::Color(90, 235, 195)});
    }
    if (shield) {
        out.push_back({CardId::Shield, "Escudo UNSA", "Eres inmune a llamas durante unos segundos.", cfg::kDorado});
    }
    return out;
}

}  // namespace

sf::FloatRect HelpOverlay::closeButtonRect() {
    return {static_cast<float>(cfg::kWindowW) - 210.f, 112.f, 145.f, 40.f};
}

std::string HelpOverlay::tipForPickup(const std::string& powerName) {
    if (powerName == "Patada") return "Tip Patada: camina contra una bomba para empujarla!";
    if (powerName == "Bomba Reloj") return "Tip Bomba Reloj: pulsa E (J1) o M/ShiftDer (J2) para detonar!";
    if (powerName == "Bomba Sabueso") return "Tip Sabueso: tus bombas ahora persiguen al enemigo!";
    if (powerName == "Fuego Perforante") return "Tip Fuego Perforante: tus llamas atraviesan multiples libros!";
    if (powerName == "Capa Fantasma") return "Tip Capa Fantasma: puedes caminar a traves de los libros!";
    if (powerName == "Escudo UNSA" || powerName == "Botas + Escudo") {
        return "Tip Escudo UNSA: eres inmune a las llamas durante 6 segundos!";
    }
    return {};
}

bool HelpOverlay::handleEvent(const sf::Event& e) {
    if (!open_) return false;

    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mp(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y));
        const sf::FloatRect panel(45.f, 98.f, static_cast<float>(cfg::kWindowW) - 90.f,
                                  static_cast<float>(cfg::kWindowH) - 122.f);
        if (closeButtonRect().contains(mp) || !panel.contains(mp)) {
            open_ = false;
        }
        return true;
    }

    if (e.type == sf::Event::KeyPressed) {
        if (e.key.code == sf::Keyboard::H || e.key.code == sf::Keyboard::F1 ||
            e.key.code == sf::Keyboard::Escape || e.key.code == sf::Keyboard::Return ||
            e.key.code == sf::Keyboard::Space) {
            open_ = false;
        }
        return true;
    }

    return true;
}

void HelpOverlay::draw(sf::RenderTarget& t, const sf::Font* font, const World& world, const std::string& stageName,
                       const std::string& stageDesc, bool vsAI, int playerCount, sf::Vector2i mousePos) const {
    if (!open_) return;

    const float w = static_cast<float>(cfg::kWindowW);
    const float h = static_cast<float>(cfg::kWindowH);
    const sf::Vector2f mp(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));

    sf::RectangleShape dim({w, h});
    dim.setFillColor(sf::Color(8, 5, 10, 195));
    t.draw(dim);

    const sf::FloatRect panel(45.f, 98.f, w - 90.f, h - 122.f);
    sf::RectangleShape box({panel.width, panel.height});
    box.setPosition(panel.left, panel.top);
    box.setFillColor(sf::Color(32, 17, 27, 250));
    box.setOutlineThickness(3.f);
    box.setOutlineColor(cfg::kDorado);
    t.draw(box);

    ui::drawText(t, font, "AYUDA RAPIDA EN PARTIDA", 28, {panel.left + 26.f, panel.top + 14.f}, cfg::kDorado,
                 ui::Align::Left, true);
    ui::drawText(t, font, "La partida queda en pausa mientras consultas esta guia", 13,
                 {panel.left + 26.f, panel.top + 48.f}, sf::Color(205, 195, 200));

    const sf::FloatRect closeR = closeButtonRect();
    ui::drawButton(t, font, closeR, "Cerrar [H]", 15, false, closeR.contains(mp), cfg::kDorado);

    // Columna izquierda: poderes activos del jugador en este momento
    const sf::FloatRect leftCol(panel.left + 24.f, panel.top + 78.f, 520.f, panel.height - 102.f);
    sf::RectangleShape leftBox({leftCol.width, leftCol.height});
    leftBox.setPosition(leftCol.left, leftCol.top);
    leftBox.setFillColor(sf::Color(22, 12, 20, 235));
    leftBox.setOutlineThickness(1.8f);
    leftBox.setOutlineColor(sf::Color(155, 105, 95));
    t.draw(leftBox);

    ui::drawText(t, font, "TUS PODERES ACTIVOS AHORA", 18, {leftCol.left + 16.f, leftCol.top + 12.f}, cfg::kDorado,
                 ui::Align::Left, true);

    const auto tips = collectActiveTips(world, vsAI, playerCount);
    if (tips.empty()) {
        sf::RectangleShape emptyCard({leftCol.width - 32.f, 140.f});
        emptyCard.setPosition(leftCol.left + 16.f, leftCol.top + 52.f);
        emptyCard.setFillColor(sf::Color(40, 22, 34, 220));
        emptyCard.setOutlineThickness(1.5f);
        emptyCard.setOutlineColor(sf::Color(120, 80, 95));
        t.draw(emptyCard);

        ui::drawWrappedText(
            t, font,
            "Todavia no tienes poderes especiales activos. Rompe libros (+) con tus bombas para conseguir "
            "Patada, Escudo UNSA y monedas. Pulsa [T] en cualquier momento para desbloquear cartas nuevas!",
            15, {leftCol.left + 32.f, leftCol.top + 68.f, leftCol.width - 64.f, 110.f}, cfg::kBlanco, ui::Align::Left,
            4.f);
    } else {
        float y = leftCol.top + 48.f;
        const std::size_t maxShown = std::min<std::size_t>(tips.size(), 6);
        for (std::size_t i = 0; i < maxShown; ++i) {
            const auto& entry = tips[i];
            sf::RectangleShape row({leftCol.width - 32.f, 84.f});
            row.setPosition(leftCol.left + 16.f, y);
            row.setFillColor(sf::Color(40, 22, 34, 230));
            row.setOutlineThickness(1.5f);
            row.setOutlineColor(entry.accent);
            t.draw(row);

            drawCardArtwork(t, entry.art, {leftCol.left + 58.f, y + 42.f}, 0.62f, animTime_);
            ui::drawText(t, font, entry.title, 16, {leftCol.left + 104.f, y + 10.f}, entry.accent, ui::Align::Left,
                         true);
            ui::drawWrappedText(t, font, entry.howToUse, 13,
                                {leftCol.left + 104.f, y + 34.f, leftCol.width - 134.f, 44.f}, cfg::kBlanco,
                                ui::Align::Left, 3.f);
            y += 92.f;
        }
    }

    // Pie de controles basicos dentro de la columna izquierda
    const float ctrlY = leftCol.top + leftCol.height - 96.f;
    sf::RectangleShape ctrlCard({leftCol.width - 32.f, 82.f});
    ctrlCard.setPosition(leftCol.left + 16.f, ctrlY);
    ctrlCard.setFillColor(sf::Color(48, 22, 36, 230));
    ctrlCard.setOutlineThickness(1.4f);
    ctrlCard.setOutlineColor(cfg::kDorado);
    t.draw(ctrlCard);
    ui::drawText(t, font, "CONTROLES PRINCIPALES", 14, {leftCol.left + 28.f, ctrlY + 8.f}, cfg::kDorado,
                 ui::Align::Left, true);
    ui::drawText(t, font, "J1: WASD + Espacio (bomba) + E (Reloj)", 13, {leftCol.left + 28.f, ctrlY + 32.f},
                 cfg::kBlanco);
    ui::drawText(t, font,
                 vsAI ? "Atajos: [T] Tienda  |  [P] Pausa  |  [F10] Audio  |  [F11] Pantalla"
                      : "J2: Flechas + Enter + M/ShiftDer  |  J3: IJKL+U  |  J4: Num",
                 13, {leftCol.left + 28.f, ctrlY + 54.f}, sf::Color(215, 205, 210));

    // Columna derecha: Escenario actual + guia rapida de poderes basicos
    const sf::FloatRect rightCol(leftCol.left + leftCol.width + 20.f, leftCol.top,
                                 panel.width - leftCol.width - 68.f, leftCol.height);
    sf::RectangleShape rightBox({rightCol.width, rightCol.height});
    rightBox.setPosition(rightCol.left, rightCol.top);
    rightBox.setFillColor(sf::Color(22, 12, 20, 235));
    rightBox.setOutlineThickness(1.8f);
    rightBox.setOutlineColor(sf::Color(155, 105, 95));
    t.draw(rightBox);

    // Regla del escenario actual
    sf::RectangleShape stageCard({rightCol.width - 32.f, 112.f});
    stageCard.setPosition(rightCol.left + 16.f, rightCol.top + 16.f);
    stageCard.setFillColor(sf::Color(55, 22, 38, 235));
    stageCard.setOutlineThickness(1.8f);
    stageCard.setOutlineColor(cfg::kDorado);
    t.draw(stageCard);

    ui::drawText(t, font, "ESCENARIO ACTUAL: " + stageName, 16, {rightCol.left + 30.f, rightCol.top + 26.f},
                 cfg::kDorado, ui::Align::Left, true);
    ui::drawWrappedText(t, font, stageDesc, 14,
                        {rightCol.left + 30.f, rightCol.top + 54.f, rightCol.width - 60.f, 64.f}, cfg::kBlanco,
                        ui::Align::Left, 3.f);

    // Leyenda de poderes basicos y tienda
    ui::drawText(t, font, "PODERES QUE SALEN DE LOS LIBROS (+)", 16,
                 {rightCol.left + 16.f, rightCol.top + 144.f}, cfg::kDorado, ui::Align::Left, true);

    struct BasicRow {
        PowerUpIcon icon;
        sf::Color color;
        const char* title;
        const char* desc;
    };
    const BasicRow basics[] = {
        {PowerUpIcon::Boot, sf::Color(110, 200, 70), "Patada", "Camina hacia una bomba para empujarla."},
        {PowerUpIcon::Ring, sf::Color(214, 168, 40), "Escudo UNSA", "Te protege del fuego durante 6 segundos."},
        {PowerUpIcon::Cross, sf::Color(230, 90, 30), "Alcance +1", "Tus explosiones llegan 1 casilla mas lejos."},
        {PowerUpIcon::Arrow, sf::Color(40, 160, 220), "Velocidad +", "Muevete mas rapido por el tablero."},
        {PowerUpIcon::Bomb, sf::Color(130, 80, 200), "Bomba Extra", "Coloca una bomba adicional al mismo tiempo."},
    };

    float by = rightCol.top + 178.f;
    for (const auto& b : basics) {
        sf::RectangleShape item({rightCol.width - 32.f, 64.f});
        item.setPosition(rightCol.left + 16.f, by);
        item.setFillColor(sf::Color(36, 19, 30, 225));
        item.setOutlineThickness(1.2f);
        item.setOutlineColor(sf::Color(110, 75, 88));
        t.draw(item);

        const sf::Vector2f ic(rightCol.left + 48.f, by + 32.f);
        sf::CircleShape disc(18.f);
        disc.setOrigin(18.f, 18.f);
        disc.setPosition(ic);
        disc.setFillColor(b.color);
        disc.setOutlineThickness(1.8f);
        disc.setOutlineColor(cfg::kBlanco);
        t.draw(disc);
        drawPowerUpIcon(t, b.icon, ic, 1.f);

        ui::drawText(t, font, b.title, 15, {rightCol.left + 80.f, by + 8.f}, b.color, ui::Align::Left, true);
        ui::drawText(t, font, b.desc, 13, {rightCol.left + 80.f, by + 32.f}, cfg::kBlanco);
        by += 72.f;
    }

    ui::drawText(t, font, "Pulsa [T] en partida para abrir la Tienda-Almanaque y desbloquear cartas raras.", 13,
                 {rightCol.left + 16.f, rightCol.top + rightCol.height - 32.f}, cfg::kDorado);
}

}  // namespace bm

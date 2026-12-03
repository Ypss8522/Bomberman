#include "game/ShopCard.hpp"
#include <algorithm>
#include <cmath>
#include "core/Config.hpp"
#include "core/Random.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

const std::vector<CardDef>& buildCatalog() {
    static const std::vector<CardDef> kCards = {
        {
            CardId::ClockBomb,
            "Bomba Reloj",
            "EPICA",
            4,
            sf::Color(70, 145, 255),
            "Mecha de 6s. Detonala cuando quieras (E / Shift Der).",
            "Extiende la mecha a 6 segundos y te da detonacion remota. Pulsa E (Alumno 1) o Shift Der / M (Alumno 2) para explotar tus bombas al instante.",
            true,
        },
        {
            CardId::HomingBomb,
            "Bomba Sabueso",
            "LEGENDARIA",
            5,
            sf::Color(235, 68, 95),
            "Persigue sola al enemigo mas cercano por el mapa.",
            "Despues de 0.5s en el suelo, la bomba cobra vida y camina buscando al rival vivo mas cercano esquivando muros y llamas.",
            true,
        },
        {
            CardId::PiercingFlame,
            "Fuego Perforante",
            "EPICA",
            4,
            sf::Color(40, 215, 245),
            "Llamas de plasma que atraviesan varios libros.",
            "Tus explosiones no se detienen al romper un libro destructible: arrasan toda la fila hasta el alcance maximo (solo muros fijos frenan).",
            true,
        },
        {
            CardId::GhostStep,
            "Capa Fantasma",
            "EPICA",
            3,
            sf::Color(60, 225, 170),
            "Te permite caminar a traves de bloques destructibles.",
            "Obtienes forma espectral para cruzar libros destructibles como atajos y emboscadas (no puedes poner bombas mientras estes dentro de un bloque).",
            true,
        },
        {
            CardId::DoublePowder,
            "Doble Polvora",
            "COMUN",
            3,
            sf::Color(168, 105, 240),
            "+1 Bomba maxima y +1 Alcance toda la partida.",
            "Mejora permanente acumulable: aumenta en 1 tu limite simultaneo de bombas y suma 1 casilla al alcance de todas tus explosiones.",
            false,
        },
        {
            CardId::TurboShield,
            "Botas + Escudo",
            "COMUN",
            2,
            sf::Color(232, 183, 55),
            "+Velocidad permanente y 5s de Escudo UNSA.",
            "Aumenta tu velocidad de movimiento en todas las rondas y activa un Escudo UNSA protector de 5 segundos al iniciar la ronda.",
            false,
        },
    };
    return kCards;
}

void drawBadge(sf::RenderTarget& target, const sf::Font* font, sf::Vector2f pos, const std::string& label,
               sf::Color bg) {
    sf::RectangleShape pill({28.f, 20.f});
    pill.setPosition(pos);
    pill.setFillColor(bg);
    pill.setOutlineThickness(1.5f);
    pill.setOutlineColor(cfg::kBlanco);
    target.draw(pill);
    ui::drawText(target, font, label, 12, {pos.x + 14.f, pos.y + 2.f}, cfg::kBlanco, ui::Align::Center, true);
}

}  // namespace

const std::vector<CardDef>& allCards() {
    return buildCatalog();
}

const CardDef& cardInfo(CardId id) {
    for (const auto& c : allCards()) {
        if (c.id == id) return c;
    }
    return allCards().front();
}

bool canBuyCard(const PlayerLoadout& loadout, CardId id) {
    switch (id) {
        case CardId::ClockBomb:     return !loadout.clockBomb;
        case CardId::HomingBomb:    return !loadout.homingBomb;
        case CardId::PiercingFlame: return !loadout.piercingFlame;
        case CardId::GhostStep:     return !loadout.ghostStep;
        case CardId::DoublePowder:
        case CardId::TurboShield:   return true;
    }
    return false;
}

void applyCardToLoadout(PlayerLoadout& loadout, CardId id, Player* livePlayer) {
    switch (id) {
        case CardId::ClockBomb:
            loadout.clockBomb = true;
            if (livePlayer) livePlayer->grantClockBomb();
            break;
        case CardId::HomingBomb:
            loadout.homingBomb = true;
            if (livePlayer) livePlayer->grantHomingBomb();
            break;
        case CardId::PiercingFlame:
            loadout.piercingFlame = true;
            if (livePlayer) livePlayer->grantPiercingFlame();
            break;
        case CardId::GhostStep:
            loadout.ghostStep = true;
            if (livePlayer) livePlayer->grantGhostStep();
            break;
        case CardId::DoublePowder:
            ++loadout.bonusBombs;
            ++loadout.bonusRange;
            if (livePlayer) {
                livePlayer->increaseBombs();
                livePlayer->increaseRange();
            }
            break;
        case CardId::TurboShield:
            ++loadout.bonusSpeed;
            loadout.startShield = std::max(loadout.startShield, 5.f);
            if (livePlayer) {
                livePlayer->increaseSpeed();
                livePlayer->grantShield(5.f);
            }
            break;
    }
}

void drawCardArtwork(sf::RenderTarget& target, CardId id, sf::Vector2f c, float s, float t) {
    const sf::Color accent = cardInfo(id).accent;
    const float pulse = 1.f + 0.05f * std::sin(t * 4.5f);

    sf::CircleShape halo(34.f * s * pulse);
    halo.setOrigin(34.f * s * pulse, 34.f * s * pulse);
    halo.setPosition(c);
    halo.setFillColor(sf::Color(accent.r, accent.g, accent.b, 38));
    halo.setOutlineThickness(1.5f * s);
    halo.setOutlineColor(sf::Color(accent.r, accent.g, accent.b, 140));
    target.draw(halo);

    switch (id) {
        case CardId::ClockBomb: {
            sf::CircleShape bomb(22.f * s);
            bomb.setOrigin(22.f * s, 22.f * s);
            bomb.setPosition(c.x, c.y + 3.f * s);
            bomb.setFillColor(sf::Color(32, 72, 168));
            bomb.setOutlineThickness(2.5f * s);
            bomb.setOutlineColor(cfg::kDorado);
            target.draw(bomb);

            sf::CircleShape dial(13.f * s);
            dial.setOrigin(13.f * s, 13.f * s);
            dial.setPosition(c.x, c.y + 3.f * s);
            dial.setFillColor(sf::Color(245, 248, 255));
            dial.setOutlineThickness(2.f * s);
            dial.setOutlineColor(sf::Color(20, 35, 75));
            target.draw(dial);

            sf::RectangleShape hand({2.5f * s, 9.f * s});
            hand.setOrigin(1.25f * s, 9.f * s);
            hand.setPosition(c.x, c.y + 3.f * s);
            hand.setRotation(t * 95.f);
            hand.setFillColor(sf::Color(210, 35, 50));
            target.draw(hand);

            sf::RectangleShape btn({10.f * s, 4.f * s});
            btn.setOrigin(5.f * s, 2.f * s);
            btn.setPosition(c.x, c.y - 22.f * s);
            btn.setFillColor(cfg::kDorado);
            target.draw(btn);
            break;
        }
        case CardId::HomingBomb: {
            const float wobble = std::sin(t * 6.f) * 3.f * s;
            sf::CircleShape bomb(22.f * s);
            bomb.setOrigin(22.f * s, 22.f * s);
            bomb.setPosition(c.x + wobble, c.y + 3.f * s);
            bomb.setFillColor(sf::Color(155, 28, 52));
            bomb.setOutlineThickness(2.5f * s);
            bomb.setOutlineColor(cfg::kDorado);
            target.draw(bomb);

            // Ojos brillantes
            sf::CircleShape eye(3.5f * s);
            eye.setOrigin(3.5f * s, 3.5f * s);
            eye.setFillColor(sf::Color(255, 235, 95));
            eye.setPosition(c.x + wobble - 7.f * s, c.y + 4.f * s);
            target.draw(eye);
            eye.setPosition(c.x + wobble + 7.f * s, c.y + 4.f * s);
            target.draw(eye);

            // Antena radar
            sf::RectangleShape mast({2.5f * s, 11.f * s});
            mast.setOrigin(1.25f * s, 11.f * s);
            mast.setPosition(c.x + wobble, c.y - 18.f * s);
            mast.setFillColor(cfg::kBlanco);
            target.draw(mast);

            sf::CircleShape tip(4.f * s);
            tip.setOrigin(4.f * s, 4.f * s);
            tip.setPosition(c.x + wobble, c.y - 29.f * s);
            tip.setFillColor(static_cast<int>(t * 8.f) % 2 == 0 ? sf::Color(255, 90, 120) : cfg::kDorado);
            target.draw(tip);
            break;
        }
        case CardId::PiercingFlame: {
            // Cruz de llamas azul cian atravesando un libro
            sf::RectangleShape book({22.f * s, 24.f * s});
            book.setOrigin(11.f * s, 12.f * s);
            book.setPosition(c);
            book.setFillColor(sf::Color(232, 214, 165, 160));
            book.setOutlineThickness(2.f * s);
            book.setOutlineColor(sf::Color(150, 110, 60));
            target.draw(book);

            sf::RectangleShape beamH({58.f * s, 12.f * s});
            beamH.setOrigin(29.f * s, 6.f * s);
            beamH.setPosition(c);
            beamH.setFillColor(sf::Color(35, 200, 255, 220));
            target.draw(beamH);

            sf::RectangleShape beamV({12.f * s, 54.f * s});
            beamV.setOrigin(6.f * s, 27.f * s);
            beamV.setPosition(c);
            beamV.setFillColor(sf::Color(35, 200, 255, 220));
            target.draw(beamV);

            sf::RectangleShape core({50.f * s, 5.f * s});
            core.setOrigin(25.f * s, 2.5f * s);
            core.setPosition(c);
            core.setFillColor(sf::Color(230, 255, 255));
            target.draw(core);
            break;
        }
        case CardId::GhostStep: {
            const float floatY = std::sin(t * 4.5f) * 3.5f * s;
            // Bloque traslúcido detrás
            sf::RectangleShape block({28.f * s, 28.f * s});
            block.setOrigin(14.f * s, 14.f * s);
            block.setPosition(c.x + 12.f * s, c.y + 4.f * s);
            block.setFillColor(sf::Color(232, 214, 165, 95));
            block.setOutlineThickness(1.5f * s);
            block.setOutlineColor(sf::Color(150, 110, 60, 140));
            target.draw(block);

            // Fantasma adelante
            sf::CircleShape dome(15.f * s);
            dome.setOrigin(15.f * s, 15.f * s);
            dome.setPosition(c.x - 4.f * s, c.y - 4.f * s + floatY);
            dome.setFillColor(sf::Color(90, 240, 195, 230));
            target.draw(dome);

            sf::RectangleShape body({30.f * s, 16.f * s});
            body.setOrigin(15.f * s, 0.f);
            body.setPosition(c.x - 4.f * s, c.y - 4.f * s + floatY);
            body.setFillColor(sf::Color(90, 240, 195, 230));
            target.draw(body);

            sf::CircleShape eye(2.8f * s);
            eye.setOrigin(2.8f * s, 2.8f * s);
            eye.setFillColor(sf::Color(18, 45, 40));
            eye.setPosition(c.x - 9.f * s, c.y - 5.f * s + floatY);
            target.draw(eye);
            eye.setPosition(c.x + 1.f * s, c.y - 5.f * s + floatY);
            target.draw(eye);
            break;
        }
        case CardId::DoublePowder: {
            for (float dx : {-11.f * s, 11.f * s}) {
                sf::CircleShape b(14.f * s);
                b.setOrigin(14.f * s, 14.f * s);
                b.setPosition(c.x + dx, c.y + 5.f * s);
                b.setFillColor(sf::Color(35, 30, 48));
                b.setOutlineThickness(2.f * s);
                b.setOutlineColor(accent);
                target.draw(b);
            }
            sf::RectangleShape h({18.f * s, 4.5f * s});
            h.setOrigin(9.f * s, 2.25f * s);
            h.setPosition(c.x, c.y - 16.f * s);
            h.setFillColor(cfg::kDorado);
            target.draw(h);
            sf::RectangleShape v({4.5f * s, 18.f * s});
            v.setOrigin(2.25f * s, 9.f * s);
            v.setPosition(c.x, c.y - 16.f * s);
            v.setFillColor(cfg::kDorado);
            target.draw(v);
            break;
        }
        case CardId::TurboShield: {
            sf::CircleShape ring(22.f * s);
            ring.setOrigin(22.f * s, 22.f * s);
            ring.setPosition(c);
            ring.setFillColor(sf::Color(232, 183, 55, 50));
            ring.setOutlineThickness(3.f * s);
            ring.setOutlineColor(cfg::kDorado);
            target.draw(ring);

            sf::ConvexShape arrow(3);
            arrow.setPoint(0, {-10.f * s, -12.f * s});
            arrow.setPoint(1, {14.f * s, 0.f});
            arrow.setPoint(2, {-10.f * s, 12.f * s});
            arrow.setPosition(c);
            arrow.setFillColor(cfg::kBlanco);
            target.draw(arrow);
            break;
        }
    }
}

void drawCardWidget(sf::RenderTarget& target, const sf::Font* font, sf::FloatRect rect, const CardDef& card,
                    float animTime, bool focusP1, bool focusP2, bool hovered, bool purchased,
                    bool alreadyOwned, bool canAfford, int purchasedBy) {
    const bool dimmed = purchased || alreadyOwned;
    const bool highlight = !dimmed && (focusP1 || focusP2 || hovered);

    if (highlight) {
        sf::RectangleShape glow({rect.width + 8.f, rect.height + 8.f});
        glow.setPosition(rect.left - 4.f, rect.top - 4.f);
        glow.setFillColor(sf::Color(card.accent.r, card.accent.g, card.accent.b, 55));
        target.draw(glow);
    }

    sf::RectangleShape body({rect.width, rect.height});
    body.setPosition(rect.left, rect.top);
    body.setFillColor(dimmed ? sf::Color(32, 24, 30) : sf::Color(44, 24, 36));
    body.setOutlineThickness(highlight ? 3.f : 1.8f);
    body.setOutlineColor(highlight ? card.accent : sf::Color(115, 78, 92));
    target.draw(body);

    // Banda superior de rareza
    sf::RectangleShape header({rect.width, 26.f});
    header.setPosition(rect.left, rect.top);
    header.setFillColor(dimmed ? sf::Color(60, 50, 58) : cfg::shade(card.accent, 0.72f));
    target.draw(header);

    const float cx = rect.left + rect.width / 2.f;
    ui::drawText(target, font, card.rarity, 11, {cx, rect.top + 6.f}, cfg::kBlanco, ui::Align::Center, true);

    // Ventana de arte
    sf::RectangleShape artBox({rect.width - 20.f, 92.f});
    artBox.setPosition(rect.left + 10.f, rect.top + 34.f);
    artBox.setFillColor(sf::Color(24, 15, 22));
    artBox.setOutlineThickness(1.f);
    artBox.setOutlineColor(sf::Color(85, 55, 70));
    target.draw(artBox);

    drawCardArtwork(target, card.id, {cx, rect.top + 80.f}, 0.92f, animTime);

    // Título y descripción
    ui::drawText(target, font, card.name, 16, {cx, rect.top + 134.f},
                 dimmed ? sf::Color(165, 155, 160) : card.accent, ui::Align::Center, true);

    ui::drawWrappedText(target, font, card.shortDesc, 13,
                        {rect.left + 12.f, rect.top + 162.f, rect.width - 24.f, 76.f},
                        dimmed ? sf::Color(150, 145, 150) : cfg::kBlanco, ui::Align::Center, 3.f);

    // Pie con precio o estado
    const float footerY = rect.top + rect.height - 40.f;
    sf::RectangleShape footer({rect.width - 16.f, 32.f});
    footer.setPosition(rect.left + 8.f, footerY);
    if (purchased) {
        footer.setFillColor(sf::Color(48, 70, 55));
        target.draw(footer);
        const std::string tag = purchasedBy >= 0 ? "COMPRADA J" + std::to_string(purchasedBy + 1) : "COMPRADA";
        ui::drawText(target, font, tag, 13, {cx, footerY + 8.f}, sf::Color(145, 240, 175), ui::Align::Center, true);
    } else if (alreadyOwned) {
        footer.setFillColor(sf::Color(55, 48, 62));
        target.draw(footer);
        ui::drawText(target, font, "YA LA TIENES", 12, {cx, footerY + 8.f}, sf::Color(200, 195, 210),
                     ui::Align::Center, true);
    } else {
        footer.setFillColor(canAfford ? sf::Color(68, 42, 22) : sf::Color(60, 26, 30));
        footer.setOutlineThickness(1.f);
        footer.setOutlineColor(canAfford ? cfg::kDorado : sf::Color(180, 70, 75));
        target.draw(footer);

        ui::drawCoinIcon(target, font, {cx - 24.f, footerY + 16.f}, 10.f, animTime, 1);
        const std::string price = std::to_string(card.cost) + (card.cost == 1 ? " mon." : " mon.");
        ui::drawText(target, font, price, 14, {cx - 8.f, footerY + 7.f},
                     canAfford ? cfg::kDorado : sf::Color(235, 110, 115), ui::Align::Left, true);
    }

    // Insignias de selección J1 / J2
    if (focusP1) drawBadge(target, font, {rect.left + 6.f, rect.top + 3.f}, "J1", cfg::kAlumno1);
    if (focusP2) {
        drawBadge(target, font, {rect.left + rect.width - 34.f, rect.top + 3.f}, "J2", sf::Color(60, 120, 210));
    }
}

// ---------------- CardShopOverlay ----------------

void CardShopOverlay::open(bool guaranteedNewFour, bool midRound, const std::string& headerTitle) {
    open_ = true;
    midRound_ = midRound;
    headerTitle_ = headerTitle;
    cursors_ = {0, 1};
    freeRerollLeft_ = true;
    feedback_ = guaranteedNewFour
                    ? "Nuevas mejoras disponibles: compra cartas con tus monedas!"
                    : "Elige cartas para fortalecer a tu alumno.";
    feedbackColor_ = cfg::kDorado;
    dealCards(guaranteedNewFour);
}

void CardShopOverlay::dealCards(bool guaranteedNewFour) {
    if (guaranteedNewFour) {
        slots_[0] = {CardId::ClockBomb, -1};
        slots_[1] = {CardId::HomingBomb, -1};
        slots_[2] = {CardId::PiercingFlame, -1};
        slots_[3] = {CardId::GhostStep, -1};
        return;
    }

    std::vector<CardId> pool = {
        CardId::ClockBomb,
        CardId::HomingBomb,
        CardId::PiercingFlame,
        CardId::GhostStep,
        CardId::DoublePowder,
        CardId::TurboShield,
    };
    for (int i = static_cast<int>(pool.size()) - 1; i > 0; --i) {
        const int j = Random::instance().range(0, i);
        std::swap(pool[static_cast<std::size_t>(i)], pool[static_cast<std::size_t>(j)]);
    }
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        slots_[i] = {pool[i], -1};
    }
}

sf::FloatRect CardShopOverlay::playerTabRect(int playerIdx) {
    return playerIdx == 0 ? sf::FloatRect{52.f, 112.f, 340.f, 44.f}
                          : sf::FloatRect{424.f, 112.f, 340.f, 44.f};
}

sf::FloatRect CardShopOverlay::cardRect(std::size_t idx) {
    constexpr float kCardW = 172.f;
    constexpr float kCardH = 290.f;
    constexpr float kGap = 14.f;
    constexpr float kStartX = (static_cast<float>(cfg::kWindowW) - (4.f * kCardW + 3.f * kGap)) / 2.f;
    return {kStartX + static_cast<float>(idx) * (kCardW + kGap), 174.f, kCardW, kCardH};
}

sf::FloatRect CardShopOverlay::rerollButtonRect() {
    return {128.f, 514.f, 260.f, 48.f};
}

sf::FloatRect CardShopOverlay::playButtonRect() {
    return {428.f, 514.f, 260.f, 48.f};
}

bool CardShopOverlay::tryBuySlot(int playerIdx, std::size_t slotIdx, std::array<PlayerLoadout, 2>& loadouts,
                                 std::array<Player*, 2> livePlayers, EventBus& bus) {
    OfferSlot& slot = slots_[slotIdx];
    const CardDef& card = cardInfo(slot.id);
    const std::string pName = "Alumno " + std::to_string(playerIdx + 1);

    if (slot.purchasedBy >= 0) {
        feedback_ = "Esa carta ya fue comprada en esta oferta.";
        feedbackColor_ = sf::Color(235, 130, 120);
        return false;
    }

    PlayerLoadout& loadout = loadouts[static_cast<std::size_t>(playerIdx)];
    if (!canBuyCard(loadout, slot.id)) {
        feedback_ = pName + " ya tiene " + card.name + ".";
        feedbackColor_ = sf::Color(235, 175, 100);
        return false;
    }

    if (loadout.coins < card.cost) {
        feedback_ = pName + " necesita " + std::to_string(card.cost) + " monedas para " + card.name + ".";
        feedbackColor_ = sf::Color(240, 100, 105);
        return false;
    }

    loadout.coins -= card.cost;
    Player* live = livePlayers[static_cast<std::size_t>(playerIdx)];
    if (live) live->spendCoins(card.cost);

    applyCardToLoadout(loadout, slot.id, live);
    slot.purchasedBy = playerIdx;

    feedback_ = pName + " compro " + card.name + "!";
    feedbackColor_ = sf::Color(125, 240, 165);
    bus.publish(CardPurchased{playerIdx, card.name, card.cost});
    return true;
}

void CardShopOverlay::tryReroll(int playerIdx, std::array<PlayerLoadout, 2>& loadouts,
                                std::array<Player*, 2> livePlayers) {
    if (freeRerollLeft_) {
        freeRerollLeft_ = false;
        dealCards(false);
        feedback_ = "Cartas renovadas gratis!";
        feedbackColor_ = cfg::kDorado;
        return;
    }

    PlayerLoadout& loadout = loadouts[static_cast<std::size_t>(playerIdx)];
    if (loadout.coins < cfg::kRerollCost) {
        feedback_ = "Alumno " + std::to_string(playerIdx + 1) + " necesita 1 moneda para cambiar cartas.";
        feedbackColor_ = sf::Color(240, 100, 105);
        return;
    }
    loadout.coins -= cfg::kRerollCost;
    if (Player* live = livePlayers[static_cast<std::size_t>(playerIdx)]) live->spendCoins(cfg::kRerollCost);
    dealCards(false);
    feedback_ = "Nuevas cartas repartidas (-1 moneda de Alumno " + std::to_string(playerIdx + 1) + ").";
    feedbackColor_ = cfg::kDorado;
}

void CardShopOverlay::handleEvent(const sf::Event& e, std::array<PlayerLoadout, 2>& loadouts,
                                  std::array<Player*, 2> livePlayers, EventBus& bus) {
    if (!open_) return;

    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mp(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y));
        for (int p = 0; p < 2; ++p) {
            if (playerTabRect(p).contains(mp)) {
                activeMouseBuyer_ = p;
                feedback_ = "Comprando para Alumno " + std::to_string(p + 1) + ".";
                feedbackColor_ = cfg::kDorado;
                return;
            }
        }
        for (std::size_t i = 0; i < slots_.size(); ++i) {
            if (cardRect(i).contains(mp)) {
                cursors_[static_cast<std::size_t>(activeMouseBuyer_)] = static_cast<int>(i);
                tryBuySlot(activeMouseBuyer_, i, loadouts, livePlayers, bus);
                return;
            }
        }
        if (rerollButtonRect().contains(mp)) {
            tryReroll(activeMouseBuyer_, loadouts, livePlayers);
            return;
        }
        if (playButtonRect().contains(mp)) {
            close();
            return;
        }
        return;
    }

    if (e.type != sf::Event::KeyPressed) return;

    switch (e.key.code) {
        // Alumno 1: A / D / W / S + Espacio
        case sf::Keyboard::A:
            cursors_[0] = (cursors_[0] >= 4) ? 3 : (cursors_[0] + 3) % 4;
            break;
        case sf::Keyboard::D:
            cursors_[0] = (cursors_[0] >= 4) ? 0 : (cursors_[0] + 1) % 4;
            break;
        case sf::Keyboard::S:
            cursors_[0] = 4;
            break;
        case sf::Keyboard::W:
            if (cursors_[0] == 4) cursors_[0] = 0;
            break;
        case sf::Keyboard::Space:
            if (cursors_[0] == 4) close();
            else tryBuySlot(0, static_cast<std::size_t>(cursors_[0]), loadouts, livePlayers, bus);
            break;

        // Alumno 2: Flechas + Enter
        case sf::Keyboard::Left:
            cursors_[1] = (cursors_[1] >= 4) ? 3 : (cursors_[1] + 3) % 4;
            break;
        case sf::Keyboard::Right:
            cursors_[1] = (cursors_[1] >= 4) ? 0 : (cursors_[1] + 1) % 4;
            break;
        case sf::Keyboard::Down:
            cursors_[1] = 4;
            break;
        case sf::Keyboard::Up:
            if (cursors_[1] == 4) cursors_[1] = 1;
            break;
        case sf::Keyboard::Return:
            if (cursors_[1] == 4) close();
            else tryBuySlot(1, static_cast<std::size_t>(cursors_[1]), loadouts, livePlayers, bus);
            break;

        // Atajos generales
        case sf::Keyboard::Tab:
            activeMouseBuyer_ = 1 - activeMouseBuyer_;
            break;
        case sf::Keyboard::R:
            tryReroll(activeMouseBuyer_, loadouts, livePlayers);
            break;
        case sf::Keyboard::C:
            close();
            break;
        case sf::Keyboard::T:
            if (midRound_) close();
            break;
        default:
            break;
    }
}

void CardShopOverlay::draw(sf::RenderTarget& target, const sf::Font* font,
                           const std::array<PlayerLoadout, 2>& loadouts, sf::Vector2i mousePos) const {
    if (!open_) return;

    const float w = static_cast<float>(cfg::kWindowW);
    const float h = static_cast<float>(cfg::kWindowH);
    const sf::Vector2f mp(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));

    sf::RectangleShape backdrop({w, h});
    backdrop.setFillColor(sf::Color(10, 6, 12, 215));
    target.draw(backdrop);

    sf::RectangleShape panel({768.f, 626.f});
    panel.setPosition(24.f, 42.f);
    panel.setFillColor(sf::Color(28, 15, 24, 248));
    panel.setOutlineThickness(2.5f);
    panel.setOutlineColor(cfg::kDorado);
    target.draw(panel);

    ui::drawText(target, font, "TIENDA DE CARTAS UNSA", 28, {w / 2.f, 54.f}, cfg::kDorado, ui::Align::Center, true);
    ui::drawText(target, font, headerTitle_, 14, {w / 2.f, 88.f}, cfg::kBlanco, ui::Align::Center);

    // Pestañas de Alumno 1 y Alumno 2
    for (int p = 0; p < 2; ++p) {
        const sf::FloatRect r = playerTabRect(p);
        const bool activeBuyer = activeMouseBuyer_ == p;
        const bool hovered = r.contains(mp);
        const sf::Color pColor = p == 0 ? cfg::kAlumno1 : cfg::kAlumno2;

        sf::RectangleShape tab({r.width, r.height});
        tab.setPosition(r.left, r.top);
        tab.setFillColor(activeBuyer ? sf::Color(66, 30, 46) : sf::Color(38, 22, 32));
        tab.setOutlineThickness((activeBuyer || hovered) ? 2.5f : 1.5f);
        tab.setOutlineColor(activeBuyer ? cfg::kDorado : pColor);
        target.draw(tab);

        const std::string title = "Alumno " + std::to_string(p + 1) + (activeBuyer ? " [Mouse]" : "");
        ui::drawText(target, font, title, 16, {r.left + 14.f, r.top + 11.f}, pColor, ui::Align::Left, true);

        ui::drawCoinIcon(target, font, {r.left + r.width - 78.f, r.top + 22.f}, 11.f, animTime_, 1);
        ui::drawText(target, font, std::to_string(loadouts[static_cast<std::size_t>(p)].coins), 18,
                     {r.left + r.width - 58.f, r.top + 10.f}, cfg::kDorado, ui::Align::Left, true);
    }

    // 4 cartas de la oferta
    const PlayerLoadout& mouseLoadout = loadouts[static_cast<std::size_t>(activeMouseBuyer_)];
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        const sf::FloatRect r = cardRect(i);
        const OfferSlot& slot = slots_[i];
        const CardDef& card = cardInfo(slot.id);
        const bool focus1 = cursors_[0] == static_cast<int>(i);
        const bool focus2 = cursors_[1] == static_cast<int>(i);
        const bool hovered = r.contains(mp);
        const bool purchased = slot.purchasedBy >= 0;
        const bool owned = !canBuyCard(mouseLoadout, slot.id);
        const bool afford = mouseLoadout.coins >= card.cost;

        drawCardWidget(target, font, r, card, animTime_, focus1, focus2, hovered, purchased, owned, afford,
                       slot.purchasedBy);
    }

    ui::drawText(target, font, feedback_, 15, {w / 2.f, 478.f}, feedbackColor_, ui::Align::Center, true);

    // Botones inferiores
    const sf::FloatRect rerollR = rerollButtonRect();
    const std::string rerollLabel = freeRerollLeft_ ? "[R] Cambiar Cartas (Gratis)" : "[R] Cambiar Cartas (1 mon.)";
    ui::drawButton(target, font, rerollR, rerollLabel, 15, false, rerollR.contains(mp), sf::Color(115, 200, 255));

    const sf::FloatRect playR = playButtonRect();
    const bool playSelected = cursors_[0] == 4 || cursors_[1] == 4;
    const std::string playLabel = midRound_ ? "Volver a la Partida" : "Jugar Ronda!";
    ui::drawButton(target, font, playR, playLabel, 18, playSelected, playR.contains(mp), cfg::kDorado);

    if (cursors_[0] == 4) drawBadge(target, font, {playR.left + 8.f, playR.top - 10.f}, "J1", cfg::kAlumno1);
    if (cursors_[1] == 4) {
        drawBadge(target, font, {playR.left + playR.width - 36.f, playR.top - 10.f}, "J2",
                  sf::Color(60, 120, 210));
    }

    ui::drawText(target, font, "J1: A/D elegir  W/S bajar  ESPACIO comprar/jugar   |   J2: Flechas + ENTER", 13,
                 {w / 2.f, 582.f}, sf::Color(215, 205, 210), ui::Align::Center);
    ui::drawText(target, font, "Mouse: clic en Alumno y en carta   |   TAB cambiar alumno   |   C iniciar rapido",
                 13, {w / 2.f, 608.f}, sf::Color(185, 175, 185), ui::Align::Center);
}

}  // namespace bm

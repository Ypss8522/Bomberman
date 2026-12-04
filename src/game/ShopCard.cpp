#include "game/ShopCard.hpp"
#include <algorithm>
#include <cmath>
#include "core/Config.hpp"
#include "game/World.hpp"
#include "ui/Ui.hpp"

namespace bm {

namespace {

constexpr float kPanelW = 1100.f;
constexpr float kPanelH = 790.f;

sf::Vector2f panelOrigin() {
    return {(static_cast<float>(cfg::kWindowW) - kPanelW) * 0.5f,
            (static_cast<float>(cfg::kWindowH) - kPanelH) * 0.5f};
}

const std::vector<CardDef>& buildCatalog() {
    static const std::vector<CardDef> kCards = {
        {
            CardId::ClockBomb,
            "Bomba Reloj",
            "EPICA",
            4,
            sf::Color(70, 145, 255),
            "Mecha de 6s detonable (E / Shift Der).",
            "Al comprar esta carta, Bomba Reloj empieza a salir al romper libros. Extiende la mecha a 6s y permite detonarla al instante con E (J1) o Shift Der / M (J2).",
            false,
        },
        {
            CardId::HomingBomb,
            "Bomba Sabueso",
            "LEGENDARIA",
            5,
            sf::Color(235, 68, 95),
            "Persigue sola al enemigo mas cercano.",
            "Al comprar esta carta, Bomba Sabueso podra salir al destruir libros. Tras 0.5s en el suelo, camina buscando al rival vivo mas cercano.",
            false,
        },
        {
            CardId::PiercingFlame,
            "Fuego Perforante",
            "EPICA",
            4,
            sf::Color(40, 215, 245),
            "Llamas de plasma que atraviesan libros.",
            "Al comprar esta carta, Fuego Perforante aparece al romper libros. Tus explosiones atraviesan multiples bloques destructibles sin frenarse.",
            false,
        },
        {
            CardId::GhostStep,
            "Capa Fantasma",
            "EPICA",
            3,
            sf::Color(60, 225, 170),
            "Camina a traves de bloques destructibles.",
            "Al comprar esta carta, Capa Fantasma cae de los libros destruidos. Permite cruzar bloques destructibles como atajos y emboscadas.",
            false,
        },
        {
            CardId::DoublePowder,
            "Doble Polvora",
            "COMUN",
            3,
            sf::Color(168, 105, 240),
            "+1 Bomba y +1 Alcance al instante.",
            "Al comprar esta carta, Doble Polvora sale en los libros destruidos y otorga +1 Bomba simultanea y +1 casilla de alcance al recogerla.",
            false,
        },
        {
            CardId::TurboShield,
            "Botas + Escudo",
            "COMUN",
            2,
            sf::Color(232, 183, 55),
            "+Velocidad y Escudo UNSA juntos.",
            "Al comprar esta carta, Botas + Escudo aparece en los libros destruidos dando velocidad extra y 6 segundos de Escudo UNSA protector.",
            false,
        },
        {
            CardId::Range,
            "Alcance +1",
            "BASICO",
            0,
            sf::Color(230, 90, 30),
            "Aumenta en 1 el largo de tus llamas.",
            "Poder basico disponible desde el inicio en los libros destruidos. Suma 1 casilla al radio de explosion de todas tus bombas.",
            true,
        },
        {
            CardId::Speed,
            "Velocidad +",
            "BASICO",
            0,
            sf::Color(40, 160, 220),
            "Camina mas rapido por el tablero.",
            "Poder basico disponible desde el inicio en los libros destruidos. Incrementa tu velocidad de movimiento para esquivar y perseguir mejor.",
            true,
        },
        {
            CardId::ExtraBomb,
            "Bomba Extra",
            "BASICO",
            0,
            sf::Color(130, 80, 200),
            "Coloca una bomba adicional a la vez.",
            "Poder basico disponible desde el inicio en los libros destruidos. Te permite tener mas bombas activas al mismo tiempo.",
            true,
        },
        {
            CardId::Shield,
            "Escudo UNSA",
            "BASICO",
            0,
            sf::Color(214, 168, 40),
            "Inmunidad temporal frente a explosiones.",
            "Poder basico disponible desde el inicio en los libros destruidos. Te protege de cualquier llama durante 6 segundos.",
            true,
        },
        {
            CardId::Kick,
            "Patada",
            "BASICO",
            0,
            sf::Color(110, 200, 70),
            "Empuja bombas caminando hacia ellas.",
            "Empuja bombas caminando hacia ellas. No la tienes al inicio: buscala en los libros.",
            true,
        },
    };
    return kCards;
}

PowerUpIcon basicIcon(CardId id) {
    switch (id) {
        case CardId::Range:     return PowerUpIcon::Cross;
        case CardId::Speed:     return PowerUpIcon::Arrow;
        case CardId::ExtraBomb: return PowerUpIcon::Bomb;
        case CardId::Shield:    return PowerUpIcon::Ring;
        case CardId::Kick:      return PowerUpIcon::Boot;
        default:                return PowerUpIcon::Cross;
    }
}

void drawSeedPacket(sf::RenderTarget& target, const sf::Font* font, sf::FloatRect r, const CardDef& card,
                    float animTime, bool selected, bool hovered, bool unlockedKnown, bool isUnlocked,
                    float flashAlpha) {
    const sf::Vector2f pos(r.left, selected ? r.top - 4.f : r.top);

    if (selected) {
        sf::RectangleShape glow({r.width + 8.f, r.height + 8.f});
        glow.setPosition(pos.x - 4.f, pos.y - 4.f);
        glow.setFillColor(sf::Color(card.accent.r, card.accent.g, card.accent.b, 70));
        target.draw(glow);
    }

    // Cuerpo de pergamino del sobre
    sf::RectangleShape body({r.width, r.height});
    body.setPosition(pos);
    body.setFillColor(sf::Color(226, 208, 160));
    body.setOutlineThickness(selected ? 3.5f : 2.f);
    body.setOutlineColor(selected ? cfg::kDorado
                                  : (hovered ? sf::Color(200, 155, 90) : sf::Color(110, 72, 38)));
    target.draw(body);

    // Franja superior con rareza
    sf::RectangleShape topBand({r.width, 18.f});
    topBand.setPosition(pos);
    topBand.setFillColor(cfg::shade(card.accent, 0.75f));
    target.draw(topBand);

    const float cx = pos.x + r.width * 0.5f;
    ui::drawText(target, font, card.rarity, 10, {cx, pos.y + 2.f}, cfg::kBlanco, ui::Align::Center, true);

    // Ventana de arte verde estilo sobre PvZ1
    sf::RectangleShape artBox({r.width - 16.f, 82.f});
    artBox.setPosition(pos.x + 8.f, pos.y + 24.f);
    artBox.setFillColor(sf::Color(40, 70, 40));
    artBox.setOutlineThickness(1.5f);
    artBox.setOutlineColor(sf::Color(92, 62, 34));
    target.draw(artBox);

    drawCardArtwork(target, card.id, {cx, pos.y + 65.f}, 0.95f, animTime);

    ui::drawText(target, font, card.name, 12, {cx, pos.y + 110.f}, sf::Color(50, 32, 18), ui::Align::Center, true);

    // Franja inferior
    const sf::FloatRect bot{pos.x + 6.f, pos.y + r.height - 28.f, r.width - 12.f, 22.f};
    sf::RectangleShape footer({bot.width, bot.height});
    footer.setPosition(bot.left, bot.top);

    if (card.basic) {
        footer.setFillColor(sf::Color(72, 86, 106));
        target.draw(footer);
        ui::drawText(target, font, "BASICO", 11, {cx, bot.top + 3.f}, cfg::kBlanco, ui::Align::Center, true);
    } else if (unlockedKnown && isUnlocked) {
        footer.setFillColor(sf::Color(48, 120, 62));
        target.draw(footer);
        ui::drawText(target, font, "ACTIVA", 11, {cx, bot.top + 3.f}, cfg::kBlanco, ui::Align::Center, true);
    } else {
        footer.setFillColor(sf::Color(82, 52, 28));
        target.draw(footer);
        ui::drawCoinIcon(target, font, {cx - 18.f, bot.top + 11.f}, 8.f, animTime, 1);
        ui::drawText(target, font, std::to_string(card.cost), 13, {cx - 4.f, bot.top + 2.f}, cfg::kDorado,
                     ui::Align::Left, true);
    }

    if (flashAlpha > 0.f) {
        sf::RectangleShape flash({r.width, r.height});
        flash.setPosition(pos);
        flash.setFillColor(sf::Color(255, 240, 170, static_cast<sf::Uint8>(200.f * flashAlpha)));
        target.draw(flash);
    }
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

bool isCardUnlocked(const UnlockedBonuses& unlocked, CardId id) {
    switch (id) {
        case CardId::ClockBomb:     return unlocked.clockBomb;
        case CardId::HomingBomb:    return unlocked.homingBomb;
        case CardId::PiercingFlame: return unlocked.piercingFlame;
        case CardId::GhostStep:     return unlocked.ghostStep;
        case CardId::DoublePowder:  return unlocked.doublePowder;
        case CardId::TurboShield:   return unlocked.turboShield;
        case CardId::Range:
        case CardId::Speed:
        case CardId::ExtraBomb:
        case CardId::Shield:
        case CardId::Kick:          return true;
    }
    return false;
}

void unlockCard(UnlockedBonuses& unlocked, CardId id) {
    switch (id) {
        case CardId::ClockBomb:     unlocked.clockBomb = true; break;
        case CardId::HomingBomb:    unlocked.homingBomb = true; break;
        case CardId::PiercingFlame: unlocked.piercingFlame = true; break;
        case CardId::GhostStep:     unlocked.ghostStep = true; break;
        case CardId::DoublePowder:  unlocked.doublePowder = true; break;
        case CardId::TurboShield:   unlocked.turboShield = true; break;
        case CardId::Range:
        case CardId::Speed:
        case CardId::ExtraBomb:
        case CardId::Shield:
        case CardId::Kick:          break;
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

            sf::CircleShape eye(3.5f * s);
            eye.setOrigin(3.5f * s, 3.5f * s);
            eye.setFillColor(sf::Color(255, 235, 95));
            eye.setPosition(c.x + wobble - 7.f * s, c.y + 4.f * s);
            target.draw(eye);
            eye.setPosition(c.x + wobble + 7.f * s, c.y + 4.f * s);
            target.draw(eye);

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
            sf::RectangleShape block({28.f * s, 28.f * s});
            block.setOrigin(14.f * s, 14.f * s);
            block.setPosition(c.x + 12.f * s, c.y + 4.f * s);
            block.setFillColor(sf::Color(232, 214, 165, 95));
            block.setOutlineThickness(1.5f * s);
            block.setOutlineColor(sf::Color(150, 110, 60, 140));
            target.draw(block);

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
        case CardId::Range:
        case CardId::Speed:
        case CardId::ExtraBomb:
        case CardId::Shield:
        case CardId::Kick: {
            sf::CircleShape disc(26.f * s);
            disc.setOrigin(26.f * s, 26.f * s);
            disc.setPosition(c);
            disc.setFillColor(accent);
            disc.setOutlineThickness(2.f * s);
            disc.setOutlineColor(cfg::kBlanco);
            target.draw(disc);
            drawPowerUpIcon(target, basicIcon(id), c, 1.6f * s);
            break;
        }
    }
}

// ---------------- AlmanacView ----------------

void AlmanacView::open(Mode mode, int humanBuyers) {
    open_ = true;
    mode_ = mode;
    humanBuyers_ = std::clamp(humanBuyers, 0, cfg::kMaxPlayers);
    selected_ = 0;
    activeBuyer_ = 0;
    purchaseFlash_ = 0.f;
    purchaseFlashIdx_ = -1;
    feedback_ = (mode == Mode::Shop)
                    ? "Desbloquea cartas con monedas para que salgan en los libros."
                    : "Selecciona cualquier sobre para ver su detalle.";
    feedbackColor_ = cfg::kDorado;
}

void AlmanacView::update(float dt) {
    animTime_ += dt;
    purchaseFlash_ = std::max(0.f, purchaseFlash_ - dt);
}

sf::FloatRect AlmanacView::packetRect(std::size_t idx) {
    const sf::Vector2f o = panelOrigin();
    constexpr float kW = 124.f;
    constexpr float kH = 156.f;
    constexpr float kGap = 14.f;
    const std::size_t col = idx % 4;
    const std::size_t row = idx / 4;
    return {o.x + 36.f + static_cast<float>(col) * (kW + kGap),
            o.y + 90.f + static_cast<float>(row) * (kH + kGap), kW, kH};
}

sf::FloatRect AlmanacView::actionButtonRect() {
    const sf::Vector2f o = panelOrigin();
    return {o.x + 682.f, o.y + 610.f, 300.f, 50.f};
}

sf::FloatRect AlmanacView::closeButtonRect() {
    const sf::Vector2f o = panelOrigin();
    return {o.x + 844.f, o.y + 706.f, 220.f, 52.f};
}

sf::FloatRect AlmanacView::playerTabRect(int playerIdx) {
    const sf::Vector2f o = panelOrigin();
    return {o.x + 36.f + static_cast<float>(playerIdx) * 200.f, o.y + 700.f, 190.f, 54.f};
}

void AlmanacView::tryBuy(int buyer, std::array<PlayerLoadout, cfg::kMaxPlayers>* loadouts,
                         UnlockedBonuses* unlocked, World* world, EventBus* bus) {
    if (mode_ != Mode::Shop || !loadouts || !unlocked || humanBuyers_ <= 0) return;

    const int safeBuyer = (buyer >= 0 && buyer < humanBuyers_) ? buyer : 0;
    const CardDef& card = allCards()[static_cast<std::size_t>(selected_)];
    const std::string pName = "J" + std::to_string(safeBuyer + 1);

    if (card.basic) {
        feedback_ = "Poder basico: ya aparece en los libros.";
        feedbackColor_ = sf::Color(175, 220, 255);
        return;
    }

    if (isCardUnlocked(*unlocked, card.id)) {
        feedback_ = card.name + " ya esta desbloqueada.";
        feedbackColor_ = sf::Color(245, 175, 85);
        return;
    }

    PlayerLoadout& loadout = (*loadouts)[static_cast<std::size_t>(safeBuyer)];
    if (loadout.coins < card.cost) {
        feedback_ = pName + " necesita " + std::to_string(card.cost) + " monedas para " + card.name + ".";
        feedbackColor_ = sf::Color(240, 100, 105);
        return;
    }

    loadout.coins -= card.cost;
    if (world) {
        if (Player* live = world->playerById(safeBuyer)) live->spendCoins(card.cost);
    }

    unlockCard(*unlocked, card.id);
    if (world) world->setUnlockedBonuses(*unlocked);
    if (bus) bus->publish(CardPurchased{safeBuyer, card.name, card.cost});

    feedback_ = pName + " desbloqueo " + card.name + " en los libros!";
    feedbackColor_ = sf::Color(135, 240, 165);
    purchaseFlash_ = 0.6f;
    purchaseFlashIdx_ = selected_;
}

void AlmanacView::handleEvent(const sf::Event& e, std::array<PlayerLoadout, cfg::kMaxPlayers>* loadouts,
                              UnlockedBonuses* unlocked, World* world, EventBus* bus) {
    if (!open_) return;

    const int n = static_cast<int>(allCards().size());

    if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mp(static_cast<float>(e.mouseButton.x), static_cast<float>(e.mouseButton.y));
        if (closeButtonRect().contains(mp)) {
            close();
            return;
        }
        for (std::size_t i = 0; i < allCards().size(); ++i) {
            if (packetRect(i).contains(mp)) {
                selected_ = static_cast<int>(i);
                return;
            }
        }
        if (mode_ == Mode::Shop) {
            for (int p = 0; p < humanBuyers_; ++p) {
                if (playerTabRect(p).contains(mp)) {
                    activeBuyer_ = p;
                    feedback_ = "Comprando para J" + std::to_string(p + 1) + ".";
                    feedbackColor_ = cfg::kDorado;
                    return;
                }
            }
            if (actionButtonRect().contains(mp)) {
                tryBuy(activeBuyer_, loadouts, unlocked, world, bus);
                return;
            }
        }
        return;
    }

    if (e.type != sf::Event::KeyPressed) return;

    switch (e.key.code) {
        case sf::Keyboard::Left:
        case sf::Keyboard::A:
            selected_ = (selected_ + n - 1) % n;
            break;
        case sf::Keyboard::Right:
        case sf::Keyboard::D:
            selected_ = (selected_ + 1) % n;
            break;
        case sf::Keyboard::Up:
        case sf::Keyboard::W:
            if (selected_ - 4 >= 0) selected_ -= 4;
            break;
        case sf::Keyboard::Down:
        case sf::Keyboard::S:
            if (selected_ + 4 < n) selected_ += 4;
            break;
        case sf::Keyboard::Space:
            if (mode_ == Mode::Shop) tryBuy(0, loadouts, unlocked, world, bus);
            break;
        case sf::Keyboard::Return:
            if (mode_ == Mode::Shop) tryBuy(humanBuyers_ >= 2 ? 1 : 0, loadouts, unlocked, world, bus);
            break;
        case sf::Keyboard::U:
            if (mode_ == Mode::Shop) tryBuy(humanBuyers_ >= 3 ? 2 : 0, loadouts, unlocked, world, bus);
            break;
        case sf::Keyboard::Numpad0:
            if (mode_ == Mode::Shop) tryBuy(humanBuyers_ >= 4 ? 3 : 0, loadouts, unlocked, world, bus);
            break;
        case sf::Keyboard::Tab:
            if (mode_ == Mode::Shop && humanBuyers_ > 1) {
                activeBuyer_ = (activeBuyer_ + 1) % humanBuyers_;
                feedback_ = "Comprando para J" + std::to_string(activeBuyer_ + 1) + ".";
                feedbackColor_ = cfg::kDorado;
            }
            break;
        case sf::Keyboard::Escape:
            close();
            break;
        case sf::Keyboard::BackSpace:
            if (mode_ == Mode::Catalog) close();
            break;
        case sf::Keyboard::T:
        case sf::Keyboard::C:
            if (mode_ == Mode::Shop) close();
            break;
        default:
            break;
    }
}

void AlmanacView::draw(sf::RenderTarget& target, const sf::Font* font,
                       const std::array<PlayerLoadout, cfg::kMaxPlayers>* loadouts,
                       const UnlockedBonuses* unlocked, sf::Vector2i mousePos) const {
    if (!open_) return;

    const sf::Vector2f o = panelOrigin();
    const sf::Vector2f mp(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));

    if (mode_ == Mode::Shop) {
        sf::RectangleShape veil({static_cast<float>(cfg::kWindowW), static_cast<float>(cfg::kWindowH)});
        veil.setFillColor(sf::Color(0, 0, 0, 200));
        target.draw(veil);
    }

    // Marco exterior de madera
    sf::RectangleShape frame({kPanelW, kPanelH});
    frame.setPosition(o);
    frame.setFillColor(sf::Color(70, 42, 24));
    frame.setOutlineThickness(3.f);
    frame.setOutlineColor(cfg::kDorado);
    target.draw(frame);

    // Placa superior del título
    sf::RectangleShape plaque({500.f, 52.f});
    plaque.setPosition(o.x + 300.f, o.y + 12.f);
    plaque.setFillColor(sf::Color(96, 58, 32));
    plaque.setOutlineThickness(2.f);
    plaque.setOutlineColor(cfg::kDorado);
    target.draw(plaque);

    const std::string title =
        (mode_ == Mode::Catalog) ? "ALMANAQUE DE PODERES UNSA" : "TIENDA - ALMANAQUE DE CARTAS";
    ui::drawText(target, font, title, 26, {o.x + 550.f, o.y + 21.f}, cfg::kDorado, ui::Align::Center, true);

    // Zona de la cuadrícula de sobres (izquierda)
    sf::RectangleShape gridBox({562.f, 600.f});
    gridBox.setPosition(o.x + 24.f, o.y + 80.f);
    gridBox.setFillColor(sf::Color(34, 52, 34));
    gridBox.setOutlineThickness(2.5f);
    gridBox.setOutlineColor(sf::Color(110, 72, 38));
    target.draw(gridBox);

    const auto& cards = allCards();
    for (std::size_t i = 0; i < cards.size(); ++i) {
        const sf::FloatRect pr = packetRect(i);
        const bool sel = static_cast<int>(i) == selected_;
        const bool hov = pr.contains(mp);
        const bool isUnl = unlocked ? isCardUnlocked(*unlocked, cards[i].id) : false;
        const float flashA =
            (purchaseFlash_ > 0.f && static_cast<int>(i) == purchaseFlashIdx_) ? (purchaseFlash_ / 0.6f) : 0.f;
        drawSeedPacket(target, font, pr, cards[i], animTime_, sel, hov, unlocked != nullptr, isUnl, flashA);
    }

    ui::drawText(target, font, feedback_, 15, {o.x + 305.f, o.y + 612.f}, feedbackColor_, ui::Align::Center, true);
    const std::string help =
        (mode_ == Mode::Shop)
            ? (humanBuyers_ <= 1 ? "Flechas/WASD elegir | ESPACIO/ENTER desbloquear | T/ESC cerrar"
                                 : "Flechas/WASD elegir | ESP/ENT/U/Num0 comprar | TAB alumno | T/ESC cerrar")
            : "Flechas/WASD o clic para ver cada poder   |   ESC volver";
    ui::drawText(target, font, help, 12, {o.x + 305.f, o.y + 648.f}, sf::Color(220, 215, 195), ui::Align::Center);

    // Panel de detalle (derecha)
    const CardDef& cur = cards[static_cast<std::size_t>(selected_)];
    const float x0 = o.x + 600.f;

    // Vitrina estilo césped/tablero
    constexpr int kTileCols = 8;
    constexpr int kTileRows = 4;
    constexpr float kCellW = 58.f;
    constexpr float kCellH = 60.f;
    sf::RectangleShape cell({kCellW, kCellH});
    for (int ry = 0; ry < kTileRows; ++ry) {
        for (int cx = 0; cx < kTileCols; ++cx) {
            cell.setPosition(x0 + static_cast<float>(cx) * kCellW, o.y + 90.f + static_cast<float>(ry) * kCellH);
            cell.setFillColor(((cx + ry) % 2 == 0) ? cfg::kPisoA : cfg::kPisoB);
            target.draw(cell);
        }
    }
    sf::RectangleShape showcaseFrame({464.f, 240.f});
    showcaseFrame.setPosition(x0, o.y + 90.f);
    showcaseFrame.setFillColor(sf::Color::Transparent);
    showcaseFrame.setOutlineThickness(4.f);
    showcaseFrame.setOutlineColor(cfg::kDorado);
    target.draw(showcaseFrame);

    sf::CircleShape shadow(40.f);
    shadow.setOrigin(40.f, 40.f);
    shadow.setScale(1.2f, 0.4f);
    shadow.setPosition(x0 + 232.f, o.y + 275.f);
    shadow.setFillColor(sf::Color(0, 0, 0, 95));
    target.draw(shadow);

    drawCardArtwork(target, cur.id, {x0 + 232.f, o.y + 212.f + std::sin(animTime_ * 2.f) * 4.f}, 2.1f, animTime_);

    // Placa del nombre
    sf::RectangleShape namePlate({464.f, 46.f});
    namePlate.setPosition(x0, o.y + 340.f);
    namePlate.setFillColor(sf::Color(96, 58, 32));
    namePlate.setOutlineThickness(2.f);
    namePlate.setOutlineColor(cfg::kDorado);
    target.draw(namePlate);
    ui::drawText(target, font, cur.name, 24, {x0 + 232.f, o.y + 348.f}, cfg::kDorado, ui::Align::Center, true);

    // Pergamino de descripción
    sf::RectangleShape scroll({464.f, 200.f});
    scroll.setPosition(x0, o.y + 394.f);
    scroll.setFillColor(sf::Color(238, 226, 196));
    scroll.setOutlineThickness(2.f);
    scroll.setOutlineColor(sf::Color(110, 72, 38));
    target.draw(scroll);

    ui::drawWrappedText(target, font, cur.longDesc, 16, {x0 + 18.f, o.y + 408.f, 428.f, 140.f},
                        sf::Color(62, 40, 24), ui::Align::Left, 5.f);

    const std::string costStr =
        cur.basic ? "Costo: gratis"
                  : ("Costo: " + std::to_string(cur.cost) + (cur.cost == 1 ? " moneda" : " monedas"));
    ui::drawText(target, font, costStr, 15, {x0 + 18.f, o.y + 562.f}, sf::Color(170, 40, 30), ui::Align::Left, true);
    ui::drawText(target, font, "Rareza: " + cur.rarity, 15, {x0 + 446.f, o.y + 562.f}, sf::Color(86, 54, 30),
                 ui::Align::Right, true);

    // Zona de acción bajo el pergamino
    if (mode_ == Mode::Shop) {
        const sf::FloatRect actR = actionButtonRect();
        const bool alreadyUnl = unlocked ? isCardUnlocked(*unlocked, cur.id) : false;
        std::string btnLabel = "Desbloquear (" + std::to_string(cur.cost) + " mon.)";
        sf::Color btnAccent = cfg::kDorado;
        if (cur.basic) {
            btnLabel = "Poder basico";
            btnAccent = sf::Color(150, 175, 205);
        } else if (alreadyUnl) {
            btnLabel = "Ya desbloqueada";
            btnAccent = sf::Color(130, 220, 150);
        }
        const bool canClick = !cur.basic && !alreadyUnl;
        ui::drawButton(target, font, actR, btnLabel, 17, false, canClick && actR.contains(mp), btnAccent);
    } else {
        const std::string infoLine =
            cur.basic ? "Aparece siempre en los libros" : "Desbloqueala en partida con [T]";
        ui::drawText(target, font, infoLine, 16, {x0 + 232.f, o.y + 622.f}, cfg::kDorado, ui::Align::Center, true);
    }

    // Barra inferior: pestañas de monedas (en tienda) + botón cerrar
    if (mode_ == Mode::Shop && loadouts) {
        const std::array<sf::Color, cfg::kMaxPlayers> pCols{
            cfg::kAlumno1, cfg::kAlumno2, cfg::kAlumno3, cfg::kAlumno4};
        for (int p = 0; p < humanBuyers_; ++p) {
            const sf::FloatRect tr = playerTabRect(p);
            const bool isActive = (activeBuyer_ == p);
            const sf::Color pCol = pCols[static_cast<std::size_t>(p)];

            sf::RectangleShape tab({tr.width, tr.height});
            tab.setPosition(tr.left, tr.top);
            tab.setFillColor(isActive ? sf::Color(92, 46, 36) : sf::Color(52, 32, 22));
            tab.setOutlineThickness((isActive || tr.contains(mp)) ? 3.f : 1.5f);
            tab.setOutlineColor(isActive ? cfg::kDorado : pCol);
            target.draw(tab);

            const std::string pLabel =
                "J" + std::to_string(p + 1) + (humanBuyers_ > 1 && isActive ? " *" : "");
            ui::drawText(target, font, pLabel, 16, {tr.left + 14.f, tr.top + 16.f}, pCol, ui::Align::Left, true);

            ui::drawCoinIcon(target, font, {tr.left + tr.width - 64.f, tr.top + 27.f}, 11.f, animTime_, 1);
            ui::drawText(target, font, std::to_string((*loadouts)[static_cast<std::size_t>(p)].coins), 18,
                         {tr.left + tr.width - 44.f, tr.top + 15.f}, cfg::kDorado, ui::Align::Left, true);
        }
    }

    const sf::FloatRect closeR = closeButtonRect();
    const std::string closeLabel = (mode_ == Mode::Shop) ? "Cerrar [T]" : "Volver al Menu";
    ui::drawButton(target, font, closeR, closeLabel, 17, false, closeR.contains(mp), cfg::kDorado);
}

}  // namespace bm

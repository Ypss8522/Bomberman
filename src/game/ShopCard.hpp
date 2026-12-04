#pragma once
#include <array>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "core/Config.hpp"
#include "core/EventBus.hpp"
#include "game/Player.hpp"
#include "game/PowerUp.hpp"

namespace bm {

class World;

enum class CardId {
    ClockBomb,
    HomingBomb,
    PiercingFlame,
    GhostStep,
    DoublePowder,
    TurboShield,
    Range,
    Speed,
    ExtraBomb,
    Shield,
    Kick
};

struct CardDef {
    CardId id;
    std::string name;
    std::string rarity;
    int cost;
    sf::Color accent;
    std::string shortDesc;
    std::string longDesc;
    bool basic;
};

// Catálogo maestro de cartas y poderes básicos (11 entradas en total).
const std::vector<CardDef>& allCards();
const CardDef& cardInfo(CardId id);

bool isCardUnlocked(const UnlockedBonuses& unlocked, CardId id);
void unlockCard(UnlockedBonuses& unlocked, CardId id);

// Ilustración vectorial animada para cada carta o poder básico.
void drawCardArtwork(sf::RenderTarget& target, CardId id, sf::Vector2f center, float scale, float animTime);

// Almanaque estilo PvZ1 reutilizado tanto para el Catálogo del menú como para la Tienda en partida.
class AlmanacView {
public:
    enum class Mode { Catalog, Shop };

    void open(Mode mode, int humanBuyers = 1);
    void close() { open_ = false; }
    bool isOpen() const { return open_; }

    void handleEvent(const sf::Event& event, std::array<PlayerLoadout, cfg::kMaxPlayers>* loadouts,
                       UnlockedBonuses* unlocked, World* world, EventBus* bus);
    void update(float dt);
    void draw(sf::RenderTarget& target, const sf::Font* font,
              const std::array<PlayerLoadout, cfg::kMaxPlayers>* loadouts, const UnlockedBonuses* unlocked,
              sf::Vector2i mousePos) const;

private:
    void tryBuy(int buyer, std::array<PlayerLoadout, cfg::kMaxPlayers>* loadouts, UnlockedBonuses* unlocked,
                World* world, EventBus* bus);

    static sf::FloatRect packetRect(std::size_t idx);
    static sf::FloatRect actionButtonRect();
    static sf::FloatRect closeButtonRect();
    static sf::FloatRect playerTabRect(int playerIdx);

    bool open_{false};
    Mode mode_{Mode::Catalog};
    int humanBuyers_{1};
    int selected_{0};
    int activeBuyer_{0};
    std::string feedback_;
    sf::Color feedbackColor_{cfg::kDorado};
    float animTime_{0.f};
    float purchaseFlash_{0.f};
    int purchaseFlashIdx_{-1};
};

}  // namespace bm

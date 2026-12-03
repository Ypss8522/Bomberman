#pragma once
#include <array>
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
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
    TurboShield
};

struct CardDef {
    CardId id;
    std::string name;
    std::string rarity;
    int cost;
    sf::Color accent;
    std::string shortDesc;
    std::string longDesc;
};

// Catálogo maestro de cartas: al comprarlas, desbloquean el bonificador para que salga al destruir libros.
const std::vector<CardDef>& allCards();
const CardDef& cardInfo(CardId id);

bool isCardUnlocked(const UnlockedBonuses& unlocked, CardId id);
void unlockCard(UnlockedBonuses& unlocked, CardId id);

// Ilustración vectorial animada para cada carta (usada en la tienda y en el catálogo del menú).
void drawCardArtwork(sf::RenderTarget& target, CardId id, sf::Vector2f center, float scale, float animTime);

// Dibuja una carta completa estilo coleccionable en `rect`.
void drawCardWidget(sf::RenderTarget& target, const sf::Font* font, sf::FloatRect rect, const CardDef& card,
                    float animTime, bool focusP1, bool focusP2, bool hovered, bool purchased,
                    bool alreadyUnlocked, bool canAfford, int purchasedBy = -1);

// Tienda interactiva de 4 cartas donde se compran desbloqueos de bonificadores con monedas.
class CardShopOverlay {
public:
    void open(bool midRound, bool vsAI, const UnlockedBonuses& unlocked, const std::string& headerTitle);
    void close() { open_ = false; }
    bool isOpen() const { return open_; }
    bool isMidRound() const { return midRound_; }

    void handleEvent(const sf::Event& event, std::array<PlayerLoadout, 2>& loadouts,
                       UnlockedBonuses& unlocked, World* world, EventBus& bus);
    void update(float dt) { animTime_ += dt; }
    void draw(sf::RenderTarget& target, const sf::Font* font, const std::array<PlayerLoadout, 2>& loadouts,
              const UnlockedBonuses& unlocked, sf::Vector2i mousePos) const;

private:
    struct OfferSlot {
        CardId id{CardId::ClockBomb};
        int purchasedBy{-1};  // -1 = disponible, 0 = Alumno 1, 1 = Alumno 2
    };

    void dealCards(const UnlockedBonuses& unlocked);
    bool tryBuySlot(int playerIdx, std::size_t slotIdx, std::array<PlayerLoadout, 2>& loadouts,
                    UnlockedBonuses& unlocked, World* world, EventBus& bus);
    void tryReroll(int playerIdx, std::array<PlayerLoadout, 2>& loadouts,
                   const UnlockedBonuses& unlocked, World* world);

    static sf::FloatRect playerTabRect(int playerIdx, bool vsAI);
    static sf::FloatRect cardRect(std::size_t idx);
    static sf::FloatRect rerollButtonRect();
    static sf::FloatRect playButtonRect();

    bool open_{false};
    bool midRound_{false};
    bool vsAI_{false};
    std::string headerTitle_;
    std::array<OfferSlot, 4> slots_{};
    std::array<int, 2> cursors_{0, 1};  // 0..3 = cartas, 4 = botón ¡Jugar!
    int activeMouseBuyer_{0};
    bool freeRerollLeft_{true};
    std::string feedback_;
    sf::Color feedbackColor_{cfg::kDorado};
    float animTime_{0.f};
};

}  // namespace bm

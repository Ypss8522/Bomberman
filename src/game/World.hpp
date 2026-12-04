#pragma once
#include <memory>
#include <string>
#include <vector>
#include <SFML/Graphics/Color.hpp>
#include "core/EventBus.hpp"
#include "core/Exceptions.hpp"
#include "game/Bomb.hpp"
#include "game/Coin.hpp"
#include "game/Flame.hpp"
#include "game/Map.hpp"
#include "game/Player.hpp"
#include "game/PowerUp.hpp"

namespace bm {

struct PlayerSpec {
    int id;
    std::string name;
    sf::Color color;
    Point spawn;
    PlayerLoadout loadout{};
};

// El "modelo" del juego: mapa + entidades + reglas. No sabe nada de ventanas ni teclado.
class World {
public:
    World(EventBus& bus, const std::vector<PlayerSpec>& specs, UnlockedBonuses unlocked = {},
          MapTheme theme = classicMapTheme(), bool iceFloor = false);
    World(EventBus& bus, Map customMap, const std::vector<PlayerSpec>& specs, UnlockedBonuses unlocked = {},
          bool iceFloor = false);

    void update(float dt);
    void draw(sf::RenderTarget& target) const;

    void setUnlockedBonuses(const UnlockedBonuses& unlocked) { unlocked_ = unlocked; }
    const UnlockedBonuses& unlockedBonuses() const { return unlocked_; }
    bool isIceFloor() const { return iceFloor_; }

    // Consultas
    Player* playerById(int id) const;
    Bomb* bombAt(Point p) const;
    PowerUp* powerUpAt(Point p) const;
    Coin* coinAt(Point p) const;
    bool isFlameAt(Point p) const;
    bool canWalk(Point p) const;
    bool canWalkFor(Point p, const Player& player) const;
    bool canBombEnter(Point p, const Bomb* self) const;
    Direction bestHomingDir(Point from, int ownerId, const Bomb* self) const;
    int bombsOf(int playerId) const;

    // Acciones: lanzan InvalidActionException si no se pueden ejecutar.
    void placeBomb(Player& player);
    void detonateClockBombs(Player& player);
    void notifyBombKicked(Point tile) { bus_.publish(BombKicked{tile}); }

    // Eventos de escenario y tutorial
    void spawnHazardBomb(Point p, int range, float fuse);
    void spawnPowerUp(Point p, PowerUpType type);
    void spawnCoin(Point p, int value = 1);
    void setBlockDropsEnabled(bool enabled) { blockDropsEnabled_ = enabled; }
    void crushTile(Point p);
    bool eliminatePlayer(int id);

    bool isRoundOver() const { return aliveCount() <= 1; }
    int winnerId() const;  // -1 si hubo empate
    int aliveCount() const;

    const Map& map() const { return map_; }
    const std::vector<std::unique_ptr<Player>>& players() const { return players_; }
    const std::vector<std::unique_ptr<Bomb>>& bombs() const { return bombs_; }
    const std::vector<std::unique_ptr<PowerUp>>& powerUps() const { return powerUps_; }

private:
    void resolveExplosions();
    void explode(Bomb& bomb, std::vector<Bomb*>& queue);
    void destroyBlock(Point p);
    void collectPowerUps();
    void collectCoins();
    void applyDamage();

    EventBus& bus_;
    Map map_;
    UnlockedBonuses unlocked_;
    bool iceFloor_{false};
    bool blockDropsEnabled_{true};
    std::vector<std::unique_ptr<Player>> players_;
    std::vector<std::unique_ptr<Bomb>> bombs_;
    std::vector<std::unique_ptr<Flame>> flames_;
    std::vector<std::unique_ptr<PowerUp>> powerUps_;
    std::vector<std::unique_ptr<Coin>> coins_;
};

}  // namespace bm

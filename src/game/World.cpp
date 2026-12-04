#include "game/World.hpp"
#include <algorithm>
#include <limits>
#include <queue>
#include "core/Config.hpp"
#include "core/Exceptions.hpp"
#include "core/Logger.hpp"
#include "core/Random.hpp"

namespace bm {

namespace {

std::vector<Point> spawnPoints(const std::vector<PlayerSpec>& specs) {
    std::vector<Point> pts;
    pts.reserve(specs.size());
    for (const auto& s : specs) pts.push_back(s.spawn);
    return pts;
}

// Plantilla: borra de cualquier contenedor de unique_ptr<Entity> las entidades "expiradas".
template <typename Vec>
void removeExpired(Vec& v) {
    v.erase(std::remove_if(v.begin(), v.end(), [](const auto& e) { return e->isExpired(); }), v.end());
}

}  // namespace

World::World(EventBus& bus, const std::vector<PlayerSpec>& specs, UnlockedBonuses unlocked, MapTheme theme,
             bool iceFloor)
    : World(bus, Map::generate(cfg::kCols, cfg::kRows, spawnPoints(specs), cfg::kBlockDensity), specs, unlocked,
            iceFloor) {
    map_.setTheme(theme);
}

World::World(EventBus& bus, Map customMap, const std::vector<PlayerSpec>& specs, UnlockedBonuses unlocked,
             bool iceFloor)
    : bus_(bus),
      map_(std::move(customMap)),
      unlocked_(unlocked),
      iceFloor_(iceFloor) {
    for (const auto& s : specs) {
        auto p = std::make_unique<Player>(s.id, s.name, s.spawn, s.color);
        p->applyLoadout(s.loadout);
        players_.push_back(std::move(p));
    }
}

void World::update(float dt) {
    for (auto& p : players_) p->update(dt, *this);
    for (auto& b : bombs_) b->update(dt, *this);

    resolveExplosions();

    for (auto& f : flames_) f->update(dt, *this);
    for (auto& pu : powerUps_) pu->update(dt, *this);
    for (auto& c : coins_) c->update(dt, *this);

    collectPowerUps();
    collectCoins();
    applyDamage();

    removeExpired(bombs_);
    removeExpired(flames_);
    removeExpired(powerUps_);
    removeExpired(coins_);
}

void World::draw(sf::RenderTarget& target) const {
    map_.draw(target);
    for (const auto& c : coins_) c->draw(target);
    for (const auto& pu : powerUps_) pu->draw(target);
    for (const auto& f : flames_) f->draw(target);
    for (const auto& b : bombs_) b->draw(target);
    for (const auto& p : players_) p->draw(target);
}

// ---------------- consultas ----------------

Player* World::playerById(int id) const {
    for (const auto& p : players_)
        if (p->id() == id) return p.get();
    return nullptr;
}

Bomb* World::bombAt(Point p) const {
    for (const auto& b : bombs_)
        if (!b->isExpired() && b->tile() == p) return b.get();
    return nullptr;
}

PowerUp* World::powerUpAt(Point p) const {
    for (const auto& pu : powerUps_)
        if (!pu->isExpired() && pu->tile() == p) return pu.get();
    return nullptr;
}

Coin* World::coinAt(Point p) const {
    for (const auto& c : coins_)
        if (!c->isExpired() && c->tile() == p) return c.get();
    return nullptr;
}

bool World::isFlameAt(Point p) const {
    return std::any_of(flames_.begin(), flames_.end(),
                       [&](const auto& f) { return !f->isExpired() && f->covers(p); });
}

bool World::canWalk(Point p) const {
    return !map_.isSolid(p) && bombAt(p) == nullptr;
}

bool World::canWalkFor(Point p, const Player& player) const {
    if (!map_.inBounds(p)) return false;
    if (bombAt(p) != nullptr) return false;
    const Tile t = map_.at(p);
    if (t == Tile::Wall) return false;
    if (t == Tile::Block) return player.hasGhostStep();
    return true;
}

bool World::canBombEnter(Point p, const Bomb* self) const {
    if (map_.isSolid(p)) return false;
    if (Bomb* other = bombAt(p); other != nullptr && other != self) return false;
    for (const auto& pl : players_)
        if (pl->isAlive() && pl->tile() == p) return false;
    return true;
}

Direction World::bestHomingDir(Point from, int ownerId, const Bomb* self) const {
    std::vector<Point> targets;
    for (const auto& pl : players_) {
        if (pl->isAlive() && pl->id() != ownerId) targets.push_back(pl->tile());
    }
    if (targets.empty()) return Direction::None;

    // Si ya está justo al lado de un enemigo, no necesita moverse más.
    for (const Point& t : targets) {
        if (manhattan(from, t) <= 1) return Direction::None;
    }

    const int cols = map_.cols();
    const int rows = map_.rows();
    const auto idx = [cols](Point p) { return static_cast<std::size_t>(p.y * cols + p.x); };

    std::vector<bool> visited(static_cast<std::size_t>(cols * rows), false);
    struct Node {
        Point p;
        Direction firstDir;
    };
    std::queue<Node> q;
    visited[idx(from)] = true;

    for (Direction d : {Direction::Up, Direction::Down, Direction::Left, Direction::Right}) {
        const Point nb = from + toVector(d);
        if (!map_.inBounds(nb)) continue;
        if (!canBombEnter(nb, self) || isFlameAt(nb)) continue;
        visited[idx(nb)] = true;
        q.push({nb, d});
    }

    while (!q.empty()) {
        const Node cur = q.front();
        q.pop();

        for (const Point& t : targets) {
            if (manhattan(cur.p, t) <= 1) return cur.firstDir;
        }

        for (Direction d : {Direction::Up, Direction::Down, Direction::Left, Direction::Right}) {
            const Point nb = cur.p + toVector(d);
            if (!map_.inBounds(nb)) continue;
            const std::size_t i = idx(nb);
            if (visited[i]) continue;
            if (!canBombEnter(nb, self) || isFlameAt(nb)) continue;
            visited[i] = true;
            q.push({nb, cur.firstDir});
        }
    }

    // Respaldo si el camino directo está bloqueado por libros: acercarse al enemigo más cercano.
    const Point goal = *std::min_element(targets.begin(), targets.end(), [&](const Point& a, const Point& b) {
        return manhattan(from, a) < manhattan(from, b);
    });
    int bestDist = manhattan(from, goal);
    Direction bestDir = Direction::None;
    for (Direction d : {Direction::Up, Direction::Down, Direction::Left, Direction::Right}) {
        const Point nb = from + toVector(d);
        if (!map_.inBounds(nb)) continue;
        if (!canBombEnter(nb, self) || isFlameAt(nb)) continue;
        const int dist = manhattan(nb, goal);
        if (dist < bestDist) {
            bestDist = dist;
            bestDir = d;
        }
    }
    return bestDir;
}

int World::bombsOf(int playerId) const {
    return static_cast<int>(std::count_if(bombs_.begin(), bombs_.end(), [&](const auto& b) {
        return !b->isExpired() && b->owner() == playerId;
    }));
}

int World::aliveCount() const {
    return static_cast<int>(std::count_if(players_.begin(), players_.end(),
                                          [](const auto& p) { return p->isAlive(); }));
}

int World::winnerId() const {
    for (const auto& p : players_)
        if (p->isAlive()) return p->id();
    return -1;
}

// ---------------- acciones ----------------

void World::placeBomb(Player& player) {
    if (!player.isAlive()) throw InvalidActionException("el jugador esta eliminado");
    if (map_.at(player.tile()) != Tile::Empty)
        throw InvalidActionException("no puedes poner bomba dentro de un bloque");
    if (bombAt(player.tile())) throw InvalidActionException("ya hay una bomba en esta casilla");
    if (bombsOf(player.id()) >= player.stats().maxBombs)
        throw InvalidActionException("no te quedan bombas disponibles");

    const BombOptions opts{player.hasClockBomb(), player.hasHomingBomb(), player.hasPiercingFlame()};
    bombs_.push_back(std::make_unique<Bomb>(player.tile(), player.id(), player.stats().range, opts));
    bus_.publish(BombPlaced{player.id(), player.tile()});
}

void World::detonateClockBombs(Player& player) {
    if (!player.isAlive()) throw InvalidActionException("el jugador esta eliminado");
    if (!player.hasClockBomb()) throw InvalidActionException("no tienes Bomba Reloj");

    bool triggered = false;
    for (auto& b : bombs_) {
        if (!b->isExpired() && b->owner() == player.id() && b->isClockBomb() && !b->isFuseOver()) {
            b->detonateNow();
            triggered = true;
        }
    }
    if (!triggered) throw InvalidActionException("no tienes bombas reloj activas");
}

void World::spawnHazardBomb(Point p, int range, float fuse) {
    if (!map_.inBounds(p)) return;
    if (Bomb* existing = bombAt(p)) {
        existing->detonateNow();
        return;
    }
    bombs_.push_back(std::make_unique<Bomb>(p, -1, range, BombOptions{false, false, false, true}, fuse));
}

void World::spawnPowerUp(Point p, PowerUpType type) {
    if (!map_.inBounds(p)) return;
    powerUps_.push_back(std::make_unique<PowerUp>(p, PowerUpFactory::create(type)));
    bus_.publish(PowerUpSpawned{p});
}

void World::spawnCoin(Point p, int value) {
    if (!map_.inBounds(p)) return;
    coins_.push_back(std::make_unique<Coin>(p, value));
}

void World::crushTile(Point p) {
    if (!map_.inBounds(p) || map_.at(p) == Tile::Wall) return;
    map_.set(p, Tile::Wall);

    for (auto& b : bombs_) {
        if (!b->isExpired() && b->tile() == p) b->expire();
    }
    for (auto& pu : powerUps_) {
        if (!pu->isExpired() && pu->tile() == p) pu->expire();
    }
    for (auto& c : coins_) {
        if (!c->isExpired() && c->tile() == p) c->expire();
    }
    for (auto& pl : players_) {
        if (pl->isAlive() && pl->tile() == p) {
            pl->kill();
            Logger::instance().info(pl->name() + " fue aplastado al caer la medianoche");
            bus_.publish(PlayerDied{pl->id()});
        }
    }
}

bool World::eliminatePlayer(int id) {
    Player* pl = playerById(id);
    if (!pl || !pl->isAlive() || pl->isShielded()) return false;
    pl->kill();
    Logger::instance().info(pl->name() + " fue eliminado");
    bus_.publish(PlayerDied{pl->id()});
    return true;
}

// ---------------- explosiones ----------------

void World::resolveExplosions() {
    std::vector<Bomb*> queue;
    for (auto& b : bombs_)
        if (!b->isExpired() && b->isFuseOver()) queue.push_back(b.get());

    // La cola puede crecer mientras se procesa: así funcionan las reacciones en cadena.
    for (std::size_t i = 0; i < queue.size(); ++i) {
        Bomb* bomb = queue[i];
        if (bomb->isExpired()) continue;
        bomb->expire();
        explode(*bomb, queue);
    }
}

void World::explode(Bomb& bomb, std::vector<Bomb*>& queue) {
    std::vector<Point> tiles{bomb.tile()};

    for (Direction d : {Direction::Up, Direction::Down, Direction::Left, Direction::Right}) {
        const Point v = toVector(d);
        for (int i = 1; i <= bomb.range(); ++i) {
            const Point p = bomb.tile() + v * i;
            if (!map_.inBounds(p)) break;

            const Tile t = map_.at(p);
            if (t == Tile::Wall) break;  // los muros frenan la llama siempre

            tiles.push_back(p);

            if (t == Tile::Block) {
                destroyBlock(p);
                if (!bomb.isPiercing()) break;  // Fuego Perforante atraviesa libros sin detenerse
                continue;
            }
            if (Bomb* other = bombAt(p)) {  // detona otra bomba (cadena)
                if (!other->isFuseOver()) {
                    other->detonateNow();
                    queue.push_back(other);
                }
                break;
            }
            if (PowerUp* pu = powerUpAt(p)) {
                pu->expire();
                if (!bomb.isPiercing()) break;
            }
        }
    }

    flames_.push_back(std::make_unique<Flame>(bomb.tile(), std::move(tiles), cfg::kFlameTime, bomb.isPiercing()));
    bus_.publish(BombExploded{bomb.owner(), bomb.tile()});
}

void World::destroyBlock(Point p) {
    map_.set(p, Tile::Empty);
    bus_.publish(BlockDestroyed{p});

    if (!blockDropsEnabled_) return;

    const int roll = Random::instance().range(1, 100);
    if (roll <= 38) {
        powerUps_.push_back(
            std::make_unique<PowerUp>(p, PowerUpFactory::create(PowerUpFactory::randomType(unlocked_))));
        bus_.publish(PowerUpSpawned{p});
    } else if (roll <= 80) {
        const int value = Random::instance().chance(0.25) ? 2 : 1;
        coins_.push_back(std::make_unique<Coin>(p, value));
    }
}

void World::collectPowerUps() {
    for (auto& pl : players_) {
        if (!pl->isAlive()) continue;
        for (auto& pu : powerUps_) {
            if (pu->isExpired() || pu->tile() != pl->tile()) continue;
            const sf::Color c = pu->effect().color();
            pu->effect().apply(*pl);  // STRATEGY en acción
            pl->flashPickup(c);
            pu->expire();
            bus_.publish(PowerUpCollected{pl->id(), pu->effect().name(), pu->tile(), c.r, c.g, c.b,
                                          pu->effect().isRare()});
        }
    }
}

void World::collectCoins() {
    for (auto& pl : players_) {
        if (!pl->isAlive()) continue;
        for (auto& c : coins_) {
            if (c->isExpired() || c->tile() != pl->tile()) continue;
            pl->addCoins(c->value());
            c->expire();
            bus_.publish(CoinCollected{pl->id(), c->value(), c->tile()});
        }
    }
}

void World::applyDamage() {
    for (auto& pl : players_) {
        if (pl->isAlive() && !pl->isShielded() && isFlameAt(pl->tile())) {
            pl->kill();
            Logger::instance().info(pl->name() + " fue eliminado");
            bus_.publish(PlayerDied{pl->id()});
        }
    }
}

}  // namespace bm

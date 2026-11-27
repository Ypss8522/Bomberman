#include "game/World.hpp"
#include <algorithm>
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

World::World(EventBus& bus, const std::vector<PlayerSpec>& specs)
    : bus_(bus), map_(Map::generate(cfg::kCols, cfg::kRows, spawnPoints(specs), cfg::kBlockDensity)) {
    for (const auto& s : specs) {
        players_.push_back(std::make_unique<Player>(s.id, s.name, s.spawn, s.color));
    }
}

void World::update(float dt) {
    for (auto& p : players_) p->update(dt, *this);
    for (auto& b : bombs_) b->update(dt, *this);

    resolveExplosions();

    for (auto& f : flames_) f->update(dt, *this);
    for (auto& pu : powerUps_) pu->update(dt, *this);

    collectPowerUps();
    applyDamage();

    removeExpired(bombs_);
    removeExpired(flames_);
    removeExpired(powerUps_);
}

void World::draw(sf::RenderTarget& target) const {
    map_.draw(target);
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

bool World::isFlameAt(Point p) const {
    return std::any_of(flames_.begin(), flames_.end(),
                       [&](const auto& f) { return !f->isExpired() && f->covers(p); });
}

bool World::canWalk(Point p) const {
    return !map_.isSolid(p) && bombAt(p) == nullptr;
}

bool World::canBombEnter(Point p, const Bomb* self) const {
    if (map_.isSolid(p)) return false;
    if (Bomb* other = bombAt(p); other != nullptr && other != self) return false;
    for (const auto& pl : players_)
        if (pl->isAlive() && pl->tile() == p) return false;
    return true;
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
    if (bombAt(player.tile())) throw InvalidActionException("ya hay una bomba en esta casilla");
    if (bombsOf(player.id()) >= player.stats().maxBombs)
        throw InvalidActionException("no te quedan bombas disponibles");

    bombs_.push_back(std::make_unique<Bomb>(player.tile(), player.id(), player.stats().range));
    bus_.publish(BombPlaced{player.id(), player.tile()});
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
            if (t == Tile::Wall) break;  // los muros frenan la llama

            tiles.push_back(p);

            if (t == Tile::Block) {      // el bloque se destruye y frena la llama
                destroyBlock(p);
                break;
            }
            if (Bomb* other = bombAt(p)) {  // detona otra bomba (cadena)
                if (!other->isFuseOver()) {
                    other->detonateNow();
                    queue.push_back(other);
                }
                break;
            }
            if (PowerUp* pu = powerUpAt(p)) {  // la llama destruye el power-up
                pu->expire();
                break;
            }
        }
    }

    flames_.push_back(std::make_unique<Flame>(bomb.tile(), std::move(tiles), cfg::kFlameTime));
    bus_.publish(BombExploded{bomb.owner(), bomb.tile()});
}

void World::destroyBlock(Point p) {
    map_.set(p, Tile::Empty);
    bus_.publish(BlockDestroyed{p});

    if (Random::instance().chance(cfg::kPowerUpChance)) {
        powerUps_.push_back(std::make_unique<PowerUp>(p, PowerUpFactory::create(PowerUpFactory::randomType())));
        bus_.publish(PowerUpSpawned{p});
    }
}

void World::collectPowerUps() {
    for (auto& pl : players_) {
        if (!pl->isAlive()) continue;
        for (auto& pu : powerUps_) {
            if (pu->isExpired() || pu->tile() != pl->tile()) continue;
            pu->effect().apply(*pl);  // STRATEGY en acción
            pu->expire();
            bus_.publish(PowerUpCollected{pl->id(), pu->effect().name()});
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

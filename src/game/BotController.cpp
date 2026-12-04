#include "game/BotController.hpp"
#include <algorithm>
#include <array>
#include <limits>
#include <queue>
#include <vector>
#include "core/Config.hpp"
#include "game/Bomb.hpp"
#include "game/Command.hpp"
#include "game/Map.hpp"
#include "game/World.hpp"

namespace bm {

namespace {

constexpr float kInfTime = std::numeric_limits<float>::infinity();
constexpr std::array<Direction, 4> kDirs{Direction::Up, Direction::Down, Direction::Left, Direction::Right};

std::size_t gridIdx(Point p, int cols) {
    return static_cast<std::size_t>(p.y * cols + p.x);
}

void stampBombDanger(const Map& map, Point origin, int range, bool piercing, float fuse,
                     std::vector<float>& danger) {
    const int cols = map.cols();
    auto mark = [&](Point p) {
        const std::size_t i = gridIdx(p, cols);
        danger[i] = std::min(danger[i], fuse);
    };

    mark(origin);
    for (Direction d : kDirs) {
        const Point v = toVector(d);
        for (int s = 1; s <= range; ++s) {
            const Point p = origin + v * s;
            if (!map.inBounds(p)) break;
            const Tile t = map.at(p);
            if (t == Tile::Wall) break;
            mark(p);
            if (t == Tile::Block && !piercing) break;
        }
    }
}

std::vector<float> computeDangerMap(const World& world) {
    const Map& map = world.map();
    const int cols = map.cols();
    const int rows = map.rows();
    std::vector<float> danger(static_cast<std::size_t>(cols * rows), kInfTime);

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            const Point p{x, y};
            if (world.isFlameAt(p)) danger[gridIdx(p, cols)] = 0.f;
        }
    }

    for (const auto& b : world.bombs()) {
        if (b->isExpired()) continue;
        const float fuse = std::max(0.05f, b->fuseRemaining());
        stampBombDanger(map, b->tile(), b->range(), b->isPiercing(), fuse, danger);

        if (b->isSliding() && b->slideDirection() != Direction::None) {
            const Point v = toVector(b->slideDirection());
            for (int step = 1; step <= 2; ++step) {
                const Point ahead = b->tile() + v * step;
                if (!map.inBounds(ahead) || map.isSolid(ahead)) break;
                const std::size_t i = gridIdx(ahead, cols);
                danger[i] = std::min(danger[i], 0.25f);
            }
        }
    }
    return danger;
}

bool bombHitsTarget(const World& world, const Bomb& bomb, Point target) {
    if (bomb.tile() == target) return true;
    const Map& map = world.map();
    for (Direction d : kDirs) {
        const Point v = toVector(d);
        for (int s = 1; s <= bomb.range(); ++s) {
            const Point p = bomb.tile() + v * s;
            if (!map.inBounds(p)) break;
            const Tile t = map.at(p);
            if (t == Tile::Wall) break;
            if (p == target) return true;
            if (t == Tile::Block && !bomb.isPiercing()) break;
        }
    }
    return false;
}

bool canEscapeAfterBomb(const Player& ai, const World& world, const std::vector<float>& baseDanger) {
    const Map& map = world.map();
    const int cols = map.cols();
    const int rows = map.rows();
    std::vector<float> simDanger = baseDanger;

    const float ownFuse = ai.hasClockBomb() ? cfg::kClockFuseTime : cfg::kFuseTime;
    stampBombDanger(map, ai.tile(), ai.stats().range, ai.hasPiercingFlame(), ownFuse, simDanger);

    const float stepTime = 1.f / std::max(1.f, ai.stats().speed);
    std::vector<bool> visited(static_cast<std::size_t>(cols * rows), false);
    struct Node {
        Point p;
        int dist;
    };
    std::queue<Node> q;
    visited[gridIdx(ai.tile(), cols)] = true;
    q.push({ai.tile(), 0});

    while (!q.empty()) {
        const Node cur = q.front();
        q.pop();

        if (simDanger[gridIdx(cur.p, cols)] == kInfTime) return true;
        if (cur.dist >= 6) continue;

        for (Direction d : kDirs) {
            const Point nb = cur.p + toVector(d);
            if (!map.inBounds(nb)) continue;
            const std::size_t i = gridIdx(nb, cols);
            if (visited[i]) continue;
            if (!world.canWalkFor(nb, ai)) continue;
            const float arrival = static_cast<float>(cur.dist + 1) * stepTime + 0.28f;
            if (simDanger[i] <= arrival) continue;
            visited[i] = true;
            q.push({nb, cur.dist + 1});
        }
    }
    return false;
}

bool hasDirectShot(const Player& ai, const World& world, Point enemy) {
    const Point origin = ai.tile();
    if (origin == enemy) return true;
    const Map& map = world.map();

    for (Direction d : kDirs) {
        const Point v = toVector(d);
        for (int s = 1; s <= ai.stats().range; ++s) {
            const Point p = origin + v * s;
            if (!map.inBounds(p)) break;
            const Tile t = map.at(p);
            if (t == Tile::Wall) break;
            if (p == enemy) return true;
            if (t == Tile::Block && !ai.hasPiercingFlame()) break;
        }
    }
    return false;
}

Direction findEscapeDirection(const Player& ai, const World& world, const std::vector<float>& danger) {
    const Map& map = world.map();
    const int cols = map.cols();
    const int rows = map.rows();
    const float stepTime = 1.f / std::max(1.f, ai.stats().speed);

    std::vector<bool> visited(static_cast<std::size_t>(cols * rows), false);
    struct Node {
        Point p;
        int dist;
        Direction firstDir;
    };
    std::queue<Node> q;
    visited[gridIdx(ai.tile(), cols)] = true;

    for (Direction d : kDirs) {
        const Point nb = ai.tile() + toVector(d);
        if (!map.inBounds(nb) || !world.canWalkFor(nb, ai)) continue;
        const float dTime = danger[gridIdx(nb, cols)];
        if (dTime <= stepTime + 0.16f) continue;
        visited[gridIdx(nb, cols)] = true;
        q.push({nb, 1, d});
    }

    while (!q.empty()) {
        const Node cur = q.front();
        q.pop();

        if (danger[gridIdx(cur.p, cols)] == kInfTime) return cur.firstDir;
        if (cur.dist >= 8) continue;

        for (Direction d : kDirs) {
            const Point nb = cur.p + toVector(d);
            if (!map.inBounds(nb)) continue;
            const std::size_t i = gridIdx(nb, cols);
            if (visited[i] || !world.canWalkFor(nb, ai)) continue;
            const float arrival = static_cast<float>(cur.dist + 1) * stepTime + 0.16f;
            if (danger[i] <= arrival) continue;
            visited[i] = true;
            q.push({nb, cur.dist + 1, cur.firstDir});
        }
    }

    // Respaldo: moverse hacia la casilla adyacente (o quedarse) con mayor margen de mecha.
    Direction bestDir = Direction::None;
    float bestTime = danger[gridIdx(ai.tile(), cols)];
    for (Direction d : kDirs) {
        const Point nb = ai.tile() + toVector(d);
        if (!map.inBounds(nb) || !world.canWalkFor(nb, ai)) continue;
        const float t = danger[gridIdx(nb, cols)];
        if (t > bestTime) {
            bestTime = t;
            bestDir = d;
        }
    }
    return bestDir;
}

Direction findSafePowerUpDirection(const Player& ai, const World& world, const std::vector<float>& danger) {
    const Map& map = world.map();
    const int cols = map.cols();
    const int rows = map.rows();
    std::vector<bool> visited(static_cast<std::size_t>(cols * rows), false);
    struct Node {
        Point p;
        int dist;
        Direction firstDir;
    };
    std::queue<Node> q;
    visited[gridIdx(ai.tile(), cols)] = true;

    for (Direction d : kDirs) {
        const Point nb = ai.tile() + toVector(d);
        if (!map.inBounds(nb) || !world.canWalkFor(nb, ai)) continue;
        if (danger[gridIdx(nb, cols)] != kInfTime) continue;
        visited[gridIdx(nb, cols)] = true;
        q.push({nb, 1, d});
    }

    while (!q.empty()) {
        const Node cur = q.front();
        q.pop();
        if (world.powerUpAt(cur.p) != nullptr) return cur.firstDir;
        if (cur.dist >= 5) continue;

        for (Direction d : kDirs) {
            const Point nb = cur.p + toVector(d);
            if (!map.inBounds(nb)) continue;
            const std::size_t i = gridIdx(nb, cols);
            if (visited[i] || !world.canWalkFor(nb, ai)) continue;
            if (danger[i] != kInfTime) continue;
            visited[i] = true;
            q.push({nb, cur.dist + 1, cur.firstDir});
        }
    }
    return Direction::None;
}

Direction findSafePathToEnemy(const Player& ai, const World& world, const std::vector<float>& danger, Point goal) {
    const Map& map = world.map();
    const int cols = map.cols();
    const int rows = map.rows();
    std::vector<bool> visited(static_cast<std::size_t>(cols * rows), false);
    struct Node {
        Point p;
        Direction firstDir;
    };
    std::queue<Node> q;
    visited[gridIdx(ai.tile(), cols)] = true;

    for (Direction d : kDirs) {
        const Point nb = ai.tile() + toVector(d);
        if (!map.inBounds(nb) || !world.canWalkFor(nb, ai)) continue;
        if (danger[gridIdx(nb, cols)] != kInfTime) continue;
        if (nb == goal) return d;
        visited[gridIdx(nb, cols)] = true;
        q.push({nb, d});
    }

    while (!q.empty()) {
        const Node cur = q.front();
        q.pop();
        for (Direction d : kDirs) {
            const Point nb = cur.p + toVector(d);
            if (!map.inBounds(nb)) continue;
            const std::size_t i = gridIdx(nb, cols);
            if (visited[i] || !world.canWalkFor(nb, ai)) continue;
            if (danger[i] != kInfTime) continue;
            if (nb == goal) return cur.firstDir;
            visited[i] = true;
            q.push({nb, cur.firstDir});
        }
    }
    return Direction::None;
}

Direction findBreachDirectionToEnemy(const Player& ai, const World& world, const std::vector<float>& danger,
                                     Point goal) {
    const Map& map = world.map();
    const int cols = map.cols();
    const int rows = map.rows();
    const std::size_t total = static_cast<std::size_t>(cols * rows);
    constexpr int kInfCost = 1'000'000;

    std::vector<int> dist(total, kInfCost);
    std::vector<Direction> firstDir(total, Direction::None);

    struct State {
        int cost;
        Point p;
        bool operator>(const State& o) const { return cost > o.cost; }
    };
    std::priority_queue<State, std::vector<State>, std::greater<State>> pq;

    const std::size_t startIdx = gridIdx(ai.tile(), cols);
    dist[startIdx] = 0;
    pq.push({0, ai.tile()});

    while (!pq.empty()) {
        const State cur = pq.top();
        pq.pop();
        const std::size_t ci = gridIdx(cur.p, cols);
        if (cur.cost > dist[ci]) continue;
        if (cur.p == goal) return firstDir[ci];

        for (Direction d : kDirs) {
            const Point nb = cur.p + toVector(d);
            if (!map.inBounds(nb)) continue;
            const Tile t = map.at(nb);
            if (t == Tile::Wall || world.bombAt(nb) != nullptr) continue;

            int stepCost = 1;
            if (t == Tile::Block && !ai.hasGhostStep()) stepCost = 6;
            if (danger[gridIdx(nb, cols)] != kInfTime) stepCost += 60;

            const std::size_t ni = gridIdx(nb, cols);
            const int nc = cur.cost + stepCost;
            if (nc < dist[ni]) {
                dist[ni] = nc;
                firstDir[ni] = (cur.p == ai.tile()) ? d : firstDir[ci];
                pq.push({nc, nb});
            }
        }
    }
    return Direction::None;
}

}  // namespace

void BotController::update(float dt, Player& ai, World& world, bool frozen) {
    if (!ai.isAlive()) return;
    bombCooldown_ = std::max(0.f, bombCooldown_ - dt);

    if (frozen) {
        MoveCommand{Direction::None}.execute(ai, world);
        return;
    }

    // Elegir objetivo: el oponente vivo más cercano, priorizando al Jugador 1 si está a <= distMin + 4.
    const Player* enemy = nullptr;
    int nearestDist = std::numeric_limits<int>::max();
    for (const auto& pl : world.players()) {
        if (!pl->isAlive() || pl->id() == ai.id()) continue;
        const int d = manhattan(ai.tile(), pl->tile());
        if (d < nearestDist) {
            nearestDist = d;
            enemy = pl.get();
        }
    }
    if (const Player* p0 = world.playerById(0); p0 && p0->isAlive() && p0->id() != ai.id()) {
        if (manhattan(ai.tile(), p0->tile()) <= nearestDist + 4) enemy = p0;
    }

    const std::vector<float> danger = computeDangerMap(world);
    const int cols = world.map().cols();

    // 1) Si tiene Bomba Reloj activa y alcanza a cualquier rival sin matarse, detonar al instante.
    if (ai.hasClockBomb()) {
        bool enemyHit = false;
        bool selfDanger = false;
        for (const auto& b : world.bombs()) {
            if (b->isExpired() || b->owner() != ai.id() || !b->isClockBomb()) continue;
            for (const auto& pl : world.players()) {
                if (pl->isAlive() && pl->id() != ai.id() && bombHitsTarget(world, *b, pl->tile())) {
                    enemyHit = true;
                }
            }
            if (!ai.isShielded() && bombHitsTarget(world, *b, ai.tile())) selfDanger = true;
        }
        if (enemyHit && !selfDanger) {
            DetonateBombsCommand{}.execute(ai, world);
        }
    }

    // 2) Supervivencia inmediata: si está en peligro, escapar hacia una casilla segura.
    if (danger[gridIdx(ai.tile(), cols)] != kInfTime) {
        const Direction esc = findEscapeDirection(ai, world, danger);
        MoveCommand{esc}.execute(ai, world);
        return;
    }

    const bool canDropBomb = bombCooldown_ <= 0.f && world.bombsOf(ai.id()) < ai.stats().maxBombs &&
                             world.map().at(ai.tile()) == Tile::Empty && world.bombAt(ai.tile()) == nullptr;

    // 3) Ataque directo cuando hay tiro al objetivo o cualquier rival está a distancia <= 2.
    if (enemy && canDropBomb) {
        bool closeEnemy = false;
        for (const auto& pl : world.players()) {
            if (pl->isAlive() && pl->id() != ai.id() && manhattan(ai.tile(), pl->tile()) <= 2) {
                closeEnemy = true;
                break;
            }
        }
        const bool threaten = hasDirectShot(ai, world, enemy->tile()) || closeEnemy;
        if (threaten && canEscapeAfterBomb(ai, world, danger)) {
            PlaceBombCommand{}.execute(ai, world);
            bombCooldown_ = 0.25f;
            const std::vector<float> nextDanger = computeDangerMap(world);
            MoveCommand{findEscapeDirection(ai, world, nextDanger)}.execute(ai, world);
            return;
        }
    }

    // 4) Recoger bonificadores seguros cercanos para volverse más letal.
    if (const Direction puDir = findSafePowerUpDirection(ai, world, danger); puDir != Direction::None) {
        MoveCommand{puDir}.execute(ai, world);
        return;
    }

    // 5) Cazar al Jugador 1 por camino seguro, o abrirse paso rompiendo bloques.
    if (enemy && enemy->isAlive()) {
        if (const Direction chase = findSafePathToEnemy(ai, world, danger, enemy->tile());
            chase != Direction::None) {
            MoveCommand{chase}.execute(ai, world);
            return;
        }

        const Direction breach = findBreachDirectionToEnemy(ai, world, danger, enemy->tile());
        if (breach != Direction::None) {
            const Point next = ai.tile() + toVector(breach);
            if (world.map().at(next) == Tile::Block && !ai.hasGhostStep()) {
                if (canDropBomb && canEscapeAfterBomb(ai, world, danger)) {
                    PlaceBombCommand{}.execute(ai, world);
                    bombCooldown_ = 0.25f;
                    const std::vector<float> nextDanger = computeDangerMap(world);
                    MoveCommand{findEscapeDirection(ai, world, nextDanger)}.execute(ai, world);
                    return;
                }
            } else if (world.canWalkFor(next, ai) && danger[gridIdx(next, cols)] == kInfTime) {
                MoveCommand{breach}.execute(ai, world);
                return;
            }
        }
    }

    MoveCommand{Direction::None}.execute(ai, world);
}

}  // namespace bm

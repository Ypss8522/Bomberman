#include "game/Map.hpp"
#include <algorithm>
#include <SFML/Graphics/RectangleShape.hpp>
#include "core/Config.hpp"
#include "core/Exceptions.hpp"
#include "core/Random.hpp"

namespace bm {

MapTheme classicMapTheme() {
    return {
        cfg::kPisoA,
        cfg::kPisoB,
        cfg::kGuinda,
        cfg::kDorado,
        sf::Color(232, 214, 165),
        sf::Color(150, 110, 60),
        cfg::kGuinda,
    };
}

Map::Map(int cols, int rows)
    : cols_(cols),
      rows_(rows),
      tiles_(static_cast<std::size_t>(cols * rows), Tile::Empty),
      theme_(classicMapTheme()) {}

Map Map::generate(int cols, int rows, const std::vector<Point>& spawns, double blockDensity) {
    std::vector<std::string> layout(static_cast<std::size_t>(rows),
                                    std::string(static_cast<std::size_t>(cols), '.'));

    auto nearSpawn = [&](Point p) {
        return std::any_of(spawns.begin(), spawns.end(),
                           [&](const Point& s) { return manhattan(s, p) <= 2; });
    };

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            char c = '.';
            if (x == 0 || y == 0 || x == cols - 1 || y == rows - 1 || (x % 2 == 0 && y % 2 == 0)) {
                c = '#';
            } else if (!nearSpawn({x, y}) && Random::instance().chance(blockDensity)) {
                c = '+';
            }
            layout[static_cast<std::size_t>(y)][static_cast<std::size_t>(x)] = c;
        }
    }
    return fromLayout(layout);
}

Map Map::fromLayout(const std::vector<std::string>& layout) {
    if (layout.empty() || layout.front().empty()) throw MapException("El mapa esta vacio");

    const std::size_t cols = layout.front().size();
    Map map(static_cast<int>(cols), static_cast<int>(layout.size()));

    for (std::size_t y = 0; y < layout.size(); ++y) {
        if (layout[y].size() != cols)
            throw MapException("La fila " + std::to_string(y) + " tiene una longitud distinta");
        for (std::size_t x = 0; x < cols; ++x) {
            Tile t = Tile::Empty;
            switch (layout[y][x]) {
                case '#': t = Tile::Wall; break;
                case '+': t = Tile::Block; break;
                case '.': t = Tile::Empty; break;
                default:
                    throw MapException(std::string("Caracter invalido en el mapa: '") + layout[y][x] + "'");
            }
            map.tiles_[y * cols + x] = t;
        }
    }
    return map;
}

Tile Map::at(Point p) const {
    if (!inBounds(p))
        throw MapException("Casilla fuera del tablero: (" + std::to_string(p.x) + "," + std::to_string(p.y) + ")");
    return tiles_[index(p)];
}

void Map::set(Point p, Tile t) {
    if (!inBounds(p))
        throw MapException("Casilla fuera del tablero: (" + std::to_string(p.x) + "," + std::to_string(p.y) + ")");
    tiles_[index(p)] = t;
}

bool Map::isSolid(Point p) const {
    return !inBounds(p) || tiles_[index(p)] != Tile::Empty;
}

void Map::draw(sf::RenderTarget& target) const {
    const float ts = static_cast<float>(cfg::kTile);

    sf::RectangleShape floor({ts, ts});

    sf::RectangleShape wall({ts, ts});
    wall.setFillColor(theme_.wall);
    wall.setOutlineThickness(-3.f);
    wall.setOutlineColor(theme_.wallTrim);

    sf::RectangleShape block({ts - 6.f, ts - 6.f});
    block.setFillColor(theme_.block);
    block.setOutlineThickness(-2.f);
    block.setOutlineColor(theme_.blockEdge);

    sf::RectangleShape spine({7.f, ts - 14.f});
    spine.setFillColor(theme_.blockSpine);

    sf::RectangleShape line({ts - 26.f, 2.f});
    line.setFillColor(theme_.blockEdge);

    for (int y = 0; y < rows_; ++y) {
        for (int x = 0; x < cols_; ++x) {
            const sf::Vector2f pos(static_cast<float>(x * cfg::kTile),
                                   static_cast<float>(cfg::kHudHeight + y * cfg::kTile));

            floor.setPosition(pos);
            floor.setFillColor(((x + y) % 2 == 0) ? theme_.floorA : theme_.floorB);
            target.draw(floor);

            switch (tiles_[index({x, y})]) {
                case Tile::Wall:
                    wall.setPosition(pos);
                    target.draw(wall);
                    break;
                case Tile::Block:
                    block.setPosition(pos + sf::Vector2f(3.f, 3.f));
                    target.draw(block);
                    spine.setPosition(pos + sf::Vector2f(7.f, 7.f));
                    target.draw(spine);
                    for (int i = 0; i < 3; ++i) {
                        line.setPosition(pos + sf::Vector2f(18.f, 14.f + 10.f * static_cast<float>(i)));
                        target.draw(line);
                    }
                    break;
                case Tile::Empty:
                    break;
            }
        }
    }
}

}  // namespace bm

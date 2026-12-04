#pragma once
#include <string>
#include <vector>
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include "core/Point.hpp"

namespace bm {

enum class Tile { Empty, Wall, Block };

struct MapTheme {
    sf::Color floorA;
    sf::Color floorB;
    sf::Color wall;
    sf::Color wallTrim;
    sf::Color block;
    sf::Color blockEdge;
    sf::Color blockSpine;
};

MapTheme classicMapTheme();

class Map {
public:
    // Genera un mapa clásico (pilares fijos + bloques aleatorios) dejando libres las esquinas de salida.
    static Map generate(int cols, int rows, const std::vector<Point>& spawns, double blockDensity);
    // Construye y valida un mapa desde texto: '#' muro, '+' bloque, '.' vacío. Lanza MapException.
    static Map fromLayout(const std::vector<std::string>& layout);

    int cols() const { return cols_; }
    int rows() const { return rows_; }
    bool inBounds(Point p) const { return p.x >= 0 && p.y >= 0 && p.x < cols_ && p.y < rows_; }

    Tile at(Point p) const;            // lanza MapException si está fuera del tablero
    void set(Point p, Tile t);         // idem
    bool isSolid(Point p) const;       // fuera del tablero también cuenta como sólido

    void setTheme(const MapTheme& theme) { theme_ = theme; }
    const MapTheme& theme() const { return theme_; }

    void draw(sf::RenderTarget& target) const;

private:
    Map(int cols, int rows);
    std::size_t index(Point p) const { return static_cast<std::size_t>(p.y * cols_ + p.x); }

    int cols_;
    int rows_;
    std::vector<Tile> tiles_;
    MapTheme theme_;
};

}  // namespace bm

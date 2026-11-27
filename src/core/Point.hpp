#pragma once
#include <cstdlib>

namespace bm {

// Coordenada entera en la grilla del tablero (con sobrecarga de operadores).
struct Point {
    int x{0};
    int y{0};

    constexpr Point() = default;
    constexpr Point(int px, int py) : x(px), y(py) {}

    constexpr bool operator==(const Point& o) const { return x == o.x && y == o.y; }
    constexpr bool operator!=(const Point& o) const { return !(*this == o); }
    constexpr Point operator+(const Point& o) const { return {x + o.x, y + o.y}; }
    constexpr Point operator*(int k) const { return {x * k, y * k}; }
};

enum class Direction { None, Up, Down, Left, Right };

constexpr Point toVector(Direction d) {
    switch (d) {
        case Direction::Up:    return {0, -1};
        case Direction::Down:  return {0, 1};
        case Direction::Left:  return {-1, 0};
        case Direction::Right: return {1, 0};
        default:               return {0, 0};
    }
}

inline int manhattan(const Point& a, const Point& b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}

}  // namespace bm

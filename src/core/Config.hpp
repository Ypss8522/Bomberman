#pragma once
#include <algorithm>
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>
#include "core/Point.hpp"

// Toda la "afinación" del juego vive aquí: cambia números y colores sin tocar la lógica.
namespace bm::cfg {

// ---- Tablero y ventana ----
inline constexpr int kCols = 15;
inline constexpr int kRows = 13;
inline constexpr int kTile = 48;
inline constexpr int kHudHeight = 72;
inline constexpr unsigned kWindowW = kCols * kTile;
inline constexpr unsigned kWindowH = kRows * kTile + kHudHeight;

// ---- Reglas del juego ----
inline constexpr float kFuseTime = 2.4f;        // segundos hasta que explota una bomba
inline constexpr float kFlameTime = 0.45f;      // duración de las llamas
inline constexpr float kSlideStep = 0.07f;      // segundos por casilla de una bomba empujada
inline constexpr double kBlockDensity = 0.72;   // probabilidad de bloque destructible
inline constexpr double kPowerUpChance = 0.32;  // probabilidad de que un bloque suelte power-up
inline constexpr float kShieldTime = 6.0f;
inline constexpr int kWinsNeeded = 2;           // mejor de 3
inline constexpr float kRoundEndDelay = 2.5f;

inline constexpr int kBaseRange = 2;
inline constexpr int kMaxRange = 8;
inline constexpr int kMaxBombs = 6;
inline constexpr float kBaseSpeed = 4.0f;       // casillas por segundo
inline constexpr float kSpeedStep = 0.7f;
inline constexpr float kMaxSpeed = 7.5f;

// ---- Paleta UNSA (ajústala a la paleta oficial de tu universidad) ----
inline const sf::Color kGuinda{155, 28, 49};
inline const sf::Color kGuindaOscuro{84, 12, 28};
inline const sf::Color kDorado{232, 183, 55};
inline const sf::Color kBlanco{245, 240, 232};
inline const sf::Color kFondo{22, 14, 20};
inline const sf::Color kPisoA{58, 52, 64};
inline const sf::Color kPisoB{50, 44, 56};
inline const sf::Color kAlumno1{196, 38, 62};
inline const sf::Color kAlumno2{235, 235, 240};

inline sf::Vector2f tileCenter(Point p) {
    return {(static_cast<float>(p.x) + 0.5f) * static_cast<float>(kTile),
            static_cast<float>(kHudHeight) + (static_cast<float>(p.y) + 0.5f) * static_cast<float>(kTile)};
}

inline sf::Color shade(const sf::Color& c, float f) {
    auto ch = [f](int v) { return static_cast<sf::Uint8>(std::min(255.f, static_cast<float>(v) * f)); };
    return sf::Color(ch(c.r), ch(c.g), ch(c.b), c.a);
}

}  // namespace bm::cfg

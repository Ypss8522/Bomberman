#pragma once
#include <stdexcept>
#include <string>

namespace bm {

// Jerarquía de excepciones propias del juego.
class GameException : public std::runtime_error {
public:
    explicit GameException(const std::string& msg) : std::runtime_error(msg) {}
};

class ResourceException : public GameException {      // fuentes, texturas...
public:
    using GameException::GameException;
};

class MapException : public GameException {           // mapa mal formado o acceso fuera de rango
public:
    using GameException::GameException;
};

class InvalidActionException : public GameException { // acción no permitida (p. ej. poner bomba sin cupo)
public:
    using GameException::GameException;
};

}  // namespace bm

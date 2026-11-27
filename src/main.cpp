#include <exception>
#include "app/Game.hpp"
#include "core/Exceptions.hpp"
#include "core/Logger.hpp"

int main() {
    try {
        bm::Game game;
        game.run();
    } catch (const bm::GameException& e) {
        bm::Logger::instance().error(std::string("Error del juego: ") + e.what());
        return 1;
    } catch (const std::exception& e) {
        bm::Logger::instance().error(std::string("Error inesperado: ") + e.what());
        return 2;
    }
    return 0;
}

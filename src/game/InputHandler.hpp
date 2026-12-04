#pragma once
#include <map>
#include <memory>
#include <utility>
#include <SFML/Window/Keyboard.hpp>
#include "game/Command.hpp"

namespace bm {

// Asocia teclas con Commands. "held" = se evalúa cada frame (mover); "pressed" = una vez por pulsación (bomba/detonar).
class InputHandler {
public:
    using Key = sf::Keyboard::Key;

    void bindHeld(Key key, std::unique_ptr<Command> cmd) { held_[key] = std::move(cmd); }
    void bindPressed(Key key, std::unique_ptr<Command> cmd) { pressed_[key] = std::move(cmd); }

    void applyHeld(Player& player, World& world) const {
        player.setDesiredDirection(Direction::None);
        for (const auto& [key, cmd] : held_)
            if (sf::Keyboard::isKeyPressed(key)) cmd->execute(player, world);
    }

    void onKeyPressed(Key key, Player& player, World& world) const {
        if (auto it = pressed_.find(key); it != pressed_.end()) it->second->execute(player, world);
    }

    static InputHandler wasd() {
        InputHandler h;
        h.bindHeld(sf::Keyboard::W, std::make_unique<MoveCommand>(Direction::Up));
        h.bindHeld(sf::Keyboard::S, std::make_unique<MoveCommand>(Direction::Down));
        h.bindHeld(sf::Keyboard::A, std::make_unique<MoveCommand>(Direction::Left));
        h.bindHeld(sf::Keyboard::D, std::make_unique<MoveCommand>(Direction::Right));
        h.bindPressed(sf::Keyboard::Space, std::make_unique<PlaceBombCommand>());
        h.bindPressed(sf::Keyboard::E, std::make_unique<DetonateBombsCommand>());
        h.bindPressed(sf::Keyboard::LShift, std::make_unique<DetonateBombsCommand>());
        return h;
    }

    static InputHandler arrows() {
        InputHandler h;
        h.bindHeld(sf::Keyboard::Up, std::make_unique<MoveCommand>(Direction::Up));
        h.bindHeld(sf::Keyboard::Down, std::make_unique<MoveCommand>(Direction::Down));
        h.bindHeld(sf::Keyboard::Left, std::make_unique<MoveCommand>(Direction::Left));
        h.bindHeld(sf::Keyboard::Right, std::make_unique<MoveCommand>(Direction::Right));
        h.bindPressed(sf::Keyboard::Return, std::make_unique<PlaceBombCommand>());
        h.bindPressed(sf::Keyboard::RShift, std::make_unique<DetonateBombsCommand>());
        h.bindPressed(sf::Keyboard::RControl, std::make_unique<DetonateBombsCommand>());
        h.bindPressed(sf::Keyboard::M, std::make_unique<DetonateBombsCommand>());
        return h;
    }

    static InputHandler ijkl() {
        InputHandler h;
        h.bindHeld(sf::Keyboard::I, std::make_unique<MoveCommand>(Direction::Up));
        h.bindHeld(sf::Keyboard::K, std::make_unique<MoveCommand>(Direction::Down));
        h.bindHeld(sf::Keyboard::J, std::make_unique<MoveCommand>(Direction::Left));
        h.bindHeld(sf::Keyboard::L, std::make_unique<MoveCommand>(Direction::Right));
        h.bindPressed(sf::Keyboard::U, std::make_unique<PlaceBombCommand>());
        h.bindPressed(sf::Keyboard::O, std::make_unique<DetonateBombsCommand>());
        return h;
    }

    static InputHandler numpad() {
        InputHandler h;
        h.bindHeld(sf::Keyboard::Numpad8, std::make_unique<MoveCommand>(Direction::Up));
        h.bindHeld(sf::Keyboard::Numpad5, std::make_unique<MoveCommand>(Direction::Down));
        h.bindHeld(sf::Keyboard::Numpad4, std::make_unique<MoveCommand>(Direction::Left));
        h.bindHeld(sf::Keyboard::Numpad6, std::make_unique<MoveCommand>(Direction::Right));
        h.bindPressed(sf::Keyboard::Numpad0, std::make_unique<PlaceBombCommand>());
        h.bindPressed(sf::Keyboard::Numpad1, std::make_unique<DetonateBombsCommand>());
        return h;
    }

private:
    std::map<Key, std::unique_ptr<Command>> held_;
    std::map<Key, std::unique_ptr<Command>> pressed_;
};

}  // namespace bm

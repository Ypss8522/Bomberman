#include "app/Game.hpp"
#include <algorithm>
#include "states/MenuState.hpp"

namespace bm {

Game::Game()
    : window_(sf::VideoMode(cfg::kWindowW, cfg::kWindowH), "Bomberman UNSA - Tecnologia de Objetos",
              sf::Style::Titlebar | sf::Style::Close) {
    window_.setFramerateLimit(60);
    changeState<MenuState>();
    current_ = std::move(pending_);
}

void Game::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), 0.05f);  // evita saltos si la ventana se congela

        sf::Event event;
        while (window_.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window_.close();
            else current_->handleEvent(event);
        }

        current_->update(dt);

        window_.clear(cfg::kFondo);
        current_->draw(window_);
        window_.display();

        if (pending_) current_ = std::move(pending_);
    }
}

}  // namespace bm

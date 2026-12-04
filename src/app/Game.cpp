#include "app/Game.hpp"
#include <algorithm>
#include <cmath>
#include "states/MenuState.hpp"

namespace bm {

Game::Game() {
    recreateWindow();
    changeState<MenuState>();
    current_ = std::move(pending_);
}

void Game::recreateWindow() {
    sf::VideoMode mode = sf::VideoMode::getDesktopMode();
    if (!fullscreen_) {
        const float maxW = static_cast<float>(mode.width) * 0.90f;
        const float maxH = static_cast<float>(mode.height) * 0.85f;
        const float s = std::min({1.f, maxW / static_cast<float>(cfg::kWindowW), maxH / static_cast<float>(cfg::kWindowH)});
        const unsigned winW = static_cast<unsigned>(std::lround(static_cast<float>(cfg::kWindowW) * s));
        const unsigned winH = static_cast<unsigned>(std::lround(static_cast<float>(cfg::kWindowH) * s));
        mode = sf::VideoMode(winW, winH);
    }
    const sf::Uint32 style = fullscreen_ ? sf::Style::Fullscreen : (sf::Style::Titlebar | sf::Style::Close);
    window_.create(mode, "Bomberman UNSA - Tecnologia de Objetos", style);
    window_.setFramerateLimit(60);
    applyView();
}

void Game::applyView() {
    const sf::Vector2u ws = window_.getSize();
    const float w = static_cast<float>(std::max(1u, ws.x));
    const float h = static_cast<float>(std::max(1u, ws.y));
    const float windowRatio = w / h;
    const float gameRatio = static_cast<float>(cfg::kWindowW) / static_cast<float>(cfg::kWindowH);

    sf::FloatRect vp(0.f, 0.f, 1.f, 1.f);
    if (windowRatio > gameRatio) {
        vp.width = gameRatio / windowRatio;
        vp.left = (1.f - vp.width) * 0.5f;
    } else if (windowRatio < gameRatio) {
        vp.height = windowRatio / gameRatio;
        vp.top = (1.f - vp.height) * 0.5f;
    }

    sf::View view(sf::FloatRect(0.f, 0.f, static_cast<float>(cfg::kWindowW), static_cast<float>(cfg::kWindowH)));
    view.setViewport(vp);
    window_.setView(view);
}

sf::Vector2i Game::mousePos() const {
    const sf::Vector2f c = window_.mapPixelToCoords(sf::Mouse::getPosition(window_));
    return {static_cast<int>(std::lround(c.x)), static_cast<int>(std::lround(c.y))};
}

void Game::toggleMute() {
    muted_ = !muted_;
    music_.setMuted(muted_);
    sfx_.setMuted(muted_);
}

void Game::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        const float dt = std::min(clock.restart().asSeconds(), 0.05f);  // evita saltos si la ventana se congela

        sf::Event event;
        while (window_.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window_.close();
                continue;
            }
            if (event.type == sf::Event::Resized) {
                applyView();
                continue;
            }
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::F11) {
                fullscreen_ = !fullscreen_;
                recreateWindow();
                continue;
            }
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::F10) {
                toggleMute();
                continue;
            }

            if (event.type == sf::Event::MouseButtonPressed || event.type == sf::Event::MouseButtonReleased) {
                const sf::Vector2f c = window_.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
                event.mouseButton.x = static_cast<int>(std::lround(c.x));
                event.mouseButton.y = static_cast<int>(std::lround(c.y));
            } else if (event.type == sf::Event::MouseMoved) {
                const sf::Vector2f c = window_.mapPixelToCoords({event.mouseMove.x, event.mouseMove.y});
                event.mouseMove.x = static_cast<int>(std::lround(c.x));
                event.mouseMove.y = static_cast<int>(std::lround(c.y));
            }

            current_->handleEvent(event);
        }

        current_->update(dt);
        music_.update();

        window_.clear(sf::Color(10, 6, 10));
        current_->draw(window_);
        window_.display();

        if (pending_) current_ = std::move(pending_);
    }
}

}  // namespace bm

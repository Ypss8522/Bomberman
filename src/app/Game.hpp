#pragma once
#include <memory>
#include <utility>
#include <SFML/Graphics.hpp>
#include "core/Config.hpp"
#include "core/MusicPlayer.hpp"
#include "core/ResourceManager.hpp"
#include "core/SoundEffects.hpp"
#include "states/State.hpp"

namespace bm {

class Game {
public:
    Game();
    void run();
    void quit() { window_.close(); }

    const ResourceManager& resources() const { return resources_; }
    MusicPlayer& music() { return music_; }
    SoundPlayer& sfx() { return sfx_; }
    bool isMuted() const { return muted_; }
    void toggleMute();
    sf::Vector2i mousePos() const;

    // Pide cambiar de estado (se aplica al final del frame, para no destruir el estado que está ejecutándose).
    template <typename S, typename... Args>
    void changeState(Args&&... args) {
        pending_ = std::make_unique<S>(*this, std::forward<Args>(args)...);
    }

private:
    void recreateWindow();
    void applyView();

    sf::RenderWindow window_;
    ResourceManager resources_;
    MusicPlayer music_;
    SoundPlayer sfx_;
    std::unique_ptr<State> current_;
    std::unique_ptr<State> pending_;
    bool fullscreen_{true};
    bool muted_{false};
};

}  // namespace bm

#pragma once
#include <array>
#include <cstddef>
#include <vector>
#include <SFML/Audio.hpp>
#include "core/EventBus.hpp"

namespace bm {

enum class SfxId {
    BombPlace,
    BombExplode,
    BombKick,
    BlockBreak,
    PowerUp,
    PowerUpRare,
    Coin,
    CardBuy,
    PlayerDied,
    RoundWin,
    RoundDraw,
    CountdownTick,
    CountdownGo,
    UiMove,
    UiConfirm,
    Count
};

// Banco de efectos de sonido sintetizados en memoria (sin archivos externos).
class SoundPlayer {
public:
    SoundPlayer();

    void play(SfxId id, float volumeScale = 1.f);
    void setMuted(bool muted);
    bool isMuted() const { return muted_; }

private:
    static constexpr std::size_t kBufferCount = static_cast<std::size_t>(SfxId::Count);
    static constexpr std::size_t kVoiceCount = 20;

    std::array<sf::SoundBuffer, kBufferCount> buffers_;
    std::array<sf::Sound, kVoiceCount> voices_;
    std::array<sf::Int32, kBufferCount> lastPlayMs_{};
    sf::Clock clock_;
    std::size_t nextVoice_{0};
    bool muted_{false};
};

// OBSERVER #4: reproduce efectos de sonido al escuchar eventos del EventBus.
class SoundObserver {
public:
    SoundObserver(EventBus& bus, SoundPlayer& sfx);
    SoundObserver(const SoundObserver&) = delete;
    SoundObserver& operator=(const SoundObserver&) = delete;

private:
    void onEvent(const GameEvent& e);

    SoundPlayer& sfx_;
    EventBus::Subscription sub_;
};

}  // namespace bm

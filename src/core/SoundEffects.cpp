#include "core/SoundEffects.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <variant>
#include "core/Config.hpp"

namespace bm {

namespace {

constexpr unsigned kSampleRate = 44100;
constexpr float kTwoPi = 6.28318530718f;

float fastHashNoise(std::size_t i) {
    std::uint32_t x = static_cast<std::uint32_t>(i * 747796405u + 2891336453u);
    x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u;
    x = (x >> 22u) ^ x;
    return (static_cast<float>(x & 0xFFFFu) / 32767.5f) - 1.f;
}

sf::SoundBuffer makeBuffer(const std::vector<float>& mono) {
    std::vector<sf::Int16> pcm(mono.size());
    for (std::size_t i = 0; i < mono.size(); ++i) {
        const float clamped = std::clamp(mono[i], -1.f, 1.f);
        pcm[i] = static_cast<sf::Int16>(clamped * 28000.f);
    }
    sf::SoundBuffer buf;
    buf.loadFromSamples(pcm.data(), pcm.size(), 1, kSampleRate);
    return buf;
}

float envAttackDecay(float t, float attack, float duration) {
    if (t < 0.f || t >= duration) return 0.f;
    const float a = (attack > 0.f && t < attack) ? (t / attack) : 1.f;
    const float d = std::max(0.f, 1.f - (t - attack) / std::max(0.001f, duration - attack));
    return a * d * d;
}

sf::SoundBuffer synthSweep(float dur, float f0, float f1, float amp = 0.7f, float triMix = 0.25f) {
    const std::size_t n = static_cast<std::size_t>(dur * static_cast<float>(kSampleRate));
    std::vector<float> s(n);
    float phase = 0.f;
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float u = t / dur;
        const float freq = f0 + (f1 - f0) * u;
        phase += kTwoPi * freq / static_cast<float>(kSampleRate);
        const float sine = std::sin(phase);
        const float tri = (2.f / 3.14159f) * std::asin(sine);
        const float wave = (1.f - triMix) * sine + triMix * tri;
        s[i] = wave * envAttackDecay(t, 0.004f, dur) * amp;
    }
    return makeBuffer(s);
}

sf::SoundBuffer synthNotes(const std::vector<std::pair<float, float>>& notes, float totalGap = 0.01f,
                           float amp = 0.6f, float triMix = 0.3f) {
    float totalDur = 0.f;
    for (const auto& [freq, dur] : notes) totalDur += dur + totalGap;
    const std::size_t n = static_cast<std::size_t>(totalDur * static_cast<float>(kSampleRate));
    std::vector<float> s(n, 0.f);

    std::size_t cursor = 0;
    for (const auto& [freq, dur] : notes) {
        const std::size_t len = static_cast<std::size_t>(dur * static_cast<float>(kSampleRate));
        float phase = 0.f;
        for (std::size_t i = 0; i < len && cursor + i < n; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
            phase += kTwoPi * freq / static_cast<float>(kSampleRate);
            const float sine = std::sin(phase);
            const float tri = (2.f / 3.14159f) * std::asin(sine);
            const float wave = (1.f - triMix) * sine + triMix * tri + 0.15f * std::sin(phase * 2.f);
            s[cursor + i] += wave * envAttackDecay(t, 0.005f, dur) * amp;
        }
        cursor += static_cast<std::size_t>((dur + totalGap) * static_cast<float>(kSampleRate));
    }
    return makeBuffer(s);
}

sf::SoundBuffer synthExplosion() {
    const float dur = 0.56f;
    const std::size_t n = static_cast<std::size_t>(dur * static_cast<float>(kSampleRate));
    std::vector<float> s(n);
    float phase = 0.f;
    float lp = 0.f;
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float u = t / dur;

        // Golpe inicial audible incluso en parlantes pequeños (280 -> 70 Hz)
        const float punchFreq = 260.f * std::exp(-8.0f * u) + 68.f;
        phase += kTwoPi * punchFreq / static_cast<float>(kSampleRate);
        const float body = std::sin(phase) * std::exp(-3.4f * u);

        // Estruendo de ruido amplio con caída progresiva
        const float raw = fastHashNoise(i);
        const float cutoff = 0.68f * (1.f - 0.72f * u) + 0.12f;
        lp += cutoff * (raw - lp);
        const float blast = lp * std::exp(-2.8f * u);

        const float attack = (t < 0.004f) ? (t / 0.004f) : 1.f;
        const float tail = std::max(0.f, 1.f - u);
        s[i] = std::tanh((0.85f * body + 1.15f * blast) * 1.45f) * attack * std::pow(tail, 0.7f);
    }
    return makeBuffer(s);
}

sf::SoundBuffer synthBlockBreak() {
    const float dur = 0.16f;
    const std::size_t n = static_cast<std::size_t>(dur * static_cast<float>(kSampleRate));
    std::vector<float> s(n);
    float lp = 0.f;
    float phase = 0.f;
    for (std::size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float u = t / dur;
        phase += kTwoPi * (360.f - 170.f * u) / static_cast<float>(kSampleRate);
        const float raw = fastHashNoise(i + 991u);
        lp += 0.38f * (raw - lp);
        const float thump = std::sin(phase) * 0.55f;
        s[i] = std::clamp((0.85f * lp + thump) * 1.25f, -1.f, 1.f) * envAttackDecay(t, 0.002f, dur);
    }
    return makeBuffer(s);
}

sf::Int32 minDebounceMs(SfxId id) {
    switch (id) {
        case SfxId::BlockBreak: return 45;
        case SfxId::BombExplode: return 45;
        case SfxId::Coin: return 30;
        case SfxId::UiMove: return 25;
        default: return 0;
    }
}

}  // namespace

SoundPlayer::SoundPlayer() {
    buffers_[static_cast<std::size_t>(SfxId::BombPlace)] = synthSweep(0.12f, 340.f, 130.f, 0.92f, 0.45f);
    buffers_[static_cast<std::size_t>(SfxId::BombExplode)] = synthExplosion();
    buffers_[static_cast<std::size_t>(SfxId::BombKick)] = synthSweep(0.14f, 220.f, 480.f, 0.88f, 0.40f);
    buffers_[static_cast<std::size_t>(SfxId::BlockBreak)] = synthBlockBreak();
    buffers_[static_cast<std::size_t>(SfxId::PowerUp)] =
        synthNotes({{523.25f, 0.065f}, {659.25f, 0.065f}, {783.99f, 0.11f}}, 0.004f, 0.55f);
    buffers_[static_cast<std::size_t>(SfxId::PowerUpRare)] =
        synthNotes({{587.33f, 0.06f}, {739.99f, 0.06f}, {880.00f, 0.06f}, {1174.66f, 0.14f}}, 0.004f, 0.60f);
    buffers_[static_cast<std::size_t>(SfxId::Coin)] =
        synthNotes({{987.77f, 0.055f}, {1318.51f, 0.13f}}, 0.002f, 0.52f, 0.15f);
    buffers_[static_cast<std::size_t>(SfxId::CardBuy)] =
        synthNotes({{523.25f, 0.06f}, {659.25f, 0.06f}, {783.99f, 0.06f}, {1046.50f, 0.16f}}, 0.003f, 0.58f);
    buffers_[static_cast<std::size_t>(SfxId::PlayerDied)] = synthSweep(0.36f, 440.f, 110.f, 0.65f, 0.45f);
    buffers_[static_cast<std::size_t>(SfxId::RoundWin)] =
        synthNotes({{523.25f, 0.09f}, {659.25f, 0.09f}, {783.99f, 0.09f}, {1046.50f, 0.24f}}, 0.01f, 0.60f);
    buffers_[static_cast<std::size_t>(SfxId::RoundDraw)] =
        synthNotes({{392.00f, 0.12f}, {349.23f, 0.22f}}, 0.015f, 0.55f);
    buffers_[static_cast<std::size_t>(SfxId::CountdownTick)] = synthSweep(0.085f, 660.f, 620.f, 0.48f, 0.15f);
    buffers_[static_cast<std::size_t>(SfxId::CountdownGo)] =
        synthNotes({{880.00f, 0.07f}, {1174.66f, 0.18f}}, 0.004f, 0.58f, 0.2f);
    buffers_[static_cast<std::size_t>(SfxId::UiMove)] = synthSweep(0.045f, 520.f, 620.f, 0.30f, 0.15f);
    buffers_[static_cast<std::size_t>(SfxId::UiConfirm)] =
        synthNotes({{587.33f, 0.05f}, {880.00f, 0.09f}}, 0.002f, 0.42f, 0.2f);
}

void SoundPlayer::setMuted(bool muted) {
    muted_ = muted;
    if (muted_) {
        for (auto& v : voices_) v.stop();
    }
}

void SoundPlayer::play(SfxId id, float volumeScale) {
    if (muted_) return;

    const std::size_t idx = static_cast<std::size_t>(id);
    if (idx >= kBufferCount) return;

    const sf::Int32 nowMs = clock_.getElapsedTime().asMilliseconds();
    const sf::Int32 debounce = minDebounceMs(id);
    if (debounce > 0 && lastPlayMs_[idx] > 0 && (nowMs - lastPlayMs_[idx]) < debounce) {
        return;
    }
    lastPlayMs_[idx] = nowMs;

    sf::Sound* chosen = nullptr;
    for (std::size_t i = 0; i < kVoiceCount; ++i) {
        const std::size_t vi = (nextVoice_ + i) % kVoiceCount;
        if (voices_[vi].getStatus() != sf::Sound::Playing) {
            chosen = &voices_[vi];
            nextVoice_ = (vi + 1) % kVoiceCount;
            break;
        }
    }
    if (!chosen) {
        chosen = &voices_[nextVoice_];
        nextVoice_ = (nextVoice_ + 1) % kVoiceCount;
    }

    chosen->setBuffer(buffers_[idx]);
    chosen->setVolume(std::clamp(cfg::kSfxVolume * volumeScale, 0.f, 100.f));
    chosen->play();
}

SoundObserver::SoundObserver(EventBus& bus, SoundPlayer& sfx)
    : sfx_(sfx), sub_(bus.subscribe([this](const GameEvent& e) { onEvent(e); })) {}

void SoundObserver::onEvent(const GameEvent& e) {
    std::visit(Overloaded{
                   [this](const BombPlaced&) { sfx_.play(SfxId::BombPlace, 0.95f); },
                   [this](const BombExploded&) { sfx_.play(SfxId::BombExplode, 1.0f); },
                   [this](const BombKicked&) { sfx_.play(SfxId::BombKick, 0.95f); },
                   [this](const BlockDestroyed&) { sfx_.play(SfxId::BlockBreak, 0.75f); },
                   [this](const PowerUpCollected& p) {
                       sfx_.play(p.rare ? SfxId::PowerUpRare : SfxId::PowerUp, 0.95f);
                   },
                   [this](const CoinCollected&) { sfx_.play(SfxId::Coin, 0.85f); },
                   [this](const CardPurchased&) { sfx_.play(SfxId::CardBuy, 1.0f); },
                   [this](const PlayerDied&) { sfx_.play(SfxId::PlayerDied, 0.95f); },
                   [this](const RoundEnded& r) {
                       sfx_.play(r.winner >= 0 ? SfxId::RoundWin : SfxId::RoundDraw, 1.0f);
                   },
                   [](const auto&) {}},
               e);
}

}  // namespace bm

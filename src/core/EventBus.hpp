#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "core/Point.hpp"

namespace bm {

// ---- Eventos del juego (tipos simples) ----
struct BombPlaced       { int owner; Point tile; };
struct BombExploded     { int owner; Point tile; };
struct BombKicked       { Point tile; };
struct BlockDestroyed   { Point tile; };
struct PowerUpSpawned   { Point tile; };
struct PowerUpCollected {
    int player;
    std::string name;
    Point tile;
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    bool rare;
};
struct CoinCollected    { int player; int amount; Point tile; };
struct CardPurchased    { int player; std::string cardName; int cost; };
struct PlayerDied       { int player; };
struct RoundEnded       { int winner; };  // -1 = empate

// std::variant: un evento es "uno de estos tipos" (polimorfismo sin herencia).
using GameEvent = std::variant<BombPlaced, BombExploded, BombKicked, BlockDestroyed, PowerUpSpawned,
                               PowerUpCollected, CoinCollected, CardPurchased, PlayerDied, RoundEnded>;

// Utilidad para std::visit con lambdas.
template <class... Ts> struct Overloaded : Ts... { using Ts::operator()...; };
template <class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;

// PATRÓN OBSERVER: el mundo publica eventos; marcador, HUD, sonido, etc. se suscriben
// sin que el mundo sepa quiénes son.
class EventBus {
public:
    using Handler = std::function<void(const GameEvent&)>;

    // RAII: al destruirse, la suscripción se da de baja sola.
    class Subscription {
    public:
        Subscription() = default;
        Subscription(EventBus* bus, std::size_t id) : bus_(bus), id_(id) {}
        Subscription(const Subscription&) = delete;
        Subscription& operator=(const Subscription&) = delete;
        Subscription(Subscription&& o) noexcept : bus_(o.bus_), id_(o.id_) { o.bus_ = nullptr; }
        Subscription& operator=(Subscription&& o) noexcept {
            if (this != &o) {
                reset();
                bus_ = o.bus_;
                id_ = o.id_;
                o.bus_ = nullptr;
            }
            return *this;
        }
        ~Subscription() { reset(); }
        void reset() {
            if (bus_) {
                bus_->unsubscribe(id_);
                bus_ = nullptr;
            }
        }

    private:
        EventBus* bus_{nullptr};
        std::size_t id_{0};
    };

    [[nodiscard]] Subscription subscribe(Handler handler) {
        const std::size_t id = nextId_++;
        handlers_.emplace_back(id, std::move(handler));
        return Subscription(this, id);
    }

    void publish(const GameEvent& event) {
        const auto snapshot = handlers_;  // copia: un handler puede (des)suscribirse mientras se publica
        for (const auto& entry : snapshot) entry.second(event);
    }

private:
    void unsubscribe(std::size_t id) {
        handlers_.erase(std::remove_if(handlers_.begin(), handlers_.end(),
                                       [id](const auto& e) { return e.first == id; }),
                        handlers_.end());
    }

    std::vector<std::pair<std::size_t, Handler>> handlers_;
    std::size_t nextId_{1};
};

}  // namespace bm

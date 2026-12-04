#pragma once
#include <algorithm>
#include <array>
#include <string>
#include <variant>
#include <vector>
#include "core/Config.hpp"
#include "core/EventBus.hpp"
#include "ui/Ui.hpp"

namespace bm {

// OBSERVER #1: lleva el marcador de rondas ganadas (hasta 4 jugadores).
class Scoreboard {
public:
    explicit Scoreboard(EventBus& bus)
        : sub_(bus.subscribe([this](const GameEvent& e) { onEvent(e); })) {}
    Scoreboard(const Scoreboard&) = delete;
    Scoreboard& operator=(const Scoreboard&) = delete;

    int wins(int playerId) const {
        return (playerId >= 0 && playerId < cfg::kMaxPlayers) ? wins_[static_cast<std::size_t>(playerId)] : 0;
    }

private:
    void onEvent(const GameEvent& e) {
        std::visit(Overloaded{
                       [this](const RoundEnded& r) {
                           if (r.winner >= 0 && r.winner < cfg::kMaxPlayers) {
                               ++wins_[static_cast<std::size_t>(r.winner)];
                           }
                       },
                       [](const auto&) {}},
                   e);
    }

    std::array<int, cfg::kMaxPlayers> wins_{};
    EventBus::Subscription sub_;
};

// OBSERVER #2: mensajes temporales en pantalla.
class MessageFeed {
public:
    explicit MessageFeed(EventBus& bus)
        : sub_(bus.subscribe([this](const GameEvent& e) { onEvent(e); })) {}
    MessageFeed(const MessageFeed&) = delete;
    MessageFeed& operator=(const MessageFeed&) = delete;

    void setNames(std::array<std::string, cfg::kMaxPlayers> names) { names_ = std::move(names); }

    void update(float dt) {
        for (auto& m : messages_) m.ttl -= dt;
        messages_.erase(std::remove_if(messages_.begin(), messages_.end(),
                                       [](const Message& m) { return m.ttl <= 0.f; }),
                        messages_.end());
    }

    void draw(sf::RenderTarget& target, const sf::Font* font, float bottomY) const {
        float y = bottomY - static_cast<float>(messages_.size()) * 24.f;
        for (const auto& m : messages_) {
            const auto alpha = static_cast<sf::Uint8>(255.f * std::min(1.f, m.ttl));
            ui::drawText(target, font, m.text, 16, {static_cast<float>(cfg::kWindowW) / 2.f + 1.f, y + 1.f},
                         sf::Color(0, 0, 0, alpha), ui::Align::Center, true);
            ui::drawText(target, font, m.text, 16, {static_cast<float>(cfg::kWindowW) / 2.f, y},
                         sf::Color(245, 240, 232, alpha), ui::Align::Center, true);
            y += 24.f;
        }
    }

private:
    struct Message {
        std::string text;
        float ttl;
    };

    std::string playerName(int id) const {
        if (id >= 0 && id < cfg::kMaxPlayers) return names_[static_cast<std::size_t>(id)];
        return "Jugador " + std::to_string(id + 1);
    }

    void push(std::string text) {
        messages_.push_back({std::move(text), 3.5f});
        if (messages_.size() > 4) messages_.erase(messages_.begin());
    }

    void onEvent(const GameEvent& e) {
        std::visit(Overloaded{
                       [this](const PowerUpCollected& p) {
                           push(playerName(p.player) + ": " + p.name);
                       },
                       [this](const CoinCollected& c) {
                           if (c.amount >= 2)
                               push(playerName(c.player) + ": Moneda doble (+2)");
                       },
                       [this](const CardPurchased& c) {
                           push(playerName(c.player) + " desbloqueo: " + c.cardName);
                       },
                       [this](const PlayerDied& d) {
                           push(playerName(d.player) + " fue eliminado");
                       },
                       [](const auto&) {}},
                   e);
    }

    std::array<std::string, cfg::kMaxPlayers> names_{"Jugador 1", "Jugador 2", "Jugador 3", "Jugador 4"};
    std::vector<Message> messages_;
    EventBus::Subscription sub_;
};

}  // namespace bm

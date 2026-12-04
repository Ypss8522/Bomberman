#pragma once
#include <memory>
#include <string>
#include <SFML/Graphics.hpp>
#include "game/Map.hpp"
#include "game/MatchConfig.hpp"

namespace bm {

class World;

// PATRÓN STRATEGY para escenarios: cada escenario define su paleta y mecánica ambiental única.
class Stage {
public:
    virtual ~Stage() = default;
    virtual StageId id() const = 0;
    virtual std::string name() const = 0;
    virtual std::string description() const = 0;
    virtual MapTheme theme() const = 0;
    virtual bool iceFloor() const { return false; }

    virtual void reset() {}
    virtual void update(float, World&) {}
    virtual void drawOver(sf::RenderTarget&, const World&, const sf::Font*) const {}
    virtual void drawPreviewAccent(sf::RenderTarget&, sf::FloatRect, float) const {}
    virtual bool isPlayerFrozen(int) const { return false; }
};

class StageFactory {
public:
    static std::unique_ptr<Stage> create(StageId id);
    static int count() { return 5; }
    static StageId fromIndex(int idx);
    static int toIndex(StageId id);
};

}  // namespace bm

#pragma once

namespace bm {

enum class StageId { Classic, Spotlight, GiftRain, FrozenLake, Midnight };

struct MatchConfig {
    bool vsAI{true};
    int players{2};
    StageId stage{StageId::Classic};
    int rounds{3};
};

}  // namespace bm

#pragma once
#include "Engine.hpp"

namespace koko {
class GameScene final : public Scene {
public:
    void Update(Engine& engine, float deltaSeconds) override;
    void Render(Engine& engine) override;
private:
    float pulse_{0.0f};
    int selectedTab_{0};
    int summonCount_{0};
    int gold_{650};
    int gems_{30};
};
} // namespace koko

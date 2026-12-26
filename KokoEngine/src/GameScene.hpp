#pragma once
#include "Engine.hpp"

#include <vector>

namespace koko {

class GameScene final : public Scene {
public:
    void OnEnter(Engine& engine) override;
    void Update(Engine& engine, float deltaSeconds) override;
    void Render(Engine& engine) override;

private:
    struct Enemy {
        float progress{0.0f};
        float hp{0.0f};
        float maxHp{0.0f};
        float speed{0.0f};
        float radius{15.0f};
        int reward{0};
        bool boss{false};
        bool alive{true};
    };
    struct Tower {
        Vec2 position{};
        float range{150.0f};
        float cooldown{0.0f};
        int level{1};
        int pad{-1};
        bool placed{false};
    };
    struct Projectile {
        Vec2 from{};
        Vec2 to{};
        float life{0.0f};
        float maxLife{0.16f};
        float damage{0.0f};
    };

    enum class Screen { Lobby, Battle, Summon, Collection, Result };
    void BuildMap();
    void StartWave();
    void SpawnEnemy();
    void UpdateBattle(float dt);
    void UpdateProjectiles(float dt);
    Vec2 PathPosition(float progress) const;
    int FindEnemyAt(Vec2 point) const;
    void DrawTopBar(Engine& e);
    void DrawNavigation(Engine& e);
    void DrawLobby(Engine& e);
    void DrawBattle(Engine& e);
    void DrawSummon(Engine& e);
    void DrawCollection(Engine& e);
    void DrawResult(Engine& e);
    void DrawHero(Engine& e, Vec2 center, float scale, int style, bool animated);
    bool Hit(float x, float y, float w, float h, Vec2 p) const;

    Screen screen_{Screen::Lobby};
    std::vector<Enemy> enemies_;
    std::vector<Tower> towers_;
    std::vector<Projectile> projectiles_;
    std::vector<Vec2> path_;
    std::vector<int> ownedHeroes_{0};
    float clock_{0.0f};
    float spawnTimer_{0.0f};
    float waveBanner_{0.0f};
    int wave_{0};
    int mapIndex_{0};
    int toSpawn_{0};
    int spawned_{0};
    int gold_{500};
    int gems_{30};
    int baseHp_{20};
    int selectedPad_{-1};
    int selectedHero_{0};
    int totalKills_{0};
    bool waveActive_{false};
    bool victory_{false};
};

} // namespace koko

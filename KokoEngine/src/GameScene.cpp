#include "GameScene.hpp"

#include <algorithm>
#include <string>

namespace koko {
namespace {
constexpr Color Background{13, 16, 29, 255};
constexpr Color Panel{24, 29, 49, 245};
constexpr Color PanelLight{34, 41, 66, 255};
constexpr Color Accent{115, 91, 255, 255};
constexpr Color Cyan{62, 215, 232, 255};
constexpr Color White{245, 246, 255, 255};
constexpr Color Muted{151, 160, 190, 255};
}

void GameScene::Update(Engine& engine, float dt) {
    pulse_ += dt;
    if (engine.WasKeyPressed(VK_ESCAPE)) selectedTab_ = 0;

    const Vec2 mouse = engine.MousePosition();
    if (engine.WasMouseClicked()) {
        if (mouse.y > engine.Height() - 92.0f) {
            const int tab = static_cast<int>(mouse.x / (engine.Width() / 4.0f));
            selectedTab_ = std::clamp(tab, 0, 3);
        } else if (selectedTab_ == 1 && mouse.x > 850 && mouse.y > 440) {
            if (gold_ >= 100) {
                gold_ -= 100;
                ++summonCount_;
            }
        }
    }
}

void GameScene::Render(Engine& e) {
    const float w = static_cast<float>(e.Width());
    const float h = static_cast<float>(e.Height());
    e.Clear(Background);

    // Soft decorative background glows.
    e.FillCircle(w * 0.82f, h * 0.22f, 190.0f, Color{31, 29, 78, 70});
    e.FillCircle(w * 0.12f, h * 0.82f, 230.0f, Color{18, 75, 92, 45});

    e.FillRect(24, 20, w - 48, 72, Panel, 16);
    e.DrawText(L"KOKO ENGINE", 48, 39, 19, Cyan, true);
    e.DrawText(L"ANIME TOWER DEFENSE", 215, 39, 25, White, true);
    e.DrawText(L"ALPHA 0.1  |  CUSTOM 2D RUNTIME", 218, 66, 11, Muted);
    e.FillRect(w - 300, 36, 112, 38, PanelLight, 10);
    e.DrawText(L" GOLD  " + std::to_wstring(gold_), w - 288, 46, 14, Color{255, 211, 105, 255}, true);
    e.FillRect(w - 174, 36, 126, 38, PanelLight, 10);
    e.DrawText(L" GEMS  " + std::to_wstring(gems_), w - 162, 46, 14, Cyan, true);

    e.FillRect(24, 112, w - 48, h - 224, Panel, 18);
    if (selectedTab_ == 0) {
        e.DrawText(L"YOUR NEXT ADVENTURE STARTS HERE", 64, 154, 13, Cyan, true);
        e.DrawText(L"Build a team. Defend the realm.", 64, 187, 34, White, true);
        e.DrawText(L"A new anime tower defense is being forged in a custom engine.", 66, 237, 17, Muted);
        e.FillRect(64, 300, 330, 210, PanelLight, 16);
        e.FillCircle(229, 382, 64 + std::sin(pulse_ * 2.0f) * 4.0f, Color{87, 71, 188, 255});
        e.FillCircle(229, 372, 39, Color{246, 192, 173, 255});
        e.FillRect(204, 406, 50, 61, Color{55, 67, 112, 255}, 10);
        e.DrawText(L"LEADER", 88, 475, 12, Cyan, true);
        e.DrawText(L"Your first hero awaits.", 88, 493, 16, White);
        e.FillRect(440, 300, w - 530, 210, Color{28, 35, 57, 255}, 16);
        e.DrawText(L"ENGINE STATUS", 470, 330, 13, Cyan, true);
        e.DrawText(L"[OK] Window + game loop", 470, 375, 18, White);
        e.DrawText(L"[OK] 2D drawing primitives", 470, 411, 18, White);
        e.DrawText(L"[OK] Keyboard + mouse input", 470, 447, 18, White);
        e.DrawText(L"[NEXT] Sprite animation + map editor", 470, 483, 18, Muted);
    } else if (selectedTab_ == 1) {
        e.DrawText(L"SUMMON", 64, 148, 29, White, true);
        e.DrawText(L"Recruit new heroes for your squad.", 66, 188, 16, Muted);
        e.FillRect(64, 235, w - 128, 270, PanelLight, 16);
        e.FillCircle(w * 0.42f, 365, 88, Color{75, 62, 151, 255});
        e.FillCircle(w * 0.42f, 350, 56, Color{240, 189, 177, 255});
        e.FillRect(w * 0.42f - 39, 397, 78, 78, Color{48, 57, 105, 255}, 12);
        e.DrawText(L"STANDARD BANNER", w * 0.56f, 300, 15, Cyan, true);
        e.DrawText(L"Single summon", w * 0.56f, 346, 26, White, true);
        e.DrawText(L"Cost: 100 gold", w * 0.56f, 386, 17, Muted);
        e.FillRect(w * 0.56f, 435, 190, 52, Accent, 12);
        e.DrawText(L"SUMMON  x" + std::to_wstring(summonCount_), w * 0.56f + 24, 451, 17, White, true);
    } else if (selectedTab_ == 2) {
        e.DrawText(L"BACKPACK", 64, 148, 29, White, true);
        e.DrawText(L"Your hero collection will appear here.", 66, 188, 16, Muted);
        for (int i = 0; i < 6; ++i) {
            const float x = 64.0f + (i % 3) * 220.0f;
            const float y = 245.0f + (i / 3) * 145.0f;
            e.FillRect(x, y, 190, 118, PanelLight, 14);
            e.FillCircle(x + 54, y + 52, 29, Color{static_cast<BYTE>(90 + i * 18), 85, 180, 255});
            e.DrawText(L"HERO SLOT " + std::to_wstring(i + 1), x + 96, y + 43, 13, White, true);
            e.DrawText(L"Empty", x + 96, y + 66, 12, Muted);
        }
    } else {
        e.DrawText(L"BATTLE", 64, 148, 29, White, true);
        e.DrawText(L"Battle mode is the next major system to implement.", 66, 188, 16, Muted);
        e.FillRect(64, 235, w - 128, 270, Color{20, 42, 52, 255}, 16);
        for (int i = 0; i < 9; ++i) {
            const float x = 115.0f + i * 112.0f;
            e.FillRect(x, 310 + (i % 2) * 28, 72, 72, Color{39, 72, 78, 255}, 10);
            e.FillCircle(x + 36, 346 + (i % 2) * 28, 17, Color{81, 211, 190, 255});
        }
        e.DrawText(L"MAP PREVIEW  /  WAVE SYSTEM COMING SOON", 105, 448, 14, Cyan, true);
    }

    const float navY = h - 86.0f;
    e.FillRect(24, navY, w - 48, 64, Panel, 16);
    const wchar_t* labels[] = {L"LOBBY", L"SUMMON", L"BACKPACK", L"BATTLE"};
    for (int i = 0; i < 4; ++i) {
        const float x = 24.0f + i * ((w - 48.0f) / 4.0f);
        if (selectedTab_ == i) e.FillRect(x + 8, navY + 7, (w - 48.0f) / 4.0f - 16, 50, Color{54, 48, 104, 255}, 11);
        e.DrawText(labels[i], x + 35, navY + 25, 15, selectedTab_ == i ? White : Muted, selectedTab_ == i);
    }
}

} // namespace koko

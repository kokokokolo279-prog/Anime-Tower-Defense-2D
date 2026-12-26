#pragma once

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

namespace koko {

struct Color {
    BYTE r{255}, g{255}, b{255}, a{255};
};

struct Vec2 {
    float x{0.0f};
    float y{0.0f};
};

struct Camera2D {
    Vec2 position{};
    float zoom{1.0f};
};

class Engine;

class Scene {
public:
    virtual ~Scene() = default;
    virtual void OnEnter(Engine&) {}
    virtual void Update(Engine&, float deltaSeconds) = 0;
    virtual void Render(Engine&) = 0;
    virtual void OnExit(Engine&) {}
};

class Engine {
public:
    Engine();
    ~Engine();

    bool Run(HINSTANCE instance, int showCommand, std::unique_ptr<Scene> initialScene,
             int width = 1280, int height = 720);
    void SetScene(std::unique_ptr<Scene> nextScene);

    int Width() const { return width_; }
    int Height() const { return height_; }
    float DeltaTime() const { return deltaTime_; }
    bool IsKeyDown(int virtualKey) const;
    bool WasKeyPressed(int virtualKey) const;
    bool IsMouseDown() const { return mouseDown_; }
    bool WasMouseClicked() const { return mouseClicked_; }
    Vec2 MousePosition() const { return mousePosition_; }

    void Clear(Color color);
    void FillRect(float x, float y, float width, float height, Color color, float radius = 0.0f);
    void StrokeRect(float x, float y, float width, float height, Color color, float thickness = 2.0f);
    void FillCircle(float x, float y, float radius, Color color);
    void DrawLine(float x1, float y1, float x2, float y2, Color color, float thickness = 2.0f);
    void DrawText(const std::wstring& text, float x, float y, float size, Color color,
                  bool bold = false);
    bool DrawImage(const std::wstring& path, float x, float y, float width, float height);
    bool DrawSpriteFrame(const std::wstring& path, int frame, int columns, int rows,
                         float x, float y, float width, float height);

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);
    void BeginFrame();
    void EndFrame();
    void ResetFrameInput();

    HWND window_{nullptr};
    HDC frameDC_{nullptr};
    HINSTANCE instance_{nullptr};
    int width_{1280};
    int height_{720};
    bool running_{false};
    bool mouseDown_{false};
    bool mouseClicked_{false};
    Vec2 mousePosition_{};
    std::array<bool, 256> keys_{};
    std::array<bool, 256> pressed_{};
    std::unique_ptr<Scene> scene_;
    std::unique_ptr<Gdiplus::Graphics> graphics_;
    std::unordered_map<std::wstring, std::unique_ptr<Gdiplus::Image>> images_;
    float deltaTime_{0.0f};
    ULONG_PTR gdiplusToken_{0};
};

} // namespace koko

#include "Engine.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <gdiplus.h>
#include <windowsx.h>

#pragma comment(lib, "gdiplus.lib")

namespace koko {
namespace {
Gdiplus::Color ToGdi(Color c) { return Gdiplus::Color(c.a, c.r, c.g, c.b); }
}

Engine::Engine() = default;

Engine::~Engine() {
    if (scene_) scene_->OnExit(*this);
    graphics_.reset();
    images_.clear();
    if (window_) DestroyWindow(window_);
    if (gdiplusToken_) Gdiplus::GdiplusShutdown(gdiplusToken_);
}

bool Engine::Run(HINSTANCE instance, int showCommand, std::unique_ptr<Scene> initialScene,
                 int width, int height) {
    instance_ = instance;
    width_ = width;
    height_ = height;

    Gdiplus::GdiplusStartupInput gdiplusInput;
    if (Gdiplus::GdiplusStartup(&gdiplusToken_, &gdiplusInput, nullptr) != Gdiplus::Ok)
        return false;

    const wchar_t* className = L"KokoEngineWindow";
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &Engine::WindowProc;
    wc.hInstance = instance_;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = className;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;

    RECT rect{0, 0, width_, height_};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    window_ = CreateWindowExW(0, className, L"Koko Engine | Anime Tower Defense",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, instance_, this);
    if (!window_) return false;

    ShowWindow(window_, showCommand);
    UpdateWindow(window_);
    SetScene(std::move(initialScene));

    using clock = std::chrono::steady_clock;
    auto previous = clock::now();
    running_ = true;
    MSG message{};
    while (running_) {
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) running_ = false;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (!running_) break;

        const auto now = clock::now();
        deltaTime_ = std::chrono::duration<float>(now - previous).count();
        previous = now;
        deltaTime_ = std::min(deltaTime_, 0.05f);

        if (scene_) scene_->Update(*this, deltaTime_);
        BeginFrame();
        if (scene_) scene_->Render(*this);
        EndFrame();
        ResetFrameInput();
        Sleep(1);
    }
    return true;
}

void Engine::SetScene(std::unique_ptr<Scene> nextScene) {
    if (scene_) scene_->OnExit(*this);
    scene_ = std::move(nextScene);
    if (scene_) scene_->OnEnter(*this);
}

bool Engine::IsKeyDown(int key) const {
    return key >= 0 && key < static_cast<int>(keys_.size()) && keys_[key];
}

bool Engine::WasKeyPressed(int key) const {
    return key >= 0 && key < static_cast<int>(pressed_.size()) && pressed_[key];
}

void Engine::Clear(Color color) {
    if (graphics_) graphics_->Clear(ToGdi(color));
}

void Engine::FillRect(float x, float y, float w, float h, Color color, float radius) {
    if (!graphics_) return;
    Gdiplus::SolidBrush brush(ToGdi(color));
    if (radius > 0.0f)
        graphics_->FillRoundedRectangle(&brush, x, y, w, h, radius);
    else
        graphics_->FillRectangle(&brush, x, y, w, h);
}

void Engine::StrokeRect(float x, float y, float w, float h, Color color, float thickness) {
    if (!graphics_) return;
    Gdiplus::Pen pen(ToGdi(color), thickness);
    graphics_->DrawRectangle(&pen, x, y, w, h);
}

void Engine::FillCircle(float x, float y, float radius, Color color) {
    if (!graphics_) return;
    Gdiplus::SolidBrush brush(ToGdi(color));
    graphics_->FillEllipse(&brush, x - radius, y - radius, radius * 2.0f, radius * 2.0f);
}

void Engine::DrawLine(float x1, float y1, float x2, float y2, Color color, float thickness) {
    if (!graphics_) return;
    Gdiplus::Pen pen(ToGdi(color), thickness);
    graphics_->DrawLine(&pen, x1, y1, x2, y2);
}

void Engine::DrawText(const std::wstring& text, float x, float y, float size, Color color,
                      bool bold) {
    if (!graphics_) return;
    Gdiplus::FontFamily family(L"Segoe UI");
    Gdiplus::Font font(&family, size, bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular,
                       Gdiplus::UnitPixel);
    Gdiplus::SolidBrush brush(ToGdi(color));
    graphics_->DrawString(text.c_str(), static_cast<INT>(text.size()), &font,
                          Gdiplus::PointF(x, y), &brush);
}

bool Engine::DrawImage(const std::wstring& path, float x, float y, float w, float h) {
    if (!graphics_) return false;
    auto it = images_.find(path);
    if (it == images_.end()) {
        auto image = std::make_unique<Gdiplus::Image>(path.c_str());
        if (image->GetLastStatus() != Gdiplus::Ok) return false;
        it = images_.emplace(path, std::move(image)).first;
    }
    graphics_->DrawImage(it->second.get(), x, y, w, h);
    return true;
}

bool Engine::DrawSpriteFrame(const std::wstring& path, int frame, int columns, int rows,
                             float x, float y, float w, float h) {
    if (!graphics_ || columns <= 0 || rows <= 0) return false;
    auto it = images_.find(path);
    if (it == images_.end()) {
        auto image = std::make_unique<Gdiplus::Image>(path.c_str());
        if (image->GetLastStatus() != Gdiplus::Ok) return false;
        it = images_.emplace(path, std::move(image)).first;
    }
    const int total = columns * rows;
    frame = ((frame % total) + total) % total;
    const float frameW = static_cast<float>(it->second->GetWidth()) / columns;
    const float frameH = static_cast<float>(it->second->GetHeight()) / rows;
    const Gdiplus::RectF source((frame % columns) * frameW, (frame / columns) * frameH,
                                frameW, frameH);
    graphics_->DrawImage(it->second.get(), Gdiplus::RectF(x, y, w, h),
                         source.X, source.Y, source.Width, source.Height, Gdiplus::UnitPixel);
    return true;
}

void Engine::BeginFrame() {
    HDC dc = GetDC(window_);
    graphics_ = std::make_unique<Gdiplus::Graphics>(dc);
    graphics_->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    graphics_->SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    graphics_->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
}

void Engine::EndFrame() {
    graphics_.reset();
    ReleaseDC(window_, GetDC(window_)); // Replaced below by the normal paint invalidation path.
    InvalidateRect(window_, nullptr, FALSE);
}

void Engine::ResetFrameInput() {
    pressed_.fill(false);
    mouseClicked_ = false;
}

LRESULT CALLBACK Engine::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    Engine* self = reinterpret_cast<Engine*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (message == WM_NCCREATE) {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<Engine*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    }
    return self ? self->HandleMessage(message, wParam, lParam)
                : DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT Engine::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CLOSE: running_ = false; DestroyWindow(window_); window_ = nullptr; return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_KEYDOWN:
        if (wParam < keys_.size()) {
            if (!keys_[wParam]) pressed_[wParam] = true;
            keys_[wParam] = true;
        }
        return 0;
    case WM_KEYUP:
        if (wParam < keys_.size()) keys_[wParam] = false;
        return 0;
    case WM_LBUTTONDOWN:
        mouseDown_ = true; mouseClicked_ = true;
        mousePosition_ = {static_cast<float>(GET_X_LPARAM(lParam)), static_cast<float>(GET_Y_LPARAM(lParam))};
        SetCapture(window_); return 0;
    case WM_LBUTTONUP:
        mouseDown_ = false;
        mousePosition_ = {static_cast<float>(GET_X_LPARAM(lParam)), static_cast<float>(GET_Y_LPARAM(lParam))};
        ReleaseCapture(); return 0;
    case WM_MOUSEMOVE:
        mousePosition_ = {static_cast<float>(GET_X_LPARAM(lParam)), static_cast<float>(GET_Y_LPARAM(lParam))};
        return 0;
    case WM_ERASEBKGND: return 1;
    default: return DefWindowProcW(window_, message, wParam, lParam);
    }
}

} // namespace koko

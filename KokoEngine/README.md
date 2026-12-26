# Koko Engine

Koko Engine is a small custom 2D game runtime written in C++17 for Windows. It is being built specifically to power Anime Tower Defense without Unity or Godot.

## Current alpha

- Native Windows window and game loop.
- Delta-time updates with a frame-time clamp.
- Keyboard and mouse input.
- 2D drawing primitives: rectangles, rounded panels, circles, lines and text.
- PNG/JPEG image loading through Windows GDI+.
- Sprite-sheet frame drawing.
- Scene interface and scene switching.
- A first Anime Tower Defense UI prototype.

The renderer currently uses Windows GDI+ as its platform drawing backend. The engine's scene, input, timing, asset and rendering APIs are our own. This keeps the first version dependency-free; a faster Direct2D/Direct3D backend can replace GDI+ later.

## Build on Windows

Requirements:
- CMake 3.20+
- Visual Studio 2022 with the Desktop development with C++ workload, or another Windows C++17 toolchain.

From this directory:

```powershell
cmake -S . -B build
cmake --build build --config Release
```

The executable is written to `build/bin/KokoAnimeTD.exe`.

## Controls

- Click the bottom navigation to switch between Lobby, Summon, Backpack and Battle.
- Click the Summon button to spend 100 gold (prototype interaction).
- Escape returns to the Lobby.

## Roadmap

1. Replace the GDI+ backend with a GPU-accelerated renderer.
2. Add a texture atlas, sprite animation controller and asset manager.
3. Add entity/component systems, transforms and camera.
4. Build a visual map editor with tile painting and object placement.
5. Implement real tower placement, enemy pathing, targeting, projectiles, waves and boss logic.
6. Add audio, save files, settings and Windows packaging.

This is an early engine alpha, not a finished game. The source has not yet been compiled or run in a Windows environment, so a real build/playtest is still required.

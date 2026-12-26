# Anime Tower Defense 2D
A standalone top-down Windows game prototype built with C++17 and raylib 5.5.

## Build
Requirements: CMake 3.20+, a C++17 compiler, Git.
```bash
cmake -S . -B build
cmake --build build --config Release
```
The first configure downloads raylib from its official Git repository.

## Controls
- Menu: Play, Summon, Collection
- Battle: Space starts a wave.
- Keys 1-6 select a unit from your collection.
- Left-click empty grass to place a unit (gold cost shown in the selector).
- Left-click an existing unit to upgrade it.
- Esc returns to the menu.
- Progress is saved in `save.dat` in the game's working directory.

## Current prototype content
Six original placeholder unit kits with anime-inspired names, summon rarity chances, gold economy, a winding enemy lane, auto-attacking placed units, escalating waves, and a boss every fifth wave.

This is an early playable prototype. Character art, animation, audio, pathfinding polish, settings, and more maps are planned; it is not a finished commercial-scale game.

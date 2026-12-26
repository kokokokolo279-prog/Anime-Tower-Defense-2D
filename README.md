# Anime Tower Defense 2D

A standalone Windows 2D top-down tower defense prototype built with C++17 and raylib 5.5.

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
- Left-click empty grass to place a unit (the cost is shown in the selector).
- Left-click an existing unit to upgrade it.
- Esc returns to the menu.
- Progress (gold, wave, kills, collection) is saved in `save.dat` in the game's working directory.

## Current prototype content
- Six distinct anime-inspired fighter designs drawn with layered shapes, signature hair, outfits, faces, weapons, rarity-colored auras and idle motion.
- Character illustrations are also used in the summon and collection screens.
- A detailed grass battlefield with trees, a winding stone road and a glowing base.
- Enemies follow the road's waypoint route instead of walking directly through the map.
- Summon rarity chances, gold economy, automatic tower attacks, upgrades, escalating waves and a boss every fifth wave.

## Scope
This is an early playable prototype, not a finished commercial-scale game. The current character art is custom procedural 2D illustration rather than hand-painted sprite animation. Dedicated attack animations, sound, more maps, ability effects, settings, and expanded progression are future work.

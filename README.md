# Anime Tower Defense 2D

Standalone Windows 2D top-down tower defense game built with C++17 and raylib 5.5.

## Build
Requirements: CMake 3.20+, a C++17 compiler, Git.
```bash
cmake -S . -B build
cmake --build build --config Release
```

## Controls
- Main menu: Play, Summon Portal, Backpack.
- Battle: Space starts a wave; Esc returns to the menu.
- Keys 1-6 or click the owned-unit roster to select a fighter.
- Click open ground to place the selected fighter.
- Click a placed fighter to select it.
- Use the on-screen Upgrade / Sell buttons, or U / Delete.
- B opens the backpack.
- Summoning costs 100 gold; the reveal is added to the backpack.
- Progress (gold, wave, kills, base health and unit collection) is saved in `save.dat`.

## Current gameplay
- Six distinct anime-inspired fighter designs with different hair silhouettes, outfits, weapons, colors and combat stats.
- Working summon portal with rarity chances and a reveal panel.
- Backpack that displays owned units and lets the player choose which fighter to deploy.
- Tactical placement, automatic attacks with visible projectiles, upgrades up to level 5, and selling units for a partial refund.
- Enemies follow a winding route; waves escalate and every fifth wave includes a boss.
- Base health, gold rewards, and persistent save data.

## Important
This is an actively developed prototype. Character art is currently drawn procedurally in the game and is not yet a set of hand-painted sprite sheets. The build is intended to be a small, fast native Windows game; it is not padded just to reach an arbitrary file size. Larger art, animation and audio packs can increase the download size naturally as they are added.

# Anime Tower Defense — Unity Edition

This folder is the new Unity project. The existing C++/raylib prototype remains intact on `main` while the Unity edition is developed on the `unity-port` branch.

## Editor
Unity 6 (6000.0.23f1), 2D project.

## Planned migration order
1. Establish the Unity project structure and reusable game systems.
2. Rebuild the lobby, navigation and player profile.
3. Implement collection/backpack and summon flow.
4. Implement battle maps, placement, targeting, projectiles and enemy waves.
5. Add character sprite sheets, animation controllers, VFX and audio.
6. Add save migration, balancing, automated checks and Windows builds.

The original prototype is a gameplay reference, not a source of assets. New Unity gameplay and presentation will be implemented in C# with Unity's 2D renderer.

# Anime Tower Defense — Unity Edition

A new Unity 6 (6000.0.23f1) project lives in this folder. The original C++/raylib prototype remains unchanged on `main`; this port is isolated on `unity-port`.

## Open the project
1. Install Unity Hub and Unity Editor 6000.0.23f1 (or a compatible Unity 6 release).
2. In Unity Hub choose **Add > Add project from disk** and select this `UnityProject` folder.
3. Open the project and press Play. The bootstrap creates the initial UI at runtime; no manually-authored scene is required for this prototype.

## Current prototype systems
- Runtime-generated dark-fantasy lobby and navigation.
- Account wallet and local PlayerPrefs save data.
- Summon portal with rarity odds and duplicate ownership counts.
- Fighter collection with selection and rarity presentation.
- Battle screen with squad deployment, waves, enemy pressure, core health, rewards, upgrade and sell actions.
- Six distinct fighter identities and color themes.

## Flow
Use the bottom navigation to switch between Lobby, Summon, Backpack and Battle. Summon costs 100 gold. Select a fighter in the Backpack, deploy it in Battle, then start a wave. Progress is stored locally in PlayerPrefs.

## Development status
This is the first playable Unity foundation, not a finished commercial-quality release. Character cards currently use procedural UI color art rather than finished hand-painted sprite sheets; combat presentation, real enemy/tower targeting, individual abilities, detailed maps, audio, balancing and Windows packaging remain to be built and tested in the Unity Editor. The previous raylib prototype is preserved on `main` as a reference.

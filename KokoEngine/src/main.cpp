#include "Engine.hpp"
#include "GameScene.hpp"

#include <memory>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    koko::Engine engine;
    return engine.Run(instance, showCommand, std::make_unique<koko::GameScene>(), 1280, 720) ? 0 : 1;
}

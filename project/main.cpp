#include "Game/System/Application.h"
#include "KHEngine/Core/Framework/KHFramework.h"
#include <memory>

using namespace KHEngine;

// windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    auto game = std::make_unique<Application>();

    game->Run();

    // 自動破棄
    return 0;
}
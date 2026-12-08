#pragma once
#include "KHEngine/Core/OS/WinApp.h"
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Input/Input.h"
#include "KHEngine/Debug/Imgui/ImGuiManager.h"
#include "KHEngine/Core/Framework/KHFramework.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include "KHEngine/Scene/SceneManager.h"
#include "KHEngine/Scene/AbstractSceneFactory.h"
#include "Game/Scene/GameSceneFactory.h"
#include <memory>

/// <summary>
/// KHFrameworkを継承し、ゲーム全体の初期化・更新・終了処理を構築するアプリケーションクラス。
/// </summary>
class Application : public KHEngine::KHFramework
{

public:

    
    
    
    void Initialize() override;

    
    
    
    void Finalize() override;

    
    
    
    void Update() override;

    
    
    
    void Draw() override;
    void DrawUI() override;
    void DrawTransition() override;

private:
    
    std::unique_ptr<KHEngine::SceneManager> sceneManager_ = nullptr;

    
    std::unique_ptr<KHEngine::AbstractSceneFactory> sceneFactory_ = nullptr;
};

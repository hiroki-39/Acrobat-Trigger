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

class Application : public KHEngine::KHFramework
{

public:

    
    
    
    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override;

    
    
    
    /// <summary>
    /// 終了処理とリソース解放を行う。
    /// </summary>
    void Finalize() override;

    
    
    
    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    void Update() override;

    
    
    
    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// UI要素の描画処理を行う。
    /// </summary>
    void DrawUI() override;

    /// <summary>
    /// 遷移の描画を行う。
    /// </summary>
    void DrawTransition() override;

private:
    
    std::unique_ptr<KHEngine::SceneManager> sceneManager_ = nullptr;

    
    std::unique_ptr<KHEngine::AbstractSceneFactory> sceneFactory_ = nullptr;
};

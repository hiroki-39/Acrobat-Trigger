#pragma once
#include <cstdint>
#include <memory>

#include "KHEngine/Core/OS/WinApp.h"
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Input/Input.h"
#include "KHEngine/Debug/Imgui/ImGuiManager.h"
#include "KHEngine/Graphics/2d/SpriteCommon.h"
#include "KHEngine/Graphics/3d/Object/Object3dCommon.h"
#include "KHEngine/Graphics/3d/Model/ModelManager.h"
#include "KHEngine/Graphics/Resource/Texture/TextureManager.h"
#include "KHEngine/Sound/Core/SoundManager.h"

#include "KHEngine/Scene/AbstractSceneFactory.h"
#include "KHEngine/Graphics/PostProcess/PostProcess.h"
#include "KHEngine/Debug/Editor/EditorSystem.h"

namespace KHEngine {


class KHFramework
{
public:
    /// <summary>
    /// KHFrameworkのデストラクタ。
    /// </summary>
    virtual ~KHFramework() = default;

    
    
    
    /// <summary>
    /// Run処理を行う。
    /// </summary>
    void Run();

protected:

    
    
    
    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    virtual void Initialize() {}

    
    
    
    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    virtual void Update() {}

    
    
    
    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    virtual void Draw() = 0;

    
    
    
    /// <summary>
    /// UI要素の描画処理を行う。
    /// </summary>
    virtual void DrawUI() {}

    /// <summary>
    /// 遷移の描画を行う。
    /// </summary>
    virtual void DrawTransition() {}

    
    
    
    /// <summary>
    /// 終了処理とリソース解放を行う。
    /// </summary>
    virtual void Finalize() {}

protected:

    /// <summary>
    /// WinAppを取得する。
    /// </summary>
    /// <returns>取得したWinApp。</returns>
    WinApp* GetWinApp() const { return winApp_.get(); }

    /// <summary>
    /// DxCommonを取得する。
    /// </summary>
    /// <returns>取得したDxCommon。</returns>
    DirectXCommon* GetDxCommon() const { return dxCommon_.get(); }

    /// <summary>
    /// 入力を取得する。
    /// </summary>
    /// <returns>取得した入力。</returns>
    Input* GetInput() const { return input_.get(); }

    /// <summary>
    /// ImGuiManagerを取得する。
    /// </summary>
    /// <returns>取得したImGuiManager。</returns>
    ImGuiManager* GetImGuiManager() const { return imguiManager_.get(); }

    /// <summary>
    /// スプライトCommonを取得する。
    /// </summary>
    /// <returns>取得したスプライトCommon。</returns>
    SpriteCommon* GetSpriteCommon() const { return spriteCommon_.get(); }

    /// <summary>
    /// オブジェクト3dCommonを取得する。
    /// </summary>
    /// <returns>取得したオブジェクト3dCommon。</returns>
    Object3dCommon* GetObject3dCommon() const { return object3dCommon_.get(); }

    /// <summary>
    /// SRVManagerを取得する。
    /// </summary>
    /// <returns>取得したSRVManager。</returns>
    SrvManager* GetSrvManager() const { return srvManager_; }

    /// <summary>
    /// ポストプロセスを取得する。
    /// </summary>
    /// <returns>取得したポストプロセス。</returns>
    PostProcess* GetPostProcess() const { return postProcess_.get(); }

    /// <summary>
    /// Delta時間を取得する。
    /// </summary>
    /// <returns>取得したDelta時間。</returns>
    float GetDeltaTime() const { return kDeltaTime_; }

    /// <summary>
    /// 終了Requestedかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsEndRequested() const { return endRequest_; }

    /// <summary>
    /// 終了の要求を行う。
    /// </summary>
    void RequestEnd() { endRequest_ = true; }

private:

    std::unique_ptr<WinApp> winApp_ = nullptr;

    std::unique_ptr<DirectXCommon> dxCommon_ = nullptr;
    
    std::unique_ptr<Input> input_ = nullptr;
    
    std::unique_ptr<ImGuiManager> imguiManager_ = nullptr;

    std::unique_ptr<SpriteCommon> spriteCommon_ = nullptr;
    
    std::unique_ptr<Object3dCommon> object3dCommon_ = nullptr;
    
    SrvManager* srvManager_ = nullptr;

    std::unique_ptr<PostProcess> postProcess_ = nullptr;

    
    float kDeltaTime_ = 1.0f / 60.0f;

    
    bool endRequest_ = false;

private:

    
    /// <summary>
    /// Framework初期化処理を行う。
    /// </summary>
    void FrameworkInitialize();

    /// <summary>
    /// Framework更新処理を行う。
    /// </summary>
    /// <param name="deltaTime">フレーム経過時間（秒）</param>
    void FrameworkUpdate(float deltaTime);

    /// <summary>
    /// Framework描画開始処理を行う。
    /// </summary>
    void FrameworkDrawBegin();

    /// <summary>
    /// Framework描画終了処理を行う。
    /// </summary>
    void FrameworkDrawEnd();

    /// <summary>
    /// Framework終了処理処理を行う。
    /// </summary>
    void FrameworkFinalize();

    

    
    /// <summary>
    /// EngineSubsystemsの初期化を行う。
    /// </summary>
    void InitializeEngineSubsystems();

    /// <summary>
    /// EngineSubsystemsの終了処理を行う。
    /// </summary>
    void FinalizeEngineSubsystems();

    
    /// <summary>
    /// FrameCommonの開始を行う。
    /// </summary>
    void BeginFrameCommon();

    /// <summary>
    /// FrameCommonの終了を行う。
    /// </summary>
    void EndFrameCommon();
};

} // namespace KHEngine

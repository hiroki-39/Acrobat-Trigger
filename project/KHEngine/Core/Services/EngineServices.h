#pragma once
#include "KHEngine/Graphics/3d/Object/Object3dCommon.h"
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/Resource/Descriptor/SrvManager.h"
#include "KHEngine/Graphics/2d/SpriteCommon.h"
#include "KHEngine/Input/Input.h"
#include "KHEngine/Debug/Imgui/ImGuiManager.h"
#include "KHEngine/Graphics/PostProcess/PostProcess.h"

namespace KHEngine {


class AbstractSceneFactory;
class SceneManager;

/// <summary>
/// エンジン各サブシステムへの参照を集約提供するサービスロケータークラス。
/// </summary>
class EngineServices
{
public:
	static EngineServices* GetInstance()
	{
		static EngineServices instance;
		return &instance;
	}

	void SetObject3dCommon(Object3dCommon* obj) { object3dCommon_ = obj; }
	void SetDirectXCommon(DirectXCommon* dx) { dxCommon_ = dx; }
	void SetSrvManager(SrvManager* srv) { srvManager_ = srv; }
	void SetSpriteCommon(SpriteCommon* sprite) { spriteCommon_ = sprite; }
	void SetInput(Input* input) { input_ = input; }
	void SetImGuiManager(ImGuiManager* imgui) { imguiManager_ = imgui; }

	// シーンファクトリーの Setter/Getter を追加
	void SetSceneFactory(AbstractSceneFactory* factory) { sceneFactory_ = factory; }
	AbstractSceneFactory* GetSceneFactory() const { return sceneFactory_; }

	// シーンマネージャーの Setter/Getter
	void SetSceneManager(SceneManager* sm) { sceneManager_ = sm; }
	SceneManager* GetSceneManager() const { return sceneManager_; }

	Object3dCommon* GetObject3dCommon() const { return object3dCommon_; }
	DirectXCommon* GetDirectXCommon() const { return dxCommon_; }
	SrvManager* GetSrvManager() const { return srvManager_; }
	SpriteCommon* GetSpriteCommon() const { return spriteCommon_; }
	Input* GetInput() const { return input_; }
	ImGuiManager* GetImGuiManager() const { return imguiManager_; }

	void SetPostProcess(PostProcess* postProcess) { postProcess_ = postProcess; }
	PostProcess* GetPostProcess() const { return postProcess_; }

	void SetDeltaTime(float dt) { deltaTime_ = dt; }
	float GetDeltaTime() const { return deltaTime_; }

	void SetEditorMode(bool mode) { isEditorMode_ = mode; }
	bool GetEditorMode() const { return isEditorMode_; }

	// デモプレイモード設定（デフォルト: 有効）
	void SetDemoMode(bool mode) { isDemoMode_ = mode; }
	bool IsDemoMode() const { return isDemoMode_; }
	void ToggleDemoMode() { isDemoMode_ = !isDemoMode_; }

#ifdef ENABLE_EDITOR
	void SetGamePlaying(bool playing);
	bool IsGamePlaying() const { return isGamePlaying_; }
#else
	void SetGamePlaying(bool) {}
	bool IsGamePlaying() const { return true; }
#endif

private:
	EngineServices() = default;
	~EngineServices() = default;

	// キャッシュするフレームワーク側ポインタ
	Object3dCommon* object3dCommon_ = nullptr;
	DirectXCommon* dxCommon_ = nullptr;
	SrvManager* srvManager_ = nullptr;
	SpriteCommon* spriteCommon_ = nullptr;
	Input* input_ = nullptr;
	ImGuiManager* imguiManager_ = nullptr;

	// 追加: シーンファクトリー参照
	AbstractSceneFactory* sceneFactory_ = nullptr;
	SceneManager* sceneManager_ = nullptr;

	PostProcess* postProcess_ = nullptr;

	float deltaTime_ = 1.0f / 60.0f;
	bool isDemoMode_ = false; // デモプレイモード（デフォルト: false 通常プレイ。1キーまたはImGuiでデモ突入可能）

#ifdef ENABLE_EDITOR
	bool isEditorMode_ = true;
	bool isGamePlaying_ = false;
#else
	bool isEditorMode_ = false;
#endif
};

} // namespace KHEngine

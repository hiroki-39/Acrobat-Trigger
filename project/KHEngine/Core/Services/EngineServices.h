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

class EngineServices
{
public:
	/// <summary>
	/// シングルトンインスタンスを取得する。
	/// </summary>
	/// <returns>取得したシングルトンインスタンス。</returns>
	static EngineServices* GetInstance()
	{
		static EngineServices instance;
		return &instance;
	}

	/// <summary>
	/// オブジェクト3dCommonを設定する。
	/// </summary>
	/// <param name="obj">obj</param>
	void SetObject3dCommon(Object3dCommon* obj) { object3dCommon_ = obj; }

	/// <summary>
	/// DirectXCommonを設定する。
	/// </summary>
	/// <param name="dx">dx</param>
	void SetDirectXCommon(DirectXCommon* dx) { dxCommon_ = dx; }

	/// <summary>
	/// SRVManagerを設定する。
	/// </summary>
	/// <param name="srv">srv</param>
	void SetSrvManager(SrvManager* srv) { srvManager_ = srv; }

	/// <summary>
	/// スプライトCommonを設定する。
	/// </summary>
	/// <param name="sprite">sprite</param>
	void SetSpriteCommon(SpriteCommon* sprite) { spriteCommon_ = sprite; }

	/// <summary>
	/// 入力を設定する。
	/// </summary>
	/// <param name="input">入力管理インスタンス</param>
	void SetInput(Input* input) { input_ = input; }

	/// <summary>
	/// ImGuiManagerを設定する。
	/// </summary>
	/// <param name="imgui">imgui</param>
	void SetImGuiManager(ImGuiManager* imgui) { imguiManager_ = imgui; }

	// シーンファクトリーの Setter/Getter を追加
	void SetSceneFactory(AbstractSceneFactory* factory) { sceneFactory_ = factory; }

	/// <summary>
	/// シーンFactoryを取得する。
	/// </summary>
	/// <returns>取得したシーンFactory。</returns>
	AbstractSceneFactory* GetSceneFactory() const { return sceneFactory_; }

	// シーンマネージャーの Setter/Getter
	void SetSceneManager(SceneManager* sm) { sceneManager_ = sm; }

	/// <summary>
	/// シーンManagerを取得する。
	/// </summary>
	/// <returns>取得したシーンManager。</returns>
	SceneManager* GetSceneManager() const { return sceneManager_; }

	/// <summary>
	/// オブジェクト3dCommonを取得する。
	/// </summary>
	/// <returns>取得したオブジェクト3dCommon。</returns>
	Object3dCommon* GetObject3dCommon() const { return object3dCommon_; }

	/// <summary>
	/// DirectXCommonを取得する。
	/// </summary>
	/// <returns>取得したDirectXCommon。</returns>
	DirectXCommon* GetDirectXCommon() const { return dxCommon_; }

	/// <summary>
	/// SRVManagerを取得する。
	/// </summary>
	/// <returns>取得したSRVManager。</returns>
	SrvManager* GetSrvManager() const { return srvManager_; }

	/// <summary>
	/// スプライトCommonを取得する。
	/// </summary>
	/// <returns>取得したスプライトCommon。</returns>
	SpriteCommon* GetSpriteCommon() const { return spriteCommon_; }

	/// <summary>
	/// 入力を取得する。
	/// </summary>
	/// <returns>取得した入力。</returns>
	Input* GetInput() const { return input_; }

	/// <summary>
	/// ImGuiManagerを取得する。
	/// </summary>
	/// <returns>取得したImGuiManager。</returns>
	ImGuiManager* GetImGuiManager() const { return imguiManager_; }

	/// <summary>
	/// ポストプロセスを設定する。
	/// </summary>
	/// <param name="postProcess">postプロセス</param>
	void SetPostProcess(PostProcess* postProcess) { postProcess_ = postProcess; }

	/// <summary>
	/// ポストプロセスを取得する。
	/// </summary>
	/// <returns>取得したポストプロセス。</returns>
	PostProcess* GetPostProcess() const { return postProcess_; }

	/// <summary>
	/// Delta時間を設定する。
	/// </summary>
	/// <param name="dt">フレーム経過時間（秒）</param>
	void SetDeltaTime(float dt) { deltaTime_ = dt; }

	/// <summary>
	/// Delta時間を取得する。
	/// </summary>
	/// <returns>取得したDelta時間。</returns>
	float GetDeltaTime() const { return deltaTime_; }

	/// <summary>
	/// エディタモードを設定する。
	/// </summary>
	/// <param name="mode">mode</param>
	void SetEditorMode(bool mode) { isEditorMode_ = mode; }

	/// <summary>
	/// エディタモードを取得する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool GetEditorMode() const { return isEditorMode_; }

	// デモプレイモード設定（デフォルト: 有効）
	void SetDemoMode(bool mode) { isDemoMode_ = mode; }

	/// <summary>
	/// デモモードかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDemoMode() const { return isDemoMode_; }

	/// <summary>
	/// デモモードの有効／無効を切り替える。
	/// </summary>
	void ToggleDemoMode() { isDemoMode_ = !isDemoMode_; }

#ifdef ENABLE_EDITOR
	/// <summary>
	/// ゲーム再生中状態を設定する。
	/// </summary>
	/// <param name="playing">playing</param>
	void SetGamePlaying(bool playing);

	/// <summary>
	/// ゲーム再生中状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsGamePlaying() const { return isGamePlaying_; }
#else
	/// <summary>
	/// ゲーム再生中状態を設定する。
	/// </summary>
	void SetGamePlaying(bool) {}

	/// <summary>
	/// ゲーム再生中状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsGamePlaying() const { return true; }
#endif

private:
	/// <summary>
	/// EngineServicesのコンストラクタ。
	/// </summary>
	EngineServices() = default;

	/// <summary>
	/// EngineServicesのデストラクタ。
	/// </summary>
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

#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include <vector>
#include <list>
#include <memory>
#include <functional>

class Player;
namespace KHEngine { class Camera; }
class RailCameraController;
namespace KHEngine { class Object3dCommon; }
namespace KHEngine { class ParticleEffect; }
class Obstacle;
class Enemy;
class ArmoredTrainBoss;
class PlayerBullet;
class PlayerMissile;
class EnemyBullet;
class EnhanceRing;
namespace KHEngine { class SceneManager; }
class DemoPlayController;

/// <summary>
/// ゲームオーバー＆リトライ演出に必要な外部参照コンテキスト
/// </summary>
struct GameOverContext
{
	Player* player = nullptr;
	KHEngine::Camera* activeCamera = nullptr;
	RailCameraController* railCameraController = nullptr;
	KHEngine::SceneManager* sceneManager = nullptr;
	std::vector<std::unique_ptr<KHEngine::Object3d>>* modelInstances = nullptr;
	std::list<std::unique_ptr<Obstacle>>* obstacles = nullptr;
	std::list<std::unique_ptr<Enemy>>* enemies = nullptr;
	ArmoredTrainBoss* armoredTrainBoss = nullptr;
	std::list<std::unique_ptr<PlayerBullet>>* bullets = nullptr;
	std::list<std::unique_ptr<PlayerMissile>>* missiles = nullptr;
	std::list<std::unique_ptr<EnemyBullet>>* enemyBullets = nullptr;
	std::list<std::unique_ptr<EnhanceRing>>* enhanceRings = nullptr;
	KHEngine::ParticleEffect* thrusterEffect = nullptr;
	KHEngine::ParticleEffect* windEffect = nullptr;
	float* terrainMaterializeProgress = nullptr;
	float* cameraShakeTimer = nullptr;

	// デモプレイ自動遷移用コントローラ
	DemoPlayController* demoController = nullptr;

	// リトライ実行時のコールバック
	std::function<void()> onRetry;
};

/// <summary>
/// ゲームオーバー演出およびリトライ逆マテリアライズ演出を管理するクラス
/// </summary>
class GameOverSequence
{
public:
	enum class Step
	{
		kHitStop = 0,             // 0.00 - 0.15s: Critical hit stop
		kPolygonShatter = 1,      // 0.15 - 1.80s: プリズム四散
		kVoidDisintegrate = 2,    // 1.80 - 2.30s: サイバーグリッド・スキャンライン展開
		kShowUi = 3,              // 2.30s+: GAME OVER モザイク崩壊テキスト、メニューUI
		kRetryDematerialize = 4   // リトライ時シームレス逆マテリアライズ演出
	};

	enum class MenuOption
	{
		kRetry = 0,
		kTitle = 1
	};

	/// <summary>
	/// 状態を初期値へリセット（初期化・リトライ時用）
	/// </summary>
	void Reset(bool hideShards = false);

	/// <summary>
	/// ゲームオーバー演出を開始
	/// </summary>
	void Start(const GameOverContext& ctx);

	/// <summary>
	/// 毎フレーム更新
	/// </summary>
	void Update(float dt, const GameOverContext& ctx);

	/// <summary>
	/// 破片プリズムの3D描画
	/// </summary>
	void Draw3D(KHEngine::Camera* activeCamera, KHEngine::Object3dCommon* object3dCommon);

	/// <summary>
	/// ゲームオーバーUI・スキャンラインの描画
	/// </summary>
	void DrawUI(bool isGameOverPhase, KHEngine::SceneManager* sceneManager);

	/// <summary>
	/// RetryDematerializingかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsRetryDematerializing() const { return gameOverStep_ == Step::kRetryDematerialize; }

	/// <summary>
	/// タイマーを取得する。
	/// </summary>
	/// <returns>取得したタイマー。</returns>
	float GetTimer() const { return gameOverTimer_; }

	/// <summary>
	/// Retry開始レールを設定する。
	/// </summary>
	/// <param name="progress">progress</param>
	/// <param name="index">インデックス</param>
	void SetRetryStartRail(float progress, int index) { retryStartProgress_ = progress; retryStartRailIndex_ = index; }

	// エディタ調整用アクセサ
	bool IsDebugPreviewUI() const { return debugPreviewGameOverUI_; }

	/// <summary>
	/// デバッグPreviewUIを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetDebugPreviewUI(bool v) { debugPreviewGameOverUI_ = v; }

	/// <summary>
	/// バー表示状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsBarVisible() const { return gameOverBarVisible_; }

	/// <summary>
	/// バー表示状態を設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetBarVisible(bool v) { gameOverBarVisible_ = v; }

	/// <summary>
	/// バーWidthを取得する。
	/// </summary>
	/// <returns>取得したバーWidth。</returns>
	float GetBarWidth() const { return gameOverBarWidth_; }

	/// <summary>
	/// バーWidthを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetBarWidth(float v) { gameOverBarWidth_ = v; }

	/// <summary>
	/// バーThicknessを取得する。
	/// </summary>
	/// <returns>取得したバーThickness。</returns>
	float GetBarThickness() const { return gameOverBarThickness_; }

	/// <summary>
	/// バーThicknessを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetBarThickness(float v) { gameOverBarThickness_ = v; }

	/// <summary>
	/// バーオフセットYを取得する。
	/// </summary>
	/// <returns>取得したバーオフセットY。</returns>
	float GetBarOffsetY() const { return gameOverBarOffsetY_; }

	/// <summary>
	/// バーオフセットYを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetBarOffsetY(float v) { gameOverBarOffsetY_ = v; }

	/// <summary>
	/// バー色を取得する。
	/// </summary>
	/// <returns>取得したバー色。</returns>
	const KHEngine::Vector4& GetBarColor() const { return gameOverBarColor_; }

	/// <summary>
	/// バー色を設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetBarColor(const KHEngine::Vector4& v) { gameOverBarColor_ = v; }

private:
	struct GameOverShard
	{
		std::unique_ptr<KHEngine::Object3d> object;
		KHEngine::Vector3 position;
		KHEngine::Vector3 velocity;
		KHEngine::Vector3 rotation;
		KHEngine::Vector3 rotSpeed;
		KHEngine::Vector3 scale;
		KHEngine::Vector4 color;
		float life = 0.0f;
		float maxLife = 0.85f;
	};

	Step gameOverStep_ = Step::kHitStop;
	MenuOption gameOverSelectedOption_ = MenuOption::kRetry;
	float gameOverTimer_ = 0.0f;
	bool debugPreviewGameOverUI_ = false;
	bool gameOverBarVisible_ = true;
	float gameOverBarWidth_ = 320.0f;
	float gameOverBarThickness_ = 2.5f;
	float gameOverBarOffsetY_ = 42.0f;
	KHEngine::Vector4 gameOverBarColor_ = { 0.92f, 0.12f, 0.18f, 0.86f };

	// リトライ時シームレス逆マテリアライズ用
	float retryDematerializeTimer_ = 0.0f;
	static constexpr float kRetryDematerializeDuration = 1.10f; // 0.90s消滅 + 0.20sボイド間
	KHEngine::Vector3 retryStartCamPos_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 retryStartCamTarget_ = { 0.0f, 0.0f, 0.0f };
	float retryStartProgress_ = 0.0f;
	int retryStartRailIndex_ = 0;
	KHEngine::Vector3 gameOverPlayerStartPos_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 gameOverPlayerStartRot_ = { 0.0f, 0.0f, 0.0f };

	std::vector<GameOverShard> gameOverShards_;
	std::unique_ptr<KHEngine::Object3d> gameOverShockwaveRing_;
	float shockwaveScale_ = 0.2f;
	float shockwaveAlpha_ = 1.0f;
};

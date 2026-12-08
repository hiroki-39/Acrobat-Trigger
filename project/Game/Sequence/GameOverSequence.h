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

	bool IsRetryDematerializing() const { return gameOverStep_ == Step::kRetryDematerialize; }
	float GetTimer() const { return gameOverTimer_; }
	void SetRetryStartRail(float progress, int index) { retryStartProgress_ = progress; retryStartRailIndex_ = index; }

	// エディタ調整用アクセサ
	bool IsDebugPreviewUI() const { return debugPreviewGameOverUI_; }
	void SetDebugPreviewUI(bool v) { debugPreviewGameOverUI_ = v; }
	bool IsBarVisible() const { return gameOverBarVisible_; }
	void SetBarVisible(bool v) { gameOverBarVisible_ = v; }
	float GetBarWidth() const { return gameOverBarWidth_; }
	void SetBarWidth(float v) { gameOverBarWidth_ = v; }
	float GetBarThickness() const { return gameOverBarThickness_; }
	void SetBarThickness(float v) { gameOverBarThickness_ = v; }
	float GetBarOffsetY() const { return gameOverBarOffsetY_; }
	void SetBarOffsetY(float v) { gameOverBarOffsetY_ = v; }
	const KHEngine::Vector4& GetBarColor() const { return gameOverBarColor_; }
	void SetBarColor(const KHEngine::Vector4& v) { gameOverBarColor_ = v; }

private:
	/// <summary>
	/// ゲームオーバー演出で飛散するポリゴン破片1個分の状態構造体。
	/// </summary>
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

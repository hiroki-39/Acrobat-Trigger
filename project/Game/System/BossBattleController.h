#pragma once
#include "KHEngine/Graphics/2d/Sprite.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <vector>
#include <list>
#include <memory>
#include <functional>

class Rail;
class RailCameraController;
namespace KHEngine { class ParticleEffect; }
class Player;
class PlayerBullet;
class PlayerMissile;
class ArmoredTrainBoss;
class BossFinisherSequence;
namespace KHEngine { class Object3dCommon; }
namespace KHEngine { class SpriteCommon; }

/// <summary>
/// ボス戦進行・タイムオーバー演出に必要な外部参照コンテキスト
/// </summary>
struct BossBattleContext
{
	std::vector<std::unique_ptr<Rail>>* mainRails = nullptr;
	Rail* bossRail = nullptr;
	RailCameraController* railCameraController = nullptr;
	float* gameSpeed = nullptr;
	KHEngine::ParticleEffect* explosionEffect = nullptr;
	Player* player = nullptr;
	std::list<std::unique_ptr<PlayerBullet>>* bullets = nullptr;
	std::list<std::unique_ptr<PlayerMissile>>* missiles = nullptr;
	ArmoredTrainBoss* armoredTrainBoss = nullptr;
	bool* isBossSpawned = nullptr;
	BossFinisherSequence* bossFinisherSequence = nullptr;
	float* cameraShakeTimer = nullptr;
	float* bossElapsedTime = nullptr;
	std::function<void()> onGameOver;
	std::function<void()> onClear;
	std::function<void()> onFinisherStart;
};

/// <summary>
/// 装甲列車ボス戦の進行（WARNING警告・戦闘・制限時間・タイムオーバー大砲・専用UI・設定I/O）を管理するクラス
/// </summary>
class BossBattleController
{
public:
	enum class Step
	{
		kNotActive,        // 通常道中
		kWarningAlert,     // WARNING警告演出中
		kBattle,            // ボス戦闘中
		kDefeatedSequence, // 撃破演出中（連続大爆発・スロー）
		kTimeOverAttack,  // タイムオーバー即死攻撃中
		kFinished           // 撃破完了
	};

	/// <summary>
	/// ボス戦進行の各ステップ挙動を定義するステート基底クラス。
	/// </summary>
	class State
	{
	public:
		virtual ~State() = default;
		virtual void Update(BossBattleController& ctrl, float dt, const BossBattleContext& ctx) = 0;
		virtual Step GetStep() const = 0;
	};

	BossBattleController();
	~BossBattleController();

	/// <summary>
	/// タイムオーバー大砲用3Dオブジェクトとボス専用UIスプライトの初期化
	/// </summary>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, KHEngine::SpriteCommon* spriteCommon, uint32_t whiteTexIndex);

	/// <summary>
	/// 戦闘状態のリセット（リロード・リトライ時用）
	/// </summary>
	void Reset();

	/// <summary>
	/// タイムオーバー大砲演出を即座に開始
	/// </summary>
	void TriggerTimeOverCannonSequence(bool nonLethal, const BossBattleContext& ctx);

	/// <summary>
	/// WARNING警告演出を開始
	/// </summary>
	void StartWarningSequence(const BossBattleContext& ctx);

	/// <summary>
	/// ボス戦進行の毎フレーム更新
	/// </summary>
	void Update(float dt, const BossBattleContext& ctx);

	/// <summary>
	/// タイムオーバー大砲3Dオブジェクトの描画
	/// </summary>
	void Draw3D();

	/// <summary>
	/// ボスHPバースプライトの描画
	/// </summary>
	void DrawHpSprites(float hpRate);

	/// <summary>
	/// ボス戦専用UI（WARNING帯・タイマー・詳細HPバー等）の描画
	/// </summary>
	void DrawUI(bool isStartCutscene, bool isGameOver, bool isClear, const BossBattleContext& ctx);

	/// <summary>
	/// ボス設定の読み込み / 保存
	/// </summary>
	void LoadSettings(ArmoredTrainBoss* boss);
	void SaveSettings(ArmoredTrainBoss* boss);

	Step GetStep() const { return state_ ? state_->GetStep() : Step::kNotActive; }
	void SetDefeated();
	float GetSpawnProgressThreshold() const { return bossSpawnProgressThreshold_; }
	void SetSpawnProgressThreshold(float threshold) { bossSpawnProgressThreshold_ = threshold; }

	// エディタ・デバッグ制御用インターフェース
	void ForceStartBattle();
	void AbortTimeOverTest();
	void ResetToNotActive();
	bool IsTimeOverDebugNonLethal() const { return isTimeOverDebugNonLethal_; }
	void SetTimeOverDebugNonLethal(bool v) { isTimeOverDebugNonLethal_ = v; }
	bool IsTimeOverDebugLoop() const { return isTimeOverDebugLoop_; }
	void SetTimeOverDebugLoop(bool v) { isTimeOverDebugLoop_ = v; }
	float GetTimeOverTimer() const { return bossTimeOverTimer_; }
	float GetTimeOverDuration() const { return kBossTimeOverDuration; }

private:
	class NotActiveState;
	class WarningAlertState;
	class BattleState;
	class TimeOverAttackState;
	class DefeatedSequenceState;
	class FinishedState;

	void ChangeState(std::unique_ptr<State> nextState);
	void UpdateTimeOverCannonEffects(float dt, const BossBattleContext& ctx);

	std::unique_ptr<State> state_;
	float bossSpawnProgressThreshold_ = 0.60f; // 自動出現するレール進行度閾値（60%地点）
	float bossWarningTimer_ = 0.0f;
	static constexpr float kBossWarningDuration = 2.8f;
	float bossDefeatTimer_ = 0.0f;
	static constexpr float kBossDefeatDuration = 3.5f;
	float bossDisplayedHpRate_ = 1.0f; // 遅延追従HPバー用
	float bossWarningSirenTimer_ = 0.0f;

	// ボス戦制限時間 & タイムオーバー即死攻撃用
	float bossTimeLimit_ = 120.0f;       // ボス戦制限時間（秒）: 2分
	float bossRemainingTime_ = 120.0f;   // ボス戦残り時間（秒）: 2分
	float bossTimeOverTimer_ = 0.0f;     // 即死攻撃シークエンス用タイマー
	static constexpr float kBossTimeOverDuration = 4.0f; // 即死攻撃シークエンス時間
	bool isBossTimeOverFired_ = false;   // 即死攻撃発射フラグ
	bool isTimeOverDebugNonLethal_ = true;
	bool isTimeOverDebugLoop_ = false;

	std::unique_ptr<KHEngine::Object3d> bossTimeOverChargeSphere_; // タイムオーバー大砲チャージエネルギー球
	std::unique_ptr<KHEngine::Object3d> bossTimeOverBeam_;         // タイムオーバー大砲の極大砲撃ビーム

	// ボス戦専用UIスプライト
	std::unique_ptr<KHEngine::Sprite> bossHpBarBgSprite_;
	std::unique_ptr<KHEngine::Sprite> bossHpBarDelaySprite_;
	std::unique_ptr<KHEngine::Sprite> bossHpBarSprite_;
	std::unique_ptr<KHEngine::Sprite> bossWarningBandTopSprite_;
	std::unique_ptr<KHEngine::Sprite> bossWarningBandBottomSprite_;
	std::unique_ptr<KHEngine::Sprite> bossWarningFlashSprite_;
};

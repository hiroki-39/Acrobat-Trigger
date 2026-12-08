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

	class State
	{
	public:
		/// <summary>
		/// Stateのデストラクタ。
		/// </summary>
		virtual ~State() = default;

		/// <summary>
		/// 毎フレームの更新処理を行う。
		/// </summary>
		/// <param name="ctrl">ctrl</param>
		/// <param name="dt">フレーム経過時間（秒）</param>
		/// <param name="ctx">ctx</param>
		virtual void Update(BossBattleController& ctrl, float dt, const BossBattleContext& ctx) = 0;

		/// <summary>
		/// ステップ進行を取得する。
		/// </summary>
		/// <returns>取得したステップ進行。</returns>
		virtual Step GetStep() const = 0;
	};

	/// <summary>
	/// BossBattleControllerのコンストラクタ。
	/// </summary>
	BossBattleController();

	/// <summary>
	/// BossBattleControllerのデストラクタ。
	/// </summary>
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

	/// <summary>
	/// 設定の保存を行う。
	/// </summary>
	/// <param name="boss">ボスインスタンス</param>
	void SaveSettings(ArmoredTrainBoss* boss);

	/// <summary>
	/// ステップ進行を取得する。
	/// </summary>
	/// <returns>取得したステップ進行。</returns>
	Step GetStep() const { return state_ ? state_->GetStep() : Step::kNotActive; }

	/// <summary>
	/// Defeatedを設定する。
	/// </summary>
	void SetDefeated();

	/// <summary>
	/// 生成進捗Thresholdを取得する。
	/// </summary>
	/// <returns>取得した生成進捗Threshold。</returns>
	float GetSpawnProgressThreshold() const { return bossSpawnProgressThreshold_; }

	/// <summary>
	/// 生成進捗Thresholdを設定する。
	/// </summary>
	/// <param name="threshold">threshold</param>
	void SetSpawnProgressThreshold(float threshold) { bossSpawnProgressThreshold_ = threshold; }

	// エディタ・デバッグ制御用インターフェース
	void ForceStartBattle();

	/// <summary>
	/// 時間オーバーTestの中断を行う。
	/// </summary>
	void AbortTimeOverTest();

	/// <summary>
	/// ToNot有効状態のリセットを行う。
	/// </summary>
	void ResetToNotActive();

	/// <summary>
	/// 時間オーバーデバッグNonLethalかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsTimeOverDebugNonLethal() const { return isTimeOverDebugNonLethal_; }

	/// <summary>
	/// 時間オーバーデバッグNonLethalを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetTimeOverDebugNonLethal(bool v) { isTimeOverDebugNonLethal_ = v; }

	/// <summary>
	/// 時間オーバーデバッグLoopかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsTimeOverDebugLoop() const { return isTimeOverDebugLoop_; }

	/// <summary>
	/// 時間オーバーデバッグLoopを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetTimeOverDebugLoop(bool v) { isTimeOverDebugLoop_ = v; }

	/// <summary>
	/// 時間オーバータイマーを取得する。
	/// </summary>
	/// <returns>取得した時間オーバータイマー。</returns>
	float GetTimeOverTimer() const { return bossTimeOverTimer_; }

	/// <summary>
	/// 時間オーバー継続時間を取得する。
	/// </summary>
	/// <returns>取得した時間オーバー継続時間。</returns>
	float GetTimeOverDuration() const { return kBossTimeOverDuration; }

private:
	class NotActiveState;
	class WarningAlertState;
	class BattleState;
	class TimeOverAttackState;
	class DefeatedSequenceState;
	class FinishedState;

	/// <summary>
	/// 状態の変更を行う。
	/// </summary>
	/// <param name="nextState">next状態</param>
	void ChangeState(std::unique_ptr<State> nextState);

	/// <summary>
	/// 時間オーバーCannonEffectsの更新を行う。
	/// </summary>
	/// <param name="dt">フレーム経過時間（秒）</param>
	/// <param name="ctx">ctx</param>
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

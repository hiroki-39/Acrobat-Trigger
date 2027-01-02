#pragma once
#include "KHEngine/Graphics/3d/Particle/ParticleEffect.h"
#include "Game/System/PlayerThrusterVfx.h"
#include "Game/System/WeaponPurgeVfx.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include "KHEngine/Math/Matrix4x4.h"
#include <vector>
#include <memory>
#include <random>

namespace KHEngine { class DirectXCommon; }
namespace KHEngine { class SrvManager; }
namespace KHEngine { class Object3dCommon; }
namespace KHEngine { class Camera; }
namespace KHEngine { class PostProcess; }

/// <summary>
/// ゲームプレイ中のパーティクルエフェクト群およびボクセル着弾粒子を管理するクラス
/// </summary>
class GamePlayVfxManager
{
public:
	/// <summary>
	/// 全パーティクルエフェクトの初期化とJSON読み込み
	/// </summary>
	void Initialize(KHEngine::DirectXCommon* dxCommon, KHEngine::SrvManager* srvManager);

	/// <summary>
	/// 全エフェクトおよびボクセル粒子の消去（リセット・リトライ時用）
	/// </summary>
	void ClearAll();

	/// <summary>
	/// ミサイル着弾時のサイバーボクセルブロック粒子を生成
	/// </summary>
	void SpawnVoxelHitParticles(const KHEngine::Vector3& worldPos, KHEngine::Camera* activeCamera, int count = 28, float minSize = 1.2f, float maxSize = 2.5f);

	/// <summary>
	/// プレイヤー弾ヒット専用の極小・細長マイクロチップ型ボクセル粒子を生成（他エフェクトと重複・肥大化しない）
	/// </summary>
	void SpawnBulletHitVoxelParticles(const KHEngine::Vector3& worldPos, const KHEngine::Vector3& bulletVel);

	/// <summary>
	/// 地形・ビル側面を擦った際のサイバー空間向けデジタル火花（高輝度シアン＆エレクトリックアンバーの極細スパーク）を生成
	/// </summary>
	void SpawnTerrainScrapeSparks(const KHEngine::Vector3& worldPos, const KHEngine::Vector3& surfaceNormal, const KHEngine::Vector3& playerForward);

	/// <summary>
	/// 通常敵撃破時：ボス撃破ディゾルブと同系色の上昇ボクセル粒子を生成
	/// </summary>
	void SpawnEnemyDissolveShards(const KHEngine::Vector3& centerPos);

	/// <summary>
	/// メモリ出現・回収時のサイバーボクセル粒子バーストを生成
	/// </summary>
	void SpawnMemoryBurstParticles(const KHEngine::Vector3& centerPos, const KHEngine::Vector4& color, int count = 14, float speedScale = 1.0f);

	/// <summary>
	/// メモリ吸引中のデータ光トレイル粒子を生成
	/// </summary>
	void SpawnMemoryTrailParticle(const KHEngine::Vector3& pos, const KHEngine::Vector4& color);

	/// <summary>
	/// メモリドロップ浮遊中に周囲で下から上へ昇るボクセルブロックを生成
	/// </summary>
	void SpawnMemoryAmbientVoxel(const KHEngine::Vector3& centerPos, const KHEngine::Vector4& color, float modelRadius);

	/// <summary>
	/// 強化リング・回復リング通過時のサイバーボクセル＆リングスパークを生成
	/// </summary>
	void SpawnRingPassParticles(const KHEngine::Vector3& centerPos, bool isHeal);

	/// <summary>
	/// スラスター・ウィンド以外のエフェクトおよびボクセル粒子の更新
	/// </summary>
	void UpdateEffects(float dt, const KHEngine::Matrix4x4& viewMatrix, const KHEngine::Matrix4x4& projectionMatrix, const KHEngine::Matrix4x4& billboardMatrix, const KHEngine::Vector3& playerMoveDelta = { 0.0f, 0.0f, 0.0f });

	/// <summary>
	/// 自機スラスター・ウィンド・全VFXの毎フレーム更新
	/// </summary>
	void UpdatePlayerVfx(float dt, class Player* player, KHEngine::Camera* activeCamera, bool isPlaying, bool isPaused, bool isStartCutscene, bool isPlayingPhase, bool isGameOver, bool isClear, float cutsceneTimer, bool isThrusterReady, float gameSpeed, std::mt19937& randomEngine);

	/// <summary>
	/// プレイヤー被弾時の3D三角形プリズム＆デジタルスパーク粒子を生成
	/// </summary>
	void SpawnPlayerDamageParticles(const KHEngine::Vector3& hitPos);

	/// <summary>
	/// 翼破損時の間欠サイバー・ショート放電パラメータ
	/// </summary>
	struct WingBreakVfxStyle
	{
		int sparkCount = 6;
		float sparkLength = 0.90f;
		float sparkLife = 0.11f;
		int emitCount = 5;
		float scaleMin = 0.05f;
		float scaleMax = 0.11f;
		float lifeMin = 0.09f;
		float lifeMax = 0.20f;
		float backSpeed = 1.2f;
		float spreadSpeed = 3.0f;
		float drag = 4.2f;
		float playerFollowRate = 0.96f;
		float spawnOffsetX = 0.25f;
		float spawnAreaWidth = 0.70f;
		float spawnAreaDepth = 0.90f;
		float spawnAreaHeight = 0.30f;
	};

	/// <summary>
	/// プレイヤー翼損傷・破損時の3D三角形プリズム＆デジタルスパーク粒子を生成（自機追従＋欠損部滞留＋ImGui調整対応）
	/// </summary>
	void SpawnWingBreakParticles(const KHEngine::Vector3& wingPos, const KHEngine::Vector3& rightAxis, const KHEngine::Vector3& forwardAxis, float wingSign, bool isBroken, bool isContinuous = false, const WingBreakVfxStyle* style = nullptr);

	/// <summary>
	/// メモリー取得時の武装換装演出パーティクル（白熱包み込み・パーツ間移動・モデル切替バースト）を生成
	/// </summary>
	void SpawnWeaponTransformParticles(
		const KHEngine::Vector3& bodyWeaponPos,
		const KHEngine::Vector3& leftTipPos,
		const KHEngine::Vector3& rightTipPos,
		const KHEngine::Vector3& rightAxis,
		const KHEngine::Vector3& upAxis,
		const KHEngine::Vector3& forwardAxis,
		const KHEngine::Vector4& targetColor,
		float progress,
		bool isSwitchBurst,
		bool isRevert = false,
		bool isDepleted = false);

	/// <summary>
	/// ブースト時のRadialBlur・ジャスト回避時のVignette/Grayscale・サイバーパンク被弾＆低HPポストプロセスを更新
	/// </summary>
	void UpdatePostProcessEffects(KHEngine::PostProcess* pp, bool isBoosting, bool& isJustDodgeActive, float& justDodgeTimer, float justDodgeMaxTime, float damagePulse = 0.0f, float hpRatio = 1.0f, float dt = 1.0f / 60.0f);

	/// <summary>
	/// シーン終了時のポストプロセスエフェクトリセット
	/// </summary>
	void ResetPostProcess(KHEngine::PostProcess* pp);

	/// <summary>
	/// 全エフェクトおよびボクセル粒子の描画
	/// </summary>
	void Draw(bool drawThruster, bool drawWind, KHEngine::Object3dCommon* object3dCommon);

	/// <summary>
	/// スラスターエフェクトを取得する。
	/// </summary>
	/// <returns>取得したスラスターエフェクト。</returns>
	KHEngine::ParticleEffect* GetThrusterEffect() { return &thrusterEffect_; }

	/// <summary>
	/// Explosionエフェクトを取得する。
	/// </summary>
	/// <returns>取得したExplosionエフェクト。</returns>
	KHEngine::ParticleEffect* GetExplosionEffect() { return &explosionEffect_; }

	/// <summary>
	/// ヒットエフェクトを取得する。
	/// </summary>
	/// <returns>取得したヒットエフェクト。</returns>
	KHEngine::ParticleEffect* GetHitEffect() { return &hitEffect_; }

	/// <summary>
	/// 回避エフェクトを取得する。
	/// </summary>
	/// <returns>取得した回避エフェクト。</returns>
	KHEngine::ParticleEffect* GetDodgeEffect() { return &dodgeEffect_; }

	/// <summary>
	/// Trailエフェクトを取得する。
	/// </summary>
	/// <returns>取得したTrailエフェクト。</returns>
	KHEngine::ParticleEffect* GetTrailEffect() { return &trailEffect_; }

	/// <summary>
	/// ミサイルSmokeエフェクトを取得する。
	/// </summary>
	/// <returns>取得したミサイルSmokeエフェクト。</returns>
	KHEngine::ParticleEffect* GetMissileSmokeEffect() { return &missileSmokeEffect_; }

	/// <summary>
	/// リングエフェクトを取得する。
	/// </summary>
	/// <returns>取得したリングエフェクト。</returns>
	KHEngine::ParticleEffect* GetRingEffect() { return &ringEffect_; }

	/// <summary>
	/// Healリングエフェクトを取得する。
	/// </summary>
	/// <returns>取得したHealリングエフェクト。</returns>
	KHEngine::ParticleEffect* GetHealRingEffect() { return &healRingEffect_; }

	/// <summary>
	/// Windエフェクトを取得する。
	/// </summary>
	/// <returns>取得したWindエフェクト。</returns>
	KHEngine::ParticleEffect* GetWindEffect() { return &windEffect_; }

private:
	/// <summary>
	/// Voxelパーティクルの追加を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	/// <param name="position">座標</param>
	/// <param name="velocity">速度ベクトル</param>
	/// <param name="rotation">回転角</param>
	/// <param name="rotSpeed">rot速度</param>
	/// <param name="scale">スケール値</param>
	/// <param name="color">色（RGBA）</param>
	/// <param name="maxLife">maxLife</param>
	void AddVoxelParticle(
		KHEngine::Object3dCommon* object3dCommon,
		const KHEngine::Vector3& position,
		const KHEngine::Vector3& velocity,
		const KHEngine::Vector3& rotation,
		const KHEngine::Vector3& rotSpeed,
		const KHEngine::Vector3& scale,
		const KHEngine::Vector4& color,
		float maxLife);

	struct VoxelHitParticle
	{
		std::unique_ptr<KHEngine::Object3d> obj;
		KHEngine::Vector3 position;
		KHEngine::Vector3 velocity;
		KHEngine::Vector3 rotation;
		KHEngine::Vector3 rotSpeed;
		KHEngine::Vector3 scale;
		KHEngine::Vector4 color;
		float life = 0.0f;
		float maxLife = 0.6f;
	};

	KHEngine::ParticleEffect thrusterEffect_;
	PlayerThrusterVfx playerThrusterVfx_;
	WeaponPurgeVfx weaponPurgeVfx_;
	KHEngine::ParticleEffect explosionEffect_;
	KHEngine::ParticleEffect hitEffect_;
	KHEngine::ParticleEffect dodgeEffect_;
	KHEngine::ParticleEffect trailEffect_;
	KHEngine::ParticleEffect missileSmokeEffect_;
	KHEngine::ParticleEffect ringEffect_;
	KHEngine::ParticleEffect healRingEffect_;
	KHEngine::ParticleEffect windEffect_;

	std::vector<VoxelHitParticle> voxelHitParticles_;

	// プレイヤー被弾時・翼破損時・武器換装時 3D三角形プリズム＆横長デジタルスパーク
	struct DamagePrismParticle
	{
		KHEngine::Vector3 position;
		KHEngine::Vector3 velocity;
		KHEngine::Vector3 rotation;
		KHEngine::Vector3 rotSpeed;
		float scale = 0.18f;
		float life = 0.0f;
		float maxLife = 0.30f;
		float drag = 3.2f;
		float playerFollowRate = 0.0f; // 自機移動量への追従率 (0.0=ワールド固定, ~0.95=自機周囲に滞留)
		bool isCyberCyan = false;      // true: シアン→マゼンタのサイバー翼破損グラデーション
		bool useCustomColor = false;   // true: startColor → endColor のカスタム色を使用
		KHEngine::Vector4 startColor = { 1.45f, 1.45f, 1.55f, 1.0f };
		KHEngine::Vector4 endColor = { 1.0f, 0.35f, 0.08f, 0.0f };
	};
	struct DamageLineSpark
	{
		KHEngine::Vector3 position;
		KHEngine::Vector3 velocity;
		KHEngine::Vector3 startScale;
		KHEngine::Vector3 endScale;
		float life = 0.0f;
		float maxLife = 0.22f;
		float playerFollowRate = 0.0f;
		float zRotation = 0.0f;      // ビルボード面内回転角 (rad) — 放電アークのランダム角度表現用
		float flickerPhase = 0.0f;   // 0より大きい時、電気ショート風の瞬間明滅を適用
		bool useCustomColor = false;
		KHEngine::Vector4 customColor = { 1.50f, 0.08f, 0.38f, 0.95f };
	};
	static constexpr uint32_t kMaxDamagePrisms = 320;
	static constexpr uint32_t kMaxDamageSparks = 96;
	KHEngine::ParticleRenderer damagePrismRenderer_;
	KHEngine::ParticleRenderer damageSparkRenderer_;
	std::vector<DamagePrismParticle> damagePrisms_;
	std::vector<DamageLineSpark> damageSparks_;
	uint32_t damagePrismCount_ = 0;
	uint32_t damageSparkCount_ = 0;
	float lowHpPulsePhase_ = 0.0f;
	KHEngine::Vector3 prevPlayerWorldPos_ = { 0.0f, 0.0f, 0.0f };
	bool hasPrevPlayerPos_ = false;
	int bulletHitSpawnCountThisFrame_ = 0; // 1フレーム内の着弾VFX生成回数（拡散弾同時着弾のスパイク防止用）
	float scrapeSparkCooldown_ = 0.0f;     // 地形擦り火花の生成間引きタイマー（FPS低下防止用）
};

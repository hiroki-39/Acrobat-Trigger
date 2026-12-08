#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Graphics/3d/Particle/ParticleRenderer.h"
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include "KHEngine/Math/Matrix4x4.h"
#include "KHEngine/Math/Quaternion.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace KHEngine { class DirectXCommon; }
namespace KHEngine { class SrvManager; }
namespace KHEngine { class Object3dCommon; }

/// <summary>
/// プレイヤー武器パージ（手動破棄）・弾切れ復帰時の3Dパーツ分離＆パーティクル演出専用クラス
/// 旧武器パーツモデルを機体から切り離し、ワールド空間で回転・落下・消滅させながら
/// プリズム破片とデジタルスパークを発生させる。パラメータは JSON から読み込む。
/// </summary>
class WeaponPurgeVfx
{
public:
	enum class PartSlot
	{
		kBodyWeapon = 0,
		kLeftTip,
		kRightTip
	};

	struct PartSnapshot
	{
		PartSlot slot = PartSlot::kBodyWeapon;
		std::string modelName;
		KHEngine::Matrix4x4 worldMatrix = KHEngine::Matrix4x4::Identity();
		KHEngine::Vector3 visualCenterPos = { 0.0f, 0.0f, 0.0f }; // パーティクル発生用の見た目中心座標
	};

	struct SpawnRequest
	{
		std::vector<PartSnapshot> parts;
		KHEngine::Vector3 rightAxis = { 1.0f, 0.0f, 0.0f };
		KHEngine::Vector3 upAxis = { 0.0f, 1.0f, 0.0f };
		KHEngine::Vector3 forwardAxis = { 0.0f, 0.0f, 1.0f };
		KHEngine::Vector4 weaponColor = { 0.2f, 0.9f, 1.0f, 1.0f };
		bool isDepleted = false; // false: 手動パージ / true: 弾切れ復帰
	};

	/// <summary>
	/// 演出モード別パラメータ（JSON外部化対応）
	/// </summary>
	struct ModeParams
	{
		float partLife = 0.75f;           // 分離パーツの生存時間（秒）
		float outwardSpeed = 10.5f;       // 左右翼端の外側への射出速度
		float bodyUpSpeed = 5.5f;         // 胴体武器の上方向初速
		float wingUpSpeed = 2.8f;         // 翼端パーツの上方向初速
		float backwardSpeed = 2.8f;       // 自機に対する相対的な後方離脱速度
		float initialFollowRate = 0.94f;  // 分離直後の自機前進慣性への追従率（0.0〜1.0）
		float followDecayRate = 0.65f;    // 時間経過による追従率の減衰（空気抵抗で後方へ流れる）
		float particleFollowRate = 0.78f; // 破片・スパークの自機前進への追従率
		float gravity = 5.5f;             // 落下重力加速度
		float drag = 1.2f;                // 速度減衰率
		float spinSpeedMin = 6.5f;        // 最小回転速度（rad/s）
		float spinSpeedMax = 12.0f;       // 最大回転速度（rad/s）
		float fadeStartRatio = 0.55f;     // フェード・縮小開始比率（0.0〜1.0）
		float flashDuration = 0.12f;      // 分離直後の白熱フラッシュ時間（秒）
		float flickerSpeed = 0.0f;        // 枯渇明滅スピード（0なら明滅なし）
		float endColorScale = 0.75f;      // 終盤の輝度倍率
		int burstPrismCount = 10;         // 分離瞬間のプリズム破片数（1パーツあたり）
		int burstSparkCount = 4;          // 分離瞬間のスパーク本数（1パーツあたり）
		float trailEmitInterval = 0.045f; // 飛行中のトレイル粒子発生間隔（秒）
		float prismScaleMin = 0.08f;      // プリズム破片最小サイズ
		float prismScaleMax = 0.16f;      // プリズム破片最大サイズ
		float prismLifeMin = 0.20f;       // プリズム破片最小寿命（秒）
		float prismLifeMax = 0.42f;       // プリズム破片最大寿命（秒）
		float sparkLength = 1.25f;        // スパーク長さ倍率
		float sparkLife = 0.20f;          // スパーク寿命（秒）
		KHEngine::Vector4 accentColor = { 1.45f, 1.45f, 1.55f, 1.0f }; // 閃光・枯渇スパーク用アクセント色
	};

	struct Config
	{
		ModeParams manual;
		ModeParams depleted;
	};

	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	/// <param name="dxCommon">DirectXCommonインスタンス</param>
	/// <param name="srvManager">SrvManagerインスタンス</param>
	void Initialize(KHEngine::DirectXCommon* dxCommon, KHEngine::SrvManager* srvManager);

	/// <summary>
	/// 保持データをすべてクリアする。
	/// </summary>
	void Clear();

	/// <summary>
	/// 設定の読み込みを行う。
	/// </summary>
	/// <param name="filepath">filepath</param>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool LoadConfig(const std::string& filepath = "resources/json/effects/weapon_purge_vfx.json");

	/// <summary>
	/// 設定の保存を行う。
	/// </summary>
	/// <param name="filepath">filepath</param>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool SaveConfig(const std::string& filepath = "resources/json/effects/weapon_purge_vfx.json") const;

	/// <summary>
	/// 生成処理を行う。
	/// </summary>
	/// <param name="request">request</param>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	void Spawn(const SpawnRequest& request, KHEngine::Object3dCommon* object3dCommon);

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="dt">フレーム経過時間（秒）</param>
	/// <param name="viewMatrix">view行列</param>
	/// <param name="projectionMatrix">projection行列</param>
	/// <param name="billboardMatrix">billboard行列</param>
	/// <param name="playerMoveDelta">player移動Delta</param>
	void Update(float dt, const KHEngine::Matrix4x4& viewMatrix, const KHEngine::Matrix4x4& projectionMatrix, const KHEngine::Matrix4x4& billboardMatrix, const KHEngine::Vector3& playerMoveDelta = { 0.0f, 0.0f, 0.0f });

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	void Draw(KHEngine::Object3dCommon* object3dCommon);

	bool HasActiveEffects() const { return !purgedParts_.empty() || prismCount_ > 0 || sparkCount_ > 0; }

private:
	struct PurgedPart
	{
		std::unique_ptr<KHEngine::Object3d> object;
		KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 initialPosition = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 initialVisualCenter = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 forwardAxis = { 0.0f, 0.0f, 1.0f };
		KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
		KHEngine::Quaternion rotation = KHEngine::Quaternion::Identity();
		KHEngine::Vector3 spinAxis = { 1.0f, 0.0f, 0.0f };
		float spinSpeed = 8.0f;
		KHEngine::Vector3 baseScale = { 1.0f, 1.0f, 1.0f };
		KHEngine::Vector4 weaponColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		float life = 0.0f;
		float maxLife = 0.75f;
		float trailAccum = 0.0f;
		float flickerPhase = 0.0f;
		bool isDepleted = false;
	};

	struct PrismParticle
	{
		KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 rotation = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 rotSpeed = { 0.0f, 0.0f, 0.0f };
		float scale = 0.12f;
		float life = 0.0f;
		float maxLife = 0.30f;
		float drag = 2.6f;
		float playerFollowRate = 0.78f;
		KHEngine::Vector4 startColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		KHEngine::Vector4 endColor = { 1.0f, 1.0f, 1.0f, 0.0f };
	};

	struct SparkParticle
	{
		KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 startScale = { 1.0f, 0.08f, 1.0f };
		KHEngine::Vector3 endScale = { 2.0f, 0.02f, 1.0f };
		float zRotation = 0.0f;
		float life = 0.0f;
		float maxLife = 0.20f;
		float playerFollowRate = 0.78f;
		KHEngine::Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
	};

	/// <summary>
	/// Defaultsの初期化を行う。
	/// </summary>
	void InitDefaults();

	/// <summary>
	/// BurstParticlesの発生を行う。
	/// </summary>
	/// <param name="center">center</param>
	/// <param name="ejectDir">eject方向</param>
	/// <param name="weaponColor">weapon色</param>
	/// <param name="params">params</param>
	/// <param name="isDepleted">isDepleted</param>
	void EmitBurstParticles(const KHEngine::Vector3& center, const KHEngine::Vector3& ejectDir, const KHEngine::Vector4& weaponColor, const ModeParams& params, bool isDepleted);

	/// <summary>
	/// TrailParticlesの発生を行う。
	/// </summary>
	/// <param name="center">center</param>
	/// <param name="partVel">part速度</param>
	/// <param name="weaponColor">weapon色</param>
	/// <param name="params">params</param>
	/// <param name="isDepleted">isDepleted</param>
	void EmitTrailParticles(const KHEngine::Vector3& center, const KHEngine::Vector3& partVel, const KHEngine::Vector4& weaponColor, const ModeParams& params, bool isDepleted);

	/// <summary>
	/// Decomposeワールド行列処理を行う。
	/// </summary>
	/// <param name="mat">mat</param>
	/// <param name="outPos">out位置</param>
	/// <param name="outRot">out回転</param>
	/// <param name="outScale">outスケール</param>
	static void DecomposeWorldMatrix(const KHEngine::Matrix4x4& mat, KHEngine::Vector3& outPos, KHEngine::Quaternion& outRot, KHEngine::Vector3& outScale);

private:
	static constexpr uint32_t kMaxPrisms = 256;
	static constexpr uint32_t kMaxSparks = 96;
	static constexpr size_t kMaxPurgedParts = 24;

	Config config_{};
	KHEngine::ParticleRenderer prismRenderer_;
	KHEngine::ParticleRenderer sparkRenderer_;
	std::vector<PurgedPart> purgedParts_;
	std::vector<PrismParticle> prisms_;
	std::vector<SparkParticle> sparks_;
	uint32_t prismCount_ = 0;
	uint32_t sparkCount_ = 0;
	bool isInitialized_ = false;
};

#pragma once
#include "KHEngine/Graphics/3d/Particle/ParticleRenderer.h"
#include "KHEngine/Graphics/3d/Particle/ParticleManager.h"
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include "KHEngine/Math/Matrix4x4.h"
#include <vector>
#include <array>
#include <deque>
#include <random>
#include <cstdint>

namespace KHEngine { class DirectXCommon; }
namespace KHEngine { class SrvManager; }

/// <summary>
/// プレイヤースラスター（バーナー）専用VFXクラス
/// ・① コアノズル（噴射口固定の幾何学3Dコーン：純白中心核＋青/オレンジ外周グロー）
/// ・② ウェイクトレイル（細い光の帯リボン＋バレルロール時の主翼端ベイパーライン）
/// ・③ デジタルスパーク（極小ドット粒子）
/// ・④ ブースト開始時のハニカム（六角形）回転衝撃波リング
/// </summary>
class PlayerThrusterVfx
{
public:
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
	/// 毎フレーム更新
	/// </summary>
	/// <param name="dt">経過時間（秒）</param>
	/// <param name="playerWorldMatrix">自機のワールド行列</param>
	/// <param name="viewMatrix">ビュー行列</param>
	/// <param name="projectionMatrix">プロジェクション行列</param>
	/// <param name="billboardMatrix">ビルボード回転行列</param>
	/// <param name="isActive">スラスター稼働中か（非稼働時は新規放出停止・ノズル非表示）</param>
	/// <param name="isBoosting">ブースト加速中か</param>
	/// <param name="isRolling">バレルロール中か</param>
	/// <param name="isWingVaporActive">主翼端ベイパーラインを発生させるか</param>
	/// <param name="randomEngine">乱数生成器</param>
	void Update(
		float dt,
		const KHEngine::Matrix4x4& playerWorldMatrix,
		const KHEngine::Matrix4x4& viewMatrix,
		const KHEngine::Matrix4x4& projectionMatrix,
		const KHEngine::Matrix4x4& billboardMatrix,
		bool isActive,
		bool isBoosting,
		bool isRolling,
		bool isWingVaporActive,
		std::mt19937& randomEngine,
		const std::vector<KHEngine::Vector3>* funnelPositions = nullptr,
		const std::vector<uint8_t>* funnelIsAttacking = nullptr);

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	void Draw();

private:
	struct VertexData
	{
		KHEngine::Vector4 position;
		KHEngine::Vector2 texcoord;
		KHEngine::Vector3 normal;
	};

	struct TrailPoint
	{
		KHEngine::Vector3 position;
		float age = 0.0f;
		float maxLife = 0.25f;
	};

	struct DigitalSpark
	{
		KHEngine::Vector3 position;
		KHEngine::Vector3 velocity;
		KHEngine::Vector3 rotation = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 rotSpeed = { 6.0f, 8.0f, 5.0f };
		float scale = 0.03f;
		float age = 0.0f;
		float maxLife = 0.25f;
	};

	struct HoneycombRing
	{
		KHEngine::Vector3 position;
		KHEngine::Vector3 velocity;
		KHEngine::Vector3 forward;
		KHEngine::Vector3 right;
		KHEngine::Vector3 up;
		KHEngine::Vector4 color;
		float startScale = 0.35f;
		float endScale = 2.0f;
		float rotZ = 0.0f;
		float rotSpeed = 6.0f;
		float delay = 0.0f;
		float age = 0.0f;
		float maxLife = 0.35f;
	};

	/// <summary>
	/// Coneメッシュの初期化を行う。
	/// </summary>
	void InitConeMesh();

	/// <summary>
	/// Trailメッシュの初期化を行う。
	/// </summary>
	void InitTrailMesh();

	/// <summary>
	/// Sparkメッシュの初期化を行う。
	/// </summary>
	void InitSparkMesh();

	/// <summary>
	/// Honeycombメッシュの初期化を行う。
	/// </summary>
	void InitHoneycombMesh();

	/// <summary>
	/// Trailキューの更新を行う。
	/// </summary>
	/// <param name="trail">trail</param>
	/// <param name="currentPos">current位置</param>
	/// <param name="dt">フレーム経過時間（秒）</param>
	/// <param name="maxLife">maxLife</param>
	/// <param name="emit">emit</param>
	void UpdateTrailQueue(std::deque<TrailPoint>& trail, const KHEngine::Vector3& currentPos, float dt, float maxLife, bool emit);

	/// <summary>
	/// RibbonVerticesの構築を行う。
	/// </summary>
	/// <param name="trail">trail</param>
	/// <param name="cameraPos">camera位置</param>
	/// <param name="baseHalfWidth">baseHalfWidth</param>
	/// <param name="outVertices">outVertices</param>
	void BuildRibbonVertices(
		const std::deque<TrailPoint>& trail,
		const KHEngine::Vector3& cameraPos,
		float baseHalfWidth,
		std::vector<VertexData>& outVertices);

	/// <summary>
	/// Pointの座標変換を行う。
	/// </summary>
	/// <param name="p">p</param>
	/// <param name="m">m</param>
	/// <returns>処理結果の戻り値。</returns>
	static KHEngine::Vector3 TransformPoint(const KHEngine::Vector3& p, const KHEngine::Matrix4x4& m);

	/// <summary>
	/// ExtractNormalizedAxis処理を行う。
	/// </summary>
	/// <param name="m">m</param>
	/// <param name="row">row</param>
	/// <returns>処理結果の戻り値。</returns>
	static KHEngine::Vector3 ExtractNormalizedAxis(const KHEngine::Matrix4x4& m, int row);

	/// <summary>
	/// Extractカメラ位置処理を行う。
	/// </summary>
	/// <param name="viewMatrix">view行列</param>
	/// <returns>処理結果の戻り値。</returns>
	static KHEngine::Vector3 ExtractCameraPosition(const KHEngine::Matrix4x4& viewMatrix);

private:
	KHEngine::DirectXCommon* dxCommon_ = nullptr;
	KHEngine::SrvManager* srvManager_ = nullptr;

	// ① コアノズル（8角錐3Dコーン：内側純白コア＋外側カラーグロー × 左右）
	KHEngine::ParticleRenderer coneRenderer_;
	uint32_t coneInstanceCount_ = 0;
	float pulseTimer_ = 0.0f;
	float boostBlend_ = 0.0f; // 0.0=通常(青), 1.0=ブースト(オレンジ)

	// ② ウェイクトレイル（動的リボンメッシュ：中心白コア＋シアン＋マゼンタアウター）
	static constexpr uint32_t kMaxTrailPoints = 48;
	static constexpr uint32_t kMaxRibbonVertices = 4096;
	KHEngine::ParticleRenderer trailCoreRenderer_;
	KHEngine::ParticleRenderer trailGlowRenderer_;
	KHEngine::ParticleRenderer trailMagentaRenderer_;
	uint32_t trailCoreVertexCount_ = 0;
	uint32_t trailGlowVertexCount_ = 0;
	uint32_t trailMagentaVertexCount_ = 0;
	bool drawTrails_ = false;

	std::deque<TrailPoint> leftBurnerTrail_;
	std::deque<TrailPoint> rightBurnerTrail_;
	std::deque<TrailPoint> leftWingVaporTrail_;
	std::deque<TrailPoint> rightWingVaporTrail_;
	std::array<std::deque<TrailPoint>, 4> funnelVaporTrails_;
	std::array<bool, 4> funnelVaporAttacking_{};

	// ③ デジタルスパーク（極小ドット粒子）
	static constexpr uint32_t kMaxSparks = 128;
	KHEngine::ParticleRenderer sparkRenderer_;
	std::vector<DigitalSpark> sparks_;
	uint32_t sparkInstanceCount_ = 0;
	float sparkSpawnAccum_ = 0.0f;

	// ④ ブースト開始時サイバー破線衝撃波リング＆クロス閃光
	static constexpr uint32_t kMaxRings = 16;
	KHEngine::ParticleRenderer ringRenderer_;
	KHEngine::ParticleRenderer flashRenderer_;
	std::vector<HoneycombRing> rings_;
	uint32_t ringInstanceCount_ = 0;
	uint32_t flashInstanceCount_ = 0;

	bool prevBoosting_ = false;
	bool hasPrevPos_ = false;
	KHEngine::Vector3 prevShipPos_ = { 0.0f, 0.0f, 0.0f };
};

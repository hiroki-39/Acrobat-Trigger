#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Graphics/3d/Particle/ParticleRenderer.h"
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include "KHEngine/Math/Matrix4x4.h"
#include <vector>
#include <memory>

namespace KHEngine { class Object3dCommon; }

/// <summary>
/// プレイヤー武器共通のサイバーVFXシステム
/// ボムVFXで確立した「白 → 青/シアン → マゼンタ」の3色グラデーション、
/// 加算合成多層幾何学（十字閃光・破線デジタルリング・グリッチ線）、
/// および小型サイバーボクセル粒子を一括管理する
/// </summary>
class CyberVfxSystem {
public:
    static constexpr size_t kMaxVoxelPool = 160;
    static constexpr size_t kMaxBillboardPool = 128;

    enum class TexKind {
        kStarBlink = 0,
        kDigitalRing,
        kSoftFade,
        kLineGlow
    };

    struct BillboardParticle {
        bool active = false;
        TexKind texKind = TexKind::kStarBlink;
        KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 startScale = { 1.0f, 1.0f, 1.0f };
        KHEngine::Vector3 endScale = { 1.0f, 1.0f, 1.0f };
        bool useBillboard = true;
        KHEngine::Vector3 rotEuler = { 0.0f, 0.0f, 0.0f };
        float rotZ = 0.0f;
        float rotSpeed = 0.0f;
        float delay = 0.0f;
        float life = 0.0f;
        float maxLife = 0.25f;
        bool useCustomColor = false;
        KHEngine::Vector4 startColor = { 1.0f, 1.0f, 1.0f, 1.0f };
        KHEngine::Vector4 endColor = { 1.0f, 1.0f, 1.0f, 0.0f };
        float alphaScale = 1.0f;
        bool rapidShrink = false;
    };

    struct VoxelParticle {
        bool active = false;
        std::unique_ptr<KHEngine::Object3d> obj = nullptr;
        KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 rotation = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 rotSpeed = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 scale = { 1.0f, 1.0f, 1.0f };
        float drag = 2.0f;
        float life = 0.0f;
        float maxLife = 0.35f;
    };

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="object3dCommon">Object3dCommonインスタンス</param>
    void Initialize(KHEngine::Object3dCommon* object3dCommon);

    /// <summary>
    /// 保持データをすべてクリアする。
    /// </summary>
    void Clear();

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    /// <param name="gameSpeed">game速度</param>
    void Update(float gameSpeed);

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Draw();

    /// <summary>
    /// 通常弾・ファンネル用のシャープなマズルフラッシュ（十字閃光＋極小破線リング＋ボクセル粒）
    /// </summary>
    void TriggerMuzzleFlash(const KHEngine::Vector3& pos, float scale = 1.0f);

    /// <summary>
    /// 拡散弾用のワイドなマズルフラッシュ（扇状破線リング＋グリッチ線＋ボクセル粒）
    /// </summary>
    void TriggerSpreadMuzzle(const KHEngine::Vector3& pos);

    /// <summary>
    /// 飛行中のデジタルブロック残像（極小キューブ）を1個発生
    /// </summary>
    void SpawnTrailVoxel(const KHEngine::Vector3& pos, const KHEngine::Vector3& vel, float size = 0.22f, float maxLife = 0.25f);

    /// <summary>
    /// メモリ武器・ファンネル体当たり等の着弾ヒット用 正方形ボクセルエフェクト
    /// </summary>
    void TriggerBulletHit(const KHEngine::Vector3& pos, const KHEngine::Vector3& vel);

    /// <summary>
    /// EvaluateThreeStage色処理を行う。
    /// </summary>
    /// <param name="ratio">ratio</param>
    /// <param name="alphaScale">alphaスケール</param>
    /// <returns>処理結果の戻り値。</returns>
    static KHEngine::Vector4 EvaluateThreeStageColor(float ratio, float alphaScale = 1.0f);

private:
    struct VertexData {
        KHEngine::Vector4 position;
        KHEngine::Vector2 texcoord;
        KHEngine::Vector3 normal;
    };

    /// <summary>
    /// Billboardの生成を行う。
    /// </summary>
    /// <param name="desc">desc</param>
    void SpawnBillboard(const BillboardParticle& desc);

    /// <summary>
    /// Voxelの生成を行う。
    /// </summary>
    /// <param name="pos">座標</param>
    /// <param name="vel">速度ベクトル</param>
    /// <param name="rotSpeed">rot速度</param>
    /// <param name="scale">スケール値</param>
    /// <param name="maxLife">maxLife</param>
    /// <param name="drag">drag</param>
    void SpawnVoxel(const KHEngine::Vector3& pos, const KHEngine::Vector3& vel, const KHEngine::Vector3& rotSpeed, const KHEngine::Vector3& scale, float maxLife, float drag);

    KHEngine::Object3dCommon* object3dCommon_ = nullptr;
    std::vector<BillboardParticle> billboardPool_;
    std::vector<VoxelParticle> voxelPool_;

    KHEngine::ParticleRenderer starBlinkRenderer_;
    KHEngine::ParticleRenderer digitalRingRenderer_;
    KHEngine::ParticleRenderer softFadeRenderer_;
    KHEngine::ParticleRenderer lineGlowRenderer_;
    uint32_t starBlinkCount_ = 0;
    uint32_t digitalRingCount_ = 0;
    uint32_t softFadeCount_ = 0;
    uint32_t lineGlowCount_ = 0;
};

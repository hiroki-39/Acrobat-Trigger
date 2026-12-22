#pragma once
#include "IWeapon.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Graphics/3d/Particle/ParticleRenderer.h"
#include <memory>
#include <vector>
#include <deque>

/// <summary>
/// 爆弾兵器（スマートボム / サイバー・ディスラプター）
/// 外枠ケージ（bom_1）＋多面体コア（bom_core）の二重構造と、
/// 白→シアン→マゼンタの3色グラデーション×多層幾何学VFX（加算合成）を備える
/// </summary>
class BombWeapon : public IAmmoWeapon {
public:
    static constexpr size_t kMaxBombPool = 3;
    static constexpr size_t kMaxVoxelPool = 180;
    static constexpr size_t kMaxBillboardVfx = 128;
    static constexpr uint32_t kMaxTrailPoints = 32;
    static constexpr uint32_t kMaxRibbonVertices = 1024;

    struct TrailPoint {
        KHEngine::Vector3 position;
        float age = 0.0f;
        float maxLife = 0.28f;
    };

    struct BombSlot {
        bool isActive = false;
        KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 frameRotation = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 coreRotation = { 0.0f, 0.0f, 0.0f };
        float pulseTimer = 0.0f;
        float trailTimer = 0.0f;
        float flightDistance = 0.0f;
        float maxFlightDistance = 160.0f;
        float armingTimer = 0.0f; // 誤爆防止セーフティタイマー
        bool isExploding = false;
        float explodeTimer = 0.0f;
        float maxExplodeTime = 40.0f;
        float explodeDamageRadius = 45.0f; // ゲームプレイ上の敵・敵弾殲滅判定半径
        uint32_t hitCarriageMask = 0;      // 1回の爆発で同じボス車両へ重複ヒットしないためのビットマスク

        std::unique_ptr<KHEngine::Object3d> bombObject = nullptr;     // 外枠ケージ（bom_1.obj）
        std::unique_ptr<KHEngine::Object3d> bombCoreObject = nullptr; // 内側多面体コア（bom_core.obj）
        std::deque<TrailPoint> trailPoints;                 // 弾道リボントレイル履歴
    };

    struct BombVoxelParticle {
        bool active = false;
        std::unique_ptr<KHEngine::Object3d> obj = nullptr;
        KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 rotation = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 rotSpeed = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 scale = { 1.0f, 1.0f, 1.0f };
        float drag = 2.5f;
        float life = 0.0f;
        float maxLife = 0.6f;
        bool useThreeStageColor = true;
        KHEngine::Vector4 fixedColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    enum class VfxTexKind {
        kStarBlink = 0,
        kDigitalRing,
        kSoftFade,
        kLineGlow
    };

    struct BillboardVfxParticle {
        bool active = false;
        VfxTexKind texKind = VfxTexKind::kStarBlink;
        KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 startScale = { 1.0f, 1.0f, 1.0f };
        KHEngine::Vector3 endScale = { 1.0f, 1.0f, 1.0f };
        bool useBillboard = true;
        KHEngine::Vector3 rotEuler = { 0.0f, 0.0f, 0.0f }; // 3D空間配置用の傾き (X, Y, Z)
        float rotZ = 0.0f;
        float rotSpeed = 0.0f;
        float delay = 0.0f;
        float life = 0.0f;
        float maxLife = 0.3f;
        bool useCustomColor = false;
        KHEngine::Vector4 startColor = { 1.0f, 1.0f, 1.0f, 1.0f };
        KHEngine::Vector4 endColor = { 1.0f, 1.0f, 1.0f, 0.0f };
        float alphaScale = 1.0f;
        bool rapidShrink = false; // コア閃光用：最大輝度点灯後に急速縮小
    };

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="owner">owner</param>
    /// <param name="object3dCommon">Object3dCommonインスタンス</param>
    void Initialize(Player* owner, KHEngine::Object3dCommon* object3dCommon) override;

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    /// <param name="gameSpeed">game速度</param>
    /// <param name="enemies">enemies</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="parentCamera">parentカメラ</param>
    void Update(float gameSpeed, const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, KHEngine::Object3d* parentCamera) override;

    /// <summary>
    /// Attack処理を行う。
    /// </summary>
    /// <param name="input">入力管理インスタンス</param>
    /// <param name="bullets">bullets</param>
    /// <param name="missiles">missiles</param>
    /// <param name="enemies">enemies</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="parentCamera">parentカメラ</param>
    /// <param name="gameSpeed">game速度</param>
    void Attack(KHEngine::Input* input,
                std::list<std::unique_ptr<PlayerBullet>>& bullets,
                std::list<std::unique_ptr<PlayerMissile>>& missiles,
                const std::list<std::unique_ptr<Enemy>>& enemies,
                ArmoredTrainBoss* boss,
                KHEngine::Object3d* parentCamera,
                float gameSpeed) override;

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// UI要素の描画処理を行う。
    /// </summary>
    void DrawUI() override;

    /// <summary>
    /// 状態を初期状態へリセットする。
    /// </summary>
    void Reset() override;

    /// <summary>
    /// Depletedかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsDepleted() const override;

    /// <summary>
    /// 種別を取得する。
    /// </summary>
    /// <returns>取得した種別。</returns>
    MemoryType GetType() const override { return MemoryType::kBomb; }

    /// <summary>
    /// Remaining割合を取得する。
    /// </summary>
    /// <returns>取得したRemaining割合。</returns>
    float GetRemainingRatio() const override {
        return maxAmmo_ > 0 ? (static_cast<float>(ammo_) / static_cast<float>(maxAmmo_)) : 0.0f;
    }

    /// <summary>
    /// Ammoテキストを取得する。
    /// </summary>
    /// <returns>取得したAmmoテキスト。</returns>
    std::string GetAmmoText() const override;

    /// <summary>
    /// Ammoを取得する。
    /// </summary>
    /// <returns>取得したAmmo。</returns>
    int GetAmmo() const override { return ammo_; }

    /// <summary>
    /// 最大Ammoを取得する。
    /// </summary>
    /// <returns>取得した最大Ammo。</returns>
    int GetMaxAmmo() const override { return maxAmmo_; }

    // 現在爆発中のボムがあるか判定（敵弾消去等の判定に使用）
    bool HasActiveExplosion(KHEngine::Vector3* outPos = nullptr, float* outRadius = nullptr) const;

private:
    struct RibbonVertex {
        KHEngine::Vector4 position;
        KHEngine::Vector2 texcoord;
        KHEngine::Vector3 normal;
    };

    /// <summary>
    /// BillboardRenderersの初期化を行う。
    /// </summary>
    void InitBillboardRenderers();

    /// <summary>
    /// TrailRenderersの初期化を行う。
    /// </summary>
    void InitTrailRenderers();

    /// <summary>
    /// Voxelの生成を行う。
    /// </summary>
    /// <param name="pos">座標</param>
    /// <param name="vel">速度ベクトル</param>
    /// <param name="rotSpeed">rot速度</param>
    /// <param name="scale">スケール値</param>
    /// <param name="maxLife">maxLife</param>
    /// <param name="drag">drag</param>
    /// <param name="useThreeStage">useThreeStage</param>
    /// <param name="fixedColor">fixed色</param>
    void SpawnVoxel(const KHEngine::Vector3& pos, const KHEngine::Vector3& vel, const KHEngine::Vector3& rotSpeed, const KHEngine::Vector3& scale, float maxLife, float drag, bool useThreeStage = true, const KHEngine::Vector4& fixedColor = { 1.0f, 1.0f, 1.0f, 1.0f });

    /// <summary>
    /// BillboardVFXの生成を行う。
    /// </summary>
    /// <param name="desc">desc</param>
    void SpawnBillboardVfx(const BillboardVfxParticle& desc);

    /// <summary>
    /// Muzzleフラッシュの発動を行う。
    /// </summary>
    /// <param name="muzzlePos">muzzle位置</param>
    void TriggerMuzzleFlash(const KHEngine::Vector3& muzzlePos);

    /// <summary>
    /// ExplosionVFXの発動を行う。
    /// </summary>
    /// <param name="center">center</param>
    void TriggerExplosionVfx(const KHEngine::Vector3& center);

    /// <summary>
    /// Voxelsの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    void UpdateVoxels(float dt);

    /// <summary>
    /// BillboardVFXの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="viewMatrix">view行列</param>
    /// <param name="projectionMatrix">projection行列</param>
    /// <param name="billboardMatrix">billboard行列</param>
    void UpdateBillboardVfx(float dt, const KHEngine::Matrix4x4& viewMatrix, const KHEngine::Matrix4x4& projectionMatrix, const KHEngine::Matrix4x4& billboardMatrix);

    /// <summary>
    /// Trailsの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="viewMatrix">view行列</param>
    /// <param name="projectionMatrix">projection行列</param>
    void UpdateTrails(float dt, const KHEngine::Matrix4x4& viewMatrix, const KHEngine::Matrix4x4& projectionMatrix);

    /// <summary>
    /// EvaluateThreeStage色処理を行う。
    /// </summary>
    /// <param name="ratio">ratio</param>
    /// <param name="alphaScale">alphaスケール</param>
    /// <returns>処理結果の戻り値。</returns>
    static KHEngine::Vector4 EvaluateThreeStageColor(float ratio, float alphaScale = 1.0f);

    Player* owner_ = nullptr;
    KHEngine::Object3dCommon* object3dCommon_ = nullptr;

    int ammo_ = 3;
    int maxAmmo_ = 3;
    float cooldownTimer_ = 0.0f;

    std::vector<BombSlot> bombPool_;
    std::vector<BombVoxelParticle> voxelPool_;
    std::vector<BillboardVfxParticle> billboardPool_;

    // 加算合成ビルボードレンダラー（テクスチャ種別ごと）
    KHEngine::ParticleRenderer starBlinkRenderer_;
    KHEngine::ParticleRenderer digitalRingRenderer_;
    KHEngine::ParticleRenderer softFadeRenderer_;
    KHEngine::ParticleRenderer lineGlowRenderer_;
    uint32_t starBlinkCount_ = 0;
    uint32_t digitalRingCount_ = 0;
    uint32_t softFadeCount_ = 0;
    uint32_t lineGlowCount_ = 0;

    // 弾道リボントレイル（先端: 白〜シアン / 後端: シアン〜マゼンタ）
    KHEngine::ParticleRenderer trailHeadRenderer_;
    KHEngine::ParticleRenderer trailTailRenderer_;
    uint32_t trailHeadVertexCount_ = 0;
    uint32_t trailTailVertexCount_ = 0;
};

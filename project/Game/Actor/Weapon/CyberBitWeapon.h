#pragma once
#include "IWeapon.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <array>
#include <vector>
#include <memory>
#include <string>

class Enemy;
class ArmoredTrainBoss;

/// <summary>
/// サイバービット（ファンネル）兵器
/// 自機周囲に4基展開。スペースキー長押しで敵をマルチロックオンし、
/// キー解放でファンネル端末自体が外側へ美しい弧を描いて敵へ突翔・急襲攻撃し、自機へ帰還する
/// </summary>
class CyberBitWeapon : public ILockOnWeapon {
public:
    static const int kMaxTargets = 8;
    static const int kBitCount = 4;

    enum class BitFlightState {
        kIdleHover,    // 自機周囲で待機・追従ホバリング
        kArcOutward,   // 外側へ弧を描いて展開・加速
        kHomingAttack, // ターゲットへ向かって弧を描きながら急襲
        kReturning      // 攻撃完了後、弧を描いて自機へ帰還
    };

    /// <summary>
    /// サイバービット1機分の姿勢・飛行ステート・攻撃タイマーを保持する構造体。
    /// </summary>
    struct BitUnit;

    /// <summary>
    /// サイバービットの飛行状態を表すState基底クラス
    /// </summary>
    class IBitFlightState {
    public:
        virtual ~IBitFlightState() = default;
        virtual void Update(CyberBitWeapon& weapon, BitUnit& b, int index,
                            const KHEngine::Vector3& playerPos, const KHEngine::Vector3& homeStation,
                            ArmoredTrainBoss* boss, float gameSpeed, KHEngine::Vector3& outLookDir) = 0;
        virtual BitFlightState GetType() const = 0;
        virtual bool IsAttackFlight() const { return false; }
    };

    /// <summary>
    /// サイバービットのロックオン対象情報を保持する構造体。
    /// </summary>
    struct LockOnTarget {
        Enemy* enemy = nullptr;
        ArmoredTrainBoss* boss = nullptr;
        int carriageIndex = -1;
        float lockedTime = 0.0f;
    };

    /// <summary>
    /// サイバービット1機分の姿勢・飛行ステート・攻撃タイマーを保持する構造体。
    /// </summary>
    struct BitUnit {
        std::unique_ptr<IBitFlightState> flightState;
        BitFlightState GetStateType() const { return flightState ? flightState->GetType() : BitFlightState::kIdleHover; }
        bool IsAttackFlight() const { return flightState && flightState->IsAttackFlight(); }
        KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 prevPosition = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 lastLookDir = { 0.0f, 0.0f, 1.0f };
        float currentScale = 0.45f;

        Enemy* targetEnemy = nullptr;
        ArmoredTrainBoss* targetBoss = nullptr;
        int targetCarriageIndex = -1;

        float flightTimer = 0.0f;
        bool hasHitTarget = false;

        // 各パーツの自転角度
        float coreRotY = 0.0f;
        float coreRotSpeed = 0.06f;
        float ring1RotZ = 0.0f;
        float ring1RotSpeed = 0.09f;
        float ring2RotZ = 0.0f;
        float ring2RotSpeed = -0.07f; // 逆回転

        // 4パーツ構成の3Dモデルオブジェクト
        std::unique_ptr<KHEngine::Object3d> bodyObject = nullptr;
        std::unique_ptr<KHEngine::Object3d> coreObject = nullptr;
        std::unique_ptr<KHEngine::Object3d> ring1Object = nullptr;
        std::unique_ptr<KHEngine::Object3d> ring2Object = nullptr;
    };

    void Initialize(Player* owner, KHEngine::Object3dCommon* object3dCommon) override;
    void Update(float gameSpeed, const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, KHEngine::Object3d* parentCamera) override;
    void Attack(KHEngine::Input* input,
                std::list<std::unique_ptr<PlayerBullet>>& bullets,
                std::list<std::unique_ptr<PlayerMissile>>& missiles,
                const std::list<std::unique_ptr<Enemy>>& enemies,
                ArmoredTrainBoss* boss,
                KHEngine::Object3d* parentCamera,
                float gameSpeed) override;
    void Draw() override;
    void DrawUI() override;
    void Reset() override;
    bool IsDepleted() const override;
    MemoryType GetType() const override { return MemoryType::kCyberBit; }
    float GetRemainingRatio() const override {
        return maxAmmo_ > 0 ? (static_cast<float>(ammo_) / static_cast<float>(maxAmmo_)) : 0.0f;
    }
    std::string GetAmmoText() const override;

    int GetAmmo() const override { return ammo_; }
    int GetMaxAmmo() const override { return maxAmmo_; }

    std::vector<LockOnTargetHUD> GetLockOnTargets() const override;

    /// <summary>
    /// 全サイバービット（ファンネル）の現在ワールド座標と攻撃飛翔中フラグを取得（ベイパーライン描画用）
    /// </summary>
    std::vector<KHEngine::Vector3> GetBitPositions() const;
    void GetBitTrailStates(std::vector<KHEngine::Vector3>& outPositions, std::vector<uint8_t>& outIsAttacking) const;

private:
    class IdleHoverBitState;
    class ArcOutwardBitState;
    class HomingAttackBitState;
    class ReturningBitState;

    Player* owner_ = nullptr;
    KHEngine::Object3dCommon* object3dCommon_ = nullptr;

    int ammo_ = 12;            // 残弾数
    int maxAmmo_ = 12;         // 最大弾数
    int maxSimultaneous_ = 4;  // 同時ロックオン可能数（4基のファンネル）

    std::array<BitUnit, kBitCount> bits_;
    std::array<std::unique_ptr<KHEngine::Object3d>, kMaxTargets> lockOnReticles_;
    std::vector<LockOnTarget> multiLockedEnemies_;

    float reloadTimer_ = 0.0f;
    float reloadTime_ = 30.0f;          // 斉射後のリロード待機時間
    float lockOnAnimTimer_ = 0.0f;
    float lockOnDelayTimer_ = 0.0f;
    float lockOnCompleteTime_ = 12.0f;  // ロックオン完了時間
    float lockOnInterval_ = 10.0f;      // 次の敵をロックするまでの間隔
    float lockOnMaxDistance_ = 350.0f;  // 最大射程 (m)
    float hoverAnimTimer_ = 0.0f;
    float normalShotTimer_ = 0.0f;      // 単押し通常弾タイマー
    bool spaceKeyWasPressed_ = false;   // 前フレームのキー押下状態
};

#pragma once
#include "IWeapon.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>
#include <vector>

class Enemy;
class ArmoredTrainBoss;

/// <summary>
/// ファンネル兵器（オールレンジ・サイバービット / 4基展開）
/// 自機周囲に4基展開し、敵を索敵すると敵へ飛翔・包囲してビームを連射後に帰還する
/// </summary>
class FunnelWeapon : public IWeapon {
public:
    enum class BitState {
        kIdleHover, // 自機周囲で待機・追従
        kApproach,   // 敵へ向かって高速飛翔
        kAttacking,  // 敵の周囲で射撃攻撃
        kReturning   // 自機へ帰還
    };

    struct FunnelBit {
        BitState state = BitState::kIdleHover;
        KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 velocity = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 rotation = { 0.0f, 0.0f, 0.0f };

        // 各パーツの回転角度（バラバラに自転）
        float coreRotY = 0.0f;
        float coreRotSpeed = 0.06f;
        float ring1RotZ = 0.0f;
        float ring1RotSpeed = 0.09f;
        float ring2RotZ = 0.0f;
        float ring2RotSpeed = -0.07f; // 逆回転

        // 目標位置（敵包囲位置または自機追従位置）
        KHEngine::Vector3 targetStationPos = { 0.0f, 0.0f, 0.0f };

        // 攻撃シーケンス用
        int shotsFired = 0;
        int maxShots = 3;         // 敵1体につき各端末が3発射撃
        float shotTimer = 0.0f;
        float shotInterval = 18.0f; // 射撃間隔（フレーム）

        // 4パーツの3Dモデルオブジェクト
        std::unique_ptr<KHEngine::Object3d> bodyObject = nullptr;
        std::unique_ptr<KHEngine::Object3d> coreObject = nullptr;
        std::unique_ptr<KHEngine::Object3d> ring1Object = nullptr;
        std::unique_ptr<KHEngine::Object3d> ring2Object = nullptr;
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
    bool IsDepleted() const override { return remainingTime_ <= 0.0f; }

    /// <summary>
    /// 種別を取得する。
    /// </summary>
    /// <returns>取得した種別。</returns>
    MemoryType GetType() const override { return MemoryType::kFunnel; }

    /// <summary>
    /// Remaining割合を取得する。
    /// </summary>
    /// <returns>取得したRemaining割合。</returns>
    float GetRemainingRatio() const override {
        return maxTime_ > 0.0f ? std::clamp(remainingTime_ / maxTime_, 0.0f, 1.0f) : 0.0f;
    }

    /// <summary>
    /// Ammoテキストを取得する。
    /// </summary>
    /// <returns>取得したAmmoテキスト。</returns>
    std::string GetAmmoText() const override;

    /// <summary>
    /// 全ファンネルの現在ワールド座標を取得（ベイパーライン描画用）
    /// </summary>
    std::vector<KHEngine::Vector3> GetFunnelPositions() const;

    /// <summary>
    /// ファンネルTrailStatesを取得する。
    /// </summary>
    /// <param name="outPositions">outPositions</param>
    /// <param name="outIsAttacking">out判定Attacking</param>
    void GetFunnelTrailStates(std::vector<KHEngine::Vector3>& outPositions, std::vector<uint8_t>& outIsAttacking) const;

private:
    Player* owner_ = nullptr;
    KHEngine::Object3dCommon* object3dCommon_ = nullptr;

    float remainingTime_ = 900.0f; // 15秒 (60FPS換算)
    float maxTime_ = 900.0f;
    float playerAttackTimer_ = 0.0f;
    float hoverAnimTimer_ = 0.0f;

    static constexpr size_t kFunnelCount = 4;
    std::vector<FunnelBit> funnels_;

    // 現在攻撃中のターゲット敵情報
    const Enemy* lockedEnemy_ = nullptr;
    int lockedBossCarriage_ = -1;
    KHEngine::Vector3 lockedTargetPos_ = { 0.0f, 0.0f, 0.0f };
    bool hasTarget_ = false;

    // ファンネルからの弾発射バッファ
    std::vector<KHEngine::Vector3> pendingBulletMuzzles_;
    std::vector<KHEngine::Vector3> pendingBulletDirs_;

    // 索敵ヘルパー
    bool FindBestTarget(const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, const KHEngine::Vector3& playerPos, KHEngine::Vector3& outTargetPos, const Enemy*& outEnemy, int& outCarriage);
};

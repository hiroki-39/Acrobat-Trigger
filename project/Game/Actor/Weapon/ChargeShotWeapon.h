#pragma once
#include "IWeapon.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>

/// <summary>
/// チャージショット兵器（高威力貫通スナイパー弾）
/// スペースキー長押しでエネルギーを収束し、離すと高威力の貫通ビームを放つ
/// </summary>
class ChargeShotWeapon : public IWeapon {
public:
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
    bool IsDepleted() const override { return ammo_ <= 0; }

    /// <summary>
    /// 種別を取得する。
    /// </summary>
    /// <returns>取得した種別。</returns>
    MemoryType GetType() const override { return MemoryType::kChargeShot; }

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

private:
    Player* owner_ = nullptr;
    KHEngine::Object3dCommon* object3dCommon_ = nullptr;

    int ammo_ = 6;
    int maxAmmo_ = 6;

    float chargeTimer_ = 0.0f;
    float maxChargeTime_ = 48.0f; // 約0.8秒でフルチャージ完了（心地よいリズム）
    bool isCharging_ = false;
    bool hasPlayedMaxChargeSE_ = false;

    // チャージエフェクト用オブジェクト
    std::unique_ptr<KHEngine::Object3d> chargeCoreObject_ = nullptr;  // 機首の白熱コア
    std::unique_ptr<KHEngine::Object3d> chargeAuraObject_ = nullptr;  // 外周のエネルギーオーラ
    float coreAnimTimer_ = 0.0f;
};

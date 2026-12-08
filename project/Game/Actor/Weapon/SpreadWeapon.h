#pragma once
#include "IWeapon.h"
#include <memory>
#include <vector>

/// <summary>
/// 拡散弾兵器（スプレッドショット / 5-Wayマルチスプレッド）
/// 扇状に5発の高速プラズマ弾を同時発射し、敵編隊の一掃や至近距離での大ダメージを狙う
/// </summary>
class SpreadWeapon : public IAmmoWeapon {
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
    MemoryType GetType() const override { return MemoryType::kSpread; }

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

private:
    Player* owner_ = nullptr;
    KHEngine::Object3dCommon* object3dCommon_ = nullptr;

    int ammo_ = 10;
    int maxAmmo_ = 10;
    float attackTimer_ = 0.0f;
    float attackInterval_ = 14.0f;
    float bulletSpeed_ = 6.0f;
};

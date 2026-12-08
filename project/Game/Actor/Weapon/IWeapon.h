#pragma once
#include "MemoryType.h"
#include "KHEngine/Math/Vector3.h"
#include <list>
#include <vector>
#include <memory>
#include <string>

class Player;
class Enemy;
class ArmoredTrainBoss;
class PlayerBullet;
class PlayerMissile;
namespace KHEngine { class Input; }
namespace KHEngine { class Object3dCommon; }
namespace KHEngine { class Object3d; }
class CyberVfxSystem;

/// <summary>
/// 2D HUD描画用ロックオンターゲット情報
/// </summary>
struct LockOnTargetHUD {
    KHEngine::Vector3 targetPos = { 0.0f, 0.0f, 0.0f };
    float lockedTime = 0.0f;
    float completeTime = 12.0f;
    bool isCompleted = false;
    int lockIndex = 0;
};

/// <summary>
/// 武器の基底インターフェース（Strategyパターン）
/// 各武器の攻撃ロジック、残弾/エネルギー管理、描画演出をポリモーフィズムでカプセル化し、
/// WeaponManager・Player側が具象武器クラスに依存せず統一的に扱えるようにする。
/// </summary>
class IWeapon {
public:
    /// <summary>
    /// IWeaponのデストラクタ。
    /// </summary>
    virtual ~IWeapon() = default;

    /// <summary>
    /// 初期化
    /// </summary>
    virtual void Initialize(Player* owner, KHEngine::Object3dCommon* object3dCommon) = 0;

    /// <summary>
    /// 毎フレームの更新処理
    /// </summary>
    virtual void Update(float gameSpeed, const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, KHEngine::Object3d* parentCamera) = 0;

    /// <summary>
    /// 入力処理および攻撃処理
    /// </summary>
    virtual void Attack(KHEngine::Input* input,
                        std::list<std::unique_ptr<PlayerBullet>>& bullets,
                        std::list<std::unique_ptr<PlayerMissile>>& missiles,
                        const std::list<std::unique_ptr<Enemy>>& enemies,
                        ArmoredTrainBoss* boss,
                        KHEngine::Object3d* parentCamera,
                        float gameSpeed) = 0;

    /// <summary>
    /// 3Dオブジェクト描画（追加パーツ・浮遊ビット・照準等）
    /// </summary>
    virtual void Draw() = 0;

    /// <summary>
    /// 2D UI描画（残弾数・ゲージ等）
    /// </summary>
    virtual void DrawUI() = 0;

    /// <summary>
    /// 武器を装備した時の初期化・リセット（残弾数回復等）
    /// </summary>
    virtual void Reset() = 0;

    /// <summary>
    /// 弾切れまたは時間切れ判定
    /// </summary>
    virtual bool IsDepleted() const = 0;

    /// <summary>
    /// 武器タイプ取得
    /// </summary>
    virtual MemoryType GetType() const = 0;

    /// <summary>
    /// 残量割合取得（0.0f〜1.0f、UIゲージ用）
    /// </summary>
    virtual float GetRemainingRatio() const { return 1.0f; }

    /// <summary>
    /// 残弾テキスト取得（UI表示用）
    /// </summary>
    virtual std::string GetAmmoText() const { return ""; }

    /// <summary>
    /// 共通サイバーVFXシステムを設定
    /// </summary>
    void SetVfxSystem(CyberVfxSystem* vfxSystem) { vfxSystem_ = vfxSystem; }

protected:
    /// <summary>
    /// VFXSystemを取得する。
    /// </summary>
    /// <returns>取得したVFXSystem。</returns>
    CyberVfxSystem* GetVfxSystem() const { return vfxSystem_; }

private:
    CyberVfxSystem* vfxSystem_ = nullptr;
};

/// <summary>
/// 弾数制限を持つ武器の中間基底クラス（飛べない鳥にFly()を押し付けないための2段階継承）
/// </summary>
class IAmmoWeapon : public IWeapon {
public:
    /// <summary>
    /// Ammoを取得する。
    /// </summary>
    /// <returns>取得したAmmo。</returns>
    virtual int GetAmmo() const = 0;

    /// <summary>
    /// 最大Ammoを取得する。
    /// </summary>
    /// <returns>取得した最大Ammo。</returns>
    virtual int GetMaxAmmo() const = 0;
};

/// <summary>
/// マルチロックオン機能を持つ弾数制武器の中間基底クラス
/// </summary>
class ILockOnWeapon : public IAmmoWeapon {
public:
    /// <summary>
    /// ロックイベント処理Targetsを取得する。
    /// </summary>
    /// <returns>取得したロックイベント処理Targets。</returns>
    virtual std::vector<LockOnTargetHUD> GetLockOnTargets() const = 0;
};

#pragma once
#include "IWeapon.h"
#include "MemoryType.h"
#include "Game/System/CyberVfxSystem.h"
#include "KHEngine/Math/Vector3.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

class Player;
namespace KHEngine { class Input; }

/// <summary>
/// 武器パージ（通常弾への復帰）が発生した理由
/// </summary>
enum class WeaponPurgeReason {
    kNone = 0,
    kManualPurge, // Rキー / パッドX・Yによる手動破棄
    kDepleted,    // 弾切れ／時間切れによる自動復帰
    kSilentReset  // リトライ・処刑モード・翼破損など演出を出さない強制リセット
};

/// <summary>
/// 武器パージ演出発火用イベント
/// </summary>
struct WeaponPurgeEvent {
    MemoryType previousType = MemoryType::kNone;
    WeaponPurgeReason reason = WeaponPurgeReason::kNone;
};

/// <summary>
/// 武器管理システム（メモリシステム）
/// プレイヤーの単一武器スロットを管理し、メモリ取得による変化、
/// 弾切れ・時間切れ・Rキーによるパージ（通常弾への復帰）を制御する
/// </summary>
class WeaponManager {
public:
    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="owner">owner</param>
    /// <param name="object3dCommon">Object3dCommonインスタンス</param>
    void Initialize(Player* owner, KHEngine::Object3dCommon* object3dCommon);
    
    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    /// <param name="gameSpeed">game速度</param>
    /// <param name="enemies">enemies</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="parentCamera">parentカメラ</param>
    void Update(float gameSpeed, const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, KHEngine::Object3d* parentCamera);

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
                float gameSpeed);

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Draw();

    /// <summary>
    /// UI要素の描画処理を行う。
    /// </summary>
    void DrawUI();

    /// <summary>
    /// VFXのクリアを行う。
    /// </summary>
    void ClearVfx() { cyberVfx_.Clear(); }

    /// <summary>
    /// メモリを拾った時に通常弾を変化（上書き装備）
    /// </summary>
    bool EquipWeapon(MemoryType type);

    /// <summary>
    /// メモリの装備を行う。
    /// </summary>
    /// <param name="type">type</param>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool EquipMemory(MemoryType type) { return EquipWeapon(type); }

    /// <summary>
    /// メモリをパージ（廃棄）して通常弾に戻す（Rキーまたは弾切れ時）
    /// </summary>
    void PurgeMemory(WeaponPurgeReason reason = WeaponPurgeReason::kSilentReset);

    /// <summary>
    /// 保留中の武器パージ演出イベントを取り出してクリアする
    /// </summary>
    std::vector<WeaponPurgeEvent> ConsumePurgeEvents() {
        std::vector<WeaponPurgeEvent> events = std::move(pendingPurgeEvents_);
        pendingPurgeEvents_.clear();
        return events;
    }

    /// <summary>
    /// 現在種別を取得する。
    /// </summary>
    /// <returns>取得した現在種別。</returns>
    MemoryType GetCurrentType() const { return currentType_; }

    /// <summary>
    /// 現在武器を取得する。
    /// </summary>
    /// <returns>取得した現在武器。</returns>
    IWeapon* GetCurrentWeapon() const { return currentWeapon_; }

    /// <summary>
    /// 有効状態ボムExplosionを保持しているかを判定する。
    /// </summary>
    /// <param name="outPos">out位置</param>
    /// <param name="outRadius">out半径</param>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool HasActiveBombExplosion(KHEngine::Vector3* outPos = nullptr, float* outRadius = nullptr) const;

    /// <summary>
    /// ファンネルPositionsを取得する。
    /// </summary>
    /// <returns>取得したファンネルPositions。</returns>
    std::vector<KHEngine::Vector3> GetFunnelPositions() const;

    /// <summary>
    /// ファンネルTrailStatesを取得する。
    /// </summary>
    /// <param name="outPositions">outPositions</param>
    /// <param name="outIsAttacking">out判定Attacking</param>
    void GetFunnelTrailStates(std::vector<KHEngine::Vector3>& outPositions, std::vector<uint8_t>& outIsAttacking) const;

    /// <summary>
    /// Remaining割合を取得する。
    /// </summary>
    /// <returns>取得したRemaining割合。</returns>
    float GetRemainingRatio() const;

    /// <summary>
    /// Ammoテキストを取得する。
    /// </summary>
    /// <returns>取得したAmmoテキスト。</returns>
    std::string GetAmmoText() const;

    /// <summary>
    /// 現在の武器から残弾数を取得（IAmmoWeapon を実装している場合のみ有効）
    /// dynamic_cast により「弾数を持たない武器（通常弾・時間制ファンネル）」を安全に区別する
    /// </summary>
    int GetAmmo() const {
        if (const auto* ammoWeapon = dynamic_cast<const IAmmoWeapon*>(currentWeapon_)) {
            return ammoWeapon->GetAmmo();
        }
        return 0;
    }

    /// <summary>
    /// 現在の武器から最大弾数を取得（IAmmoWeapon を実装している場合のみ有効）
    /// </summary>
    int GetMaxAmmo() const {
        if (const auto* ammoWeapon = dynamic_cast<const IAmmoWeapon*>(currentWeapon_)) {
            return ammoWeapon->GetMaxAmmo();
        }
        return 0;
    }

    /// <summary>
    /// 現在の武器からマルチロックオン情報を取得（ILockOnWeapon を実装している場合のみ有効）
    /// </summary>
    std::vector<LockOnTargetHUD> GetLockOnTargets() const {
        if (const auto* lockOnWeapon = dynamic_cast<const ILockOnWeapon*>(currentWeapon_)) {
            return lockOnWeapon->GetLockOnTargets();
        }
        return {};
    }

private:
    Player* owner_ = nullptr;
    KHEngine::Object3dCommon* object3dCommon_ = nullptr;
    KHEngine::Input* input_ = nullptr;

    MemoryType currentType_ = MemoryType::kNone;
    IWeapon* currentWeapon_ = nullptr;

    std::map<MemoryType, std::unique_ptr<IWeapon>> weapons_;
    std::vector<WeaponPurgeEvent> pendingPurgeEvents_;
    CyberVfxSystem cyberVfx_;
};

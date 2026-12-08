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
    void Initialize(Player* owner, KHEngine::Object3dCommon* object3dCommon);
    
    void Update(float gameSpeed, const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, KHEngine::Object3d* parentCamera);

    void Attack(KHEngine::Input* input,
                std::list<std::unique_ptr<PlayerBullet>>& bullets,
                std::list<std::unique_ptr<PlayerMissile>>& missiles,
                const std::list<std::unique_ptr<Enemy>>& enemies,
                ArmoredTrainBoss* boss,
                KHEngine::Object3d* parentCamera,
                float gameSpeed);

    void Draw();
    void DrawUI();
    void ClearVfx() { cyberVfx_.Clear(); }

    /// <summary>
    /// メモリを拾った時に通常弾を変化（上書き装備）
    /// </summary>
    bool EquipWeapon(MemoryType type);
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

    MemoryType GetCurrentType() const { return currentType_; }
    IWeapon* GetCurrentWeapon() const { return currentWeapon_; }

    bool HasActiveBombExplosion(KHEngine::Vector3* outPos = nullptr, float* outRadius = nullptr) const;
    std::vector<KHEngine::Vector3> GetFunnelPositions() const;
    void GetFunnelTrailStates(std::vector<KHEngine::Vector3>& outPositions, std::vector<uint8_t>& outIsAttacking) const;

    float GetRemainingRatio() const;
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

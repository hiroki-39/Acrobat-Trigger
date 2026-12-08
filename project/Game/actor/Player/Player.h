#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Input/Input.h"
#include "Game/Actor/Bullet/PlayerBullet.h"
#include "Game/Actor/Bullet/PlayerMissile.h"
#include "Game/Actor/Weapon/WeaponManager.h"
#include "Game/System/WeaponPurgeVfx.h"
#include <memory>
#include <list>
#include <vector>
#include <array>

class Enemy;
class ArmoredTrainBoss;
namespace KHEngine { class ParticleEmitter; }

/// <summary>
/// プレイヤー自機の移動・照準・武器切替・被弾・演出を統括管理するクラス。
/// </summary>
class Player {
    friend class PlayerSettings;
    friend class PlayerVisualController;
    friend class PlayerModularParts;
public:
    enum class WeaponType {
        kNormal,
        kMissile
    };

    /// <summary>
    /// 自機の部位識別子（部位別OBB判定・翼破損・将来の武器パーツ換装で共通利用）
    /// </summary>
    enum class PlayerPart {
        kBody = 0,
        kLeftWing,
        kRightWing
    };

    /// <summary>
    /// 翼の破損状態（2段階：正常 → 1回ヒットで損傷警告 → 2回ヒットで破損）
    /// </summary>
    enum class WingState {
        kIntact = 0,
        kDamaged,
        kBroken
    };

    /// <summary>
    /// 部位別のワールド空間OBB情報
    /// </summary>
    struct PartOBB {
        PlayerPart part = PlayerPart::kBody;
        KHEngine::OBB obb{};
    };

    /// <summary>
    /// 翼破損時の間欠サイバー・ショート放電パラメータ（ImGui＆JSON保存対応）
    /// </summary>
    struct WingBreakVfxParams {
        float shortIntervalMin = 0.65f;  // 次のショートまでの最小休止時間 (秒)
        float shortIntervalMax = 1.85f;  // 次のショートまでの最大休止時間 (秒)
        float doubleShortChance = 0.45f; // 「バチバチッ」と連発ショートする確率 (0.0〜1.0)
        int sparkCount = 6;              // 1回のショートで走る放電アークの本数
        float sparkLength = 0.90f;       // 放電アークの長さ倍率
        float sparkLife = 0.11f;         // 放電アークが一瞬閃く寿命 (秒)
        int emitCount = 5;               // 1回のショートで弾ける極小デジタル火花片の数
        float scaleMin = 0.05f;          // 火花片の最小サイズ
        float scaleMax = 0.11f;          // 火花片の最大サイズ
        float lifeMin = 0.09f;           // 火花片の最小寿命 (秒)
        float lifeMax = 0.20f;           // 火花片の最大寿命 (秒)
        float backSpeed = 1.2f;          // 後方流れ速度
        float spreadSpeed = 3.0f;        // 弾ける拡散速度
        float drag = 4.2f;               // 急減速（断面付近でパチッと消える）
        float playerFollowRate = 0.96f;  // 自機移動への追従率 (0.0〜1.0)
        float spawnOffsetX = 0.25f;      // 翼根元→断面方向の発生基準オフセット
        float spawnAreaWidth = 0.70f;    // 断面周辺の発生幅
        float spawnAreaDepth = 0.90f;    // 断面周辺の発生奥行
        float spawnAreaHeight = 0.30f;   // 断面周辺の発生高さ
    };

    /// <summary>
    /// 翼の損傷・破損に伴う三角プリズムVFX発生リクエスト
    /// </summary>
    struct WingVfxEvent {
        KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 rightAxis = { 1.0f, 0.0f, 0.0f };
        KHEngine::Vector3 forwardAxis = { 0.0f, 0.0f, 1.0f };
        float wingSign = 1.0f;     // -1.0f: 左翼, +1.0f: 右翼
        bool isBroken = false;     // true: 翼破損バースト / false: 損傷ヒット
        bool isContinuous = false; // true: 欠損部の継続的な濃密プリズム放出
        WingBreakVfxParams params{};
    };

    /// <summary>
    /// メモリー取得時の武装換装（白熱→パーティクル包み込み移動→モデル切替）VFXイベント
    /// </summary>
    struct WeaponTransformVfxEvent {
        KHEngine::Vector3 bodyWeaponPos = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 leftTipPos = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 rightTipPos = { 0.0f, 0.0f, 0.0f };
        KHEngine::Vector3 rightAxis = { 1.0f, 0.0f, 0.0f };
        KHEngine::Vector3 upAxis = { 0.0f, 1.0f, 0.0f };
        KHEngine::Vector3 forwardAxis = { 0.0f, 0.0f, 1.0f };
        KHEngine::Vector4 targetColor = { 1.0f, 1.0f, 1.0f, 1.0f };
        float progress = 0.0f;
        bool isSwitchBurst = false; // true: モデル差し替え瞬間の収束バースト
        bool isRevert = false;      // true: 変身解除（手前→奥の逆スキャン）
        bool isDepleted = false;    // true: 弾切れによる解除（ショート火花混在）
    };

    
    
    
    void Initialize(KHEngine::Object3dCommon* object3dCommon, uint32_t skyboxTexIndex);

    void LoadSettings(const std::string& filepath);
    void SaveSettings(const std::string& filepath);
    void DrawUI();
    void DrawImGuiContent();

    bool IsGodMode() const { return isGodMode_; }
    bool HasActiveBombExplosion(KHEngine::Vector3* outPos = nullptr, float* outRadius = nullptr) const {
        return weaponManager_.HasActiveBombExplosion(outPos, outRadius);
    }
    void SetGodMode(bool god) { isGodMode_ = god; }

    
    
    
    bool IsRolling() const { return isRolling_; }
    float GetRollTimer() const { return rollTimer_; }
    float GetRollMaxTime() const { return rollMaxTime_; }
    bool IsTilting90() const { return isTiltingLeft_ || isTiltingRight_; }
    
    /// <summary>
    /// カットシーン演出用オーバーライド設定
    /// </summary>
    void SetCutsceneOverride(bool active, const KHEngine::Vector3& localPos = { 0.0f, 0.0f, 0.0f }, const KHEngine::Vector3& localRot = { 0.0f, 0.0f, 0.0f }) {
        isCutsceneActive_ = active;
        isCutsceneUseQuat_ = false;
        cutscenePos_ = localPos;
        cutsceneRot_ = localRot;
        if (active) {
            logicalPosition_ = localPos;
            baseRotation_ = localRot;
            invincibilityTimer_ = 0.0f;
        } else {
            // カットシーン終了・スキップ時：位置・基本姿勢・動的姿勢変数を水平巡航状態へリセット
            logicalPosition_ = { 0.0f, 0.0f, 0.0f };
            baseRotation_ = { 0.0f, 0.0f, 0.0f };
            cutsceneQuat_ = KHEngine::Quaternion::Identity();
            currentPitch_ = 0.0f;
            currentYaw_ = 0.0f;
            currentBank_ = 0.0f;
            velocity_ = { 0.0f, 0.0f };
            reticlePosition_ = { 0.0f, 0.0f, dynamicReticleDistance_ };
            Update3DObjectOnly();
        }
    }
    /// <summary>
    /// クォータニオンによるカットシーン演出用オーバーライド設定
    /// </summary>
    void SetCutsceneOverrideQuaternion(bool active, const KHEngine::Vector3& localPos, const KHEngine::Quaternion& localRotQuat) {
        isCutsceneActive_ = active;
        isCutsceneUseQuat_ = active;
        cutscenePos_ = localPos;
        cutsceneQuat_ = localRotQuat.Normalized();
        if (active) {
            logicalPosition_ = localPos;
            invincibilityTimer_ = 0.0f;
        } else {
            logicalPosition_ = { 0.0f, 0.0f, 0.0f };
            baseRotation_ = { 0.0f, 0.0f, 0.0f };
            cutsceneQuat_ = KHEngine::Quaternion::Identity();
            currentPitch_ = 0.0f;
            currentYaw_ = 0.0f;
            currentBank_ = 0.0f;
            velocity_ = { 0.0f, 0.0f };
            reticlePosition_ = { 0.0f, 0.0f, dynamicReticleDistance_ };
            Update3DObjectOnly();
        }
    }
    bool IsCutsceneActive() const { return isCutsceneActive_; }
    bool IsCutsceneUsingQuaternion() const { return isCutsceneUseQuat_; }
    const KHEngine::Quaternion& GetCutsceneQuaternion() const { return cutsceneQuat_; }

    /// <summary>
    /// デモプレイ用の自動操縦入力オーバーライド設定
    /// </summary>
    void SetDemoInputOverride(bool active, float moveX = 0.0f, float moveY = 0.0f, bool triggerRoll = false, float rollDir = 1.0f) {
        isDemoInputActive_ = active;
        demoInputX_ = moveX;
        demoInputY_ = moveY;
        if (active && triggerRoll) {
            demoRollTrigger_ = true;
            demoRollDir_ = (rollDir >= 0.0f) ? 1.0f : -1.0f;
        } else if (!active) {
            demoRollTrigger_ = false;
        }
    }

    void ResetPosture() {
        baseRotation_ = { 0.0f, 0.0f, 0.0f };
        currentPitch_ = 0.0f;
        currentYaw_ = 0.0f;
        currentBank_ = 0.0f;
        currentLocalTurnPitch_ = 0.0f;
        finalBank_ = 0.0f;
        currentQuat_ = KHEngine::Quaternion::Identity();
        velocity_ = { 0.0f, 0.0f };
        leftShoulderDoubleTapTimer_ = 0.0f;
        rightShoulderDoubleTapTimer_ = 0.0f;
        isTiltingLeft_ = false;
        isTiltingRight_ = false;
        reticlePosition_ = { logicalPosition_.x, logicalPosition_.y, logicalPosition_.z + dynamicReticleDistance_ };
        Update3DObjectOnly();
    }

    void Update(std::list<std::unique_ptr<PlayerBullet>>& bullets, std::list<std::unique_ptr<PlayerMissile>>& missiles, const std::list<std::unique_ptr<Enemy>>& enemies, KHEngine::Object3d* parentCamera = nullptr, float gameSpeed = 1.0f, ArmoredTrainBoss* boss = nullptr);

    void Draw();

    void DrawCollider();
    
    KHEngine::Object3d* GetColliderObject() const { return colliderObject_.get(); }

    void Update3DObjectOnly() {
        if (isCutsceneActive_) {
            logicalPosition_ = cutscenePos_;
            baseRotation_ = cutsceneRot_;
        }
        if (object_) {
            object_->SetScale(playerScale_);
            if (isCutsceneUseQuat_) {
                KHEngine::Quaternion finalQuat = KHEngine::Quaternion::Multiply(cutsceneQuat_, KHEngine::Quaternion::FromEuler(modelRotOffset_));
                object_->SetRotationQuaternion(finalQuat);
            } else {
                KHEngine::Quaternion finalQuat = KHEngine::Quaternion::FromEuler(KHEngine::Vector3(
                    baseRotation_.x + modelRotOffset_.x,
                    baseRotation_.y + modelRotOffset_.y,
                    baseRotation_.z + modelRotOffset_.z
                ));
                object_->SetRotationQuaternion(finalQuat);
            }
            object_->SetTranslate(KHEngine::Vector3(
                logicalPosition_.x + modelPosOffset_.x, 
                logicalPosition_.y + modelPosOffset_.y, 
                logicalPosition_.z + modelPosOffset_.z
            ));
            object_->Update();
            
            if (colliderObject_) {
                colliderObject_->SetTranslate(object_->GetTranslate());
                colliderObject_->SetRotationQuaternion(object_->GetRotationQuaternion());
                colliderObject_->Update();
            }
            UpdateModularWingObjectsAndColliders(0.0f);
            for (int i = 0; i < 4; ++i) { 
                if (mountedMissiles_[i]) mountedMissiles_[i]->Update();
                if (lockOnReticles_[i]) lockOnReticles_[i]->Update();
            }
        }
        if (accessory_) accessory_->Update();
        if (reticle_) reticle_->Update();
        if (frontReticle_) frontReticle_->Update();
        UpdateGroundMarker();
        UpdateVerniers(1.0f);
    }

    
    const KHEngine::Vector3& GetTranslate() const { return logicalPosition_; }
    const KHEngine::Vector3& GetPreviousTranslate() const { return prevLogicalPosition_; }
    const KHEngine::Vector3& GetColliderSize() const { return colliderSize_; }
    void SetTranslate(const KHEngine::Vector3& translate) { logicalPosition_ = translate; }
    void SetRotation(const KHEngine::Vector3& rotation) { baseRotation_ = rotation; }
    KHEngine::Object3d* GetObject3d() const { return object_.get(); }
    KHEngine::Object3d* GetReticle() const { return reticle_.get(); }
    KHEngine::Object3d* GetFrontReticle() const { return frontReticle_.get(); }
    KHEngine::Object3d* GetGroundMarkerObject() const { return groundMarkerObject_.get(); }
    KHEngine::Object3d* GetVernierLeft() const { return vernierLeft_.get(); }
    KHEngine::Object3d* GetVernierRight() const { return vernierRight_.get(); }
    
    
    void SetReticleColor(const KHEngine::Vector4& color);
    const KHEngine::Vector4& GetReticleColor() const { return reticleColor_; }
    KHEngine::Vector3 GetReticleWorldPosition() const;
    KHEngine::Vector3 GetFrontReticleWorldPosition() const;
    bool IsTargetInReticle() const { return isTargetInReticle_; }
    const KHEngine::Vector3& GetReticleHoverTargetPos() const { return reticleHoverTargetPos_; }
    Enemy* GetReticleHoverEnemy() const { return reticleHoverEnemy_; }
    bool IsDoubleShot() const { return isDoubleShot_; }
    float GetBulletSpeed() const { return bulletSpeed_; }

    WeaponManager* GetWeaponManager() { return &weaponManager_; }
    const WeaponManager* GetWeaponManager() const { return &weaponManager_; }
    void EquipMemory(MemoryType type);
    void PurgeMemory();
    MemoryType GetEquippedMemoryType() const { return weaponManager_.GetCurrentType(); }
    MemoryType GetPendingMemoryType() const { return pendingMemoryType_; }
    bool HasPendingMemory() const { return pendingMemoryType_ != MemoryType::kNone; }
    int GetWeaponAmmo() const { return weaponManager_.GetAmmo(); }
    int GetWeaponMaxAmmo() const { return weaponManager_.GetMaxAmmo(); }
    std::vector<LockOnTargetHUD> GetLockOnTargets() const { return weaponManager_.GetLockOnTargets(); }
    bool IsLockOn() const { return isLockOn_; }
    const KHEngine::Vector3& GetLockOnTargetPos() const { return lockOnTargetPos_; }
    Enemy* GetLockOnTargetEnemy() const { return lockOnTargetEnemy_; }

    void SetLockOn(bool isLockOn, const KHEngine::Vector3& targetPos = { 0, 0, 0 }, Enemy* targetEnemy = nullptr) {
        isLockOn_ = isLockOn;
        lockOnTargetPos_ = targetPos;
        lockOnTargetEnemy_ = targetEnemy;
    }

    // ロックオン弾（ミサイル）パラメータアクセサ
    float GetLockOnCompleteTime() const { return lockOnCompleteTime_; }
    void SetLockOnCompleteTime(float time) { lockOnCompleteTime_ = time; }
    float GetLockOnInterval() const { return lockOnInterval_; }
    void SetLockOnInterval(float interval) { lockOnInterval_ = interval; }
    float GetMissileReloadTime() const { return missileReloadTime_; }
    void SetMissileReloadTime(float time) { missileReloadTime_ = time; }
    float GetLockOnMaxDistance() const { return lockOnMaxDistance_; }
    void SetLockOnMaxDistance(float dist) { lockOnMaxDistance_ = dist; }

    void SetColor(const KHEngine::Vector4& color);
    void SetSelectLightings(int32_t mode);

    bool IsBoosting() const { return isBoosting_ || isCutsceneBoosting_; }
    void SetCutsceneBoosting(bool boosting) { isCutsceneBoosting_ = boosting; }
    bool IsCutsceneBoosting() const { return isCutsceneBoosting_; }
    float GetBoostEnergy() const { return boostEnergy_; }
    float GetMaxBoostEnergy() const { return maxBoostEnergy_; }
    float GetBoostRatio() const { return maxBoostEnergy_ > 0.0f ? (boostEnergy_ / maxBoostEnergy_) : 0.0f; }
    bool IsBoostOverheated() const { return isBoostOverheated_; }
    void SetBoostEnergy(float energy) { boostEnergy_ = std::clamp(energy, 0.0f, maxBoostEnergy_); }
    void ResetBoost() { boostEnergy_ = maxBoostEnergy_; isBoostOverheated_ = false; }

    
    bool ConsumeDodgeTrigger() {
        if (isDodgeTriggered_) {
            isDodgeTriggered_ = false;
            return true;
        }
        return false;
    }

    void OnCollision(const KHEngine::Vector3* hitPos = nullptr);
    bool OnTerrainCollision(const KHEngine::Vector3& worldNormal, float penetrationDepth, KHEngine::Object3d* parentCamera = nullptr, const KHEngine::Vector3* hitPoint = nullptr, PlayerPart hitPart = PlayerPart::kBody);
    KHEngine::OBB GetWorldOBB() const;
    KHEngine::OBB GetPartWorldOBB(PlayerPart part) const;
    std::vector<PartOBB> GetActivePartOBBs() const;
    void SetColliderColor(const KHEngine::Vector4& color);
    float GetTerrainCollisionRadius() const { return terrainCollisionRadius_; }
    void SetTerrainCollisionRadius(float radius) { terrainCollisionRadius_ = radius; }
    void Heal(int amount) { hp_ += amount; if (hp_ > maxHp_) hp_ = maxHp_; RepairWings(); }

    // -------------------------------------------------------------
    // モジュラーパーツ構造（将来の武器換装＆翼破損ギミック共通基盤）
    // -------------------------------------------------------------
    void SetModularPartModels(const std::string& bodyModel, const std::string& leftWingModel, const std::string& rightWingModel);
    void SetWingModels(const std::string& leftWingModel, const std::string& rightWingModel);
    void SetWeaponAttachmentModels(const std::string& bodyWeaponModel, const std::string& leftTipModel, const std::string& rightTipModel);
    bool IsUsingModularParts() const { return isUsingModularParts_; }

    // 翼ダメージ・破損・修復API
    bool DamageWing(PlayerPart wingPart, const KHEngine::Vector3* hitPos = nullptr);
    void RepairWings();
    WingState GetLeftWingState() const { return wings_[0].state; }
    WingState GetRightWingState() const { return wings_[1].state; }
    int GetLeftWingHp() const { return wings_[0].hp; }
    int GetRightWingHp() const { return wings_[1].hp; }
    bool IsLeftWingBroken() const { return wings_[0].state == WingState::kBroken; }
    bool IsRightWingBroken() const { return wings_[1].state == WingState::kBroken; }
    bool HasBrokenWing() const { return IsLeftWingBroken() || IsRightWingBroken(); }
    int GetBrokenWingCount() const {
        int c = 0;
        if (wings_[0].state == WingState::kBroken) ++c;
        if (wings_[1].state == WingState::kBroken) ++c;
        return c;
    }
    std::vector<WingVfxEvent> ConsumeWingVfxEvents() {
        std::vector<WingVfxEvent> events = std::move(pendingWingVfxEvents_);
        pendingWingVfxEvents_.clear();
        return events;
    }
    std::vector<WeaponTransformVfxEvent> ConsumeWeaponTransformVfxEvents() {
        std::vector<WeaponTransformVfxEvent> events = std::move(pendingWeaponTransformEvents_);
        pendingWeaponTransformEvents_.clear();
        return events;
    }
    std::vector<WeaponPurgeVfx::SpawnRequest> ConsumeWeaponPurgeVfxEvents() {
        std::vector<WeaponPurgeVfx::SpawnRequest> events = std::move(pendingWeaponPurgeEvents_);
        pendingWeaponPurgeEvents_.clear();
        return events;
    }
    void PowerUp();
    void SetPowerUpLevel(int level);
    int GetPowerUpLevel() const { return powerUpLevel_; }
    bool IsDead() const { return isDead_; }
    void SetDead(bool dead) { isDead_ = dead; }
    int GetHp() const { return hp_; }
    void SetHp(int hp) { hp_ = hp; if (hp_ <= 0) isDead_ = true; }
    int GetMaxHp() const { return maxHp_; }
    float GetHpRatio() const { return maxHp_ > 0 ? std::clamp(static_cast<float>(hp_) / static_cast<float>(maxHp_), 0.0f, 1.0f) : 0.0f; }

    float GetDamagePulseRatio() const { return std::clamp(damageEffectTimer_ / 0.35f, 0.0f, 1.0f); }
    float GetDamageFlashRatio() const { return std::clamp(damageFlashTimer_ / 0.15f, 0.0f, 1.0f); }
    float GetCameraPunchRoll() const { return cameraPunchAngle_; }
    void ClearVisualEffects();
    bool ConsumeDamageVfxTrigger(KHEngine::Vector3& outHitPos) {
        if (hasPendingDamageVfx_) {
            outHitPos = pendingDamageHitPos_;
            hasPendingDamageVfx_ = false;
            return true;
        }
        return false;
    }
    size_t GetLockedEnemyCount() const { return multiLockedEnemies_.size(); }
    int GetMaxMissiles() const { return maxMissiles_; }
    static int GetMaxAllowedMissiles() { return kMaxMissiles; }

    void SetVisible(bool visible) { isVisible_ = visible; }
    bool IsVisible() const { return isVisible_; }
    const KHEngine::Vector3& GetRotation() const { return baseRotation_; }
    KHEngine::Vector3 GetWorldPosition() const {
        if (object_) {
            const KHEngine::Matrix4x4& wMat = object_->GetmatWorld();
            return { wMat.m[3][0], wMat.m[3][1], wMat.m[3][2] };
        }
        return logicalPosition_;
    }
    KHEngine::Vector3 GetWorldForward() const {
        if (object_) {
            const KHEngine::Matrix4x4& wMat = object_->GetmatWorld();
            KHEngine::Vector3 f = { wMat.m[2][0], wMat.m[2][1], wMat.m[2][2] };
            float len = f.Length();
            if (len > 0.0001f) return f / len;
        }
        return { 0.0f, 0.0f, 1.0f };
    }
    KHEngine::Vector3 GetWorldUp() const {
        if (object_) {
            const KHEngine::Matrix4x4& wMat = object_->GetmatWorld();
            KHEngine::Vector3 u = { wMat.m[1][0], wMat.m[1][1], wMat.m[1][2] };
            float len = u.Length();
            if (len > 0.0001f) return u / len;
        }
        return { 0.0f, 1.0f, 0.0f };
    }
    KHEngine::Vector3 GetWorldRight() const {
        if (object_) {
            const KHEngine::Matrix4x4& wMat = object_->GetmatWorld();
            KHEngine::Vector3 r = { wMat.m[0][0], wMat.m[0][1], wMat.m[0][2] };
            float len = r.Length();
            if (len > 0.0001f) return r / len;
        }
        return { 1.0f, 0.0f, 0.0f };
    }

    // 動的移動制限（ソフトリミット）
    void SetTargetMoveLimits(float limitX, float limitYMin, float limitYMax) {
        targetLimitX_ = limitX;
        targetLimitYMin_ = limitYMin;
        targetLimitYMax_ = limitYMax;
    }
    void ResetMoveLimits() {
        targetLimitX_ = 35.0f;
        targetLimitYMin_ = -4.0f;
        targetLimitYMax_ = 20.0f;
    }
    float GetLimitX() const { return playerLimitX_; }
    float GetLimitYMin() const { return playerLimitYMin_; }
    float GetLimitYMax() const { return playerLimitYMax_; }

    
    void SetAssistTarget(Enemy* enemy) { assistTarget_ = enemy; }

    
    bool IsBanking() const;
    KHEngine::Vector3 GetLeftWingPosition() const;
    KHEngine::Vector3 GetRightWingPosition() const;
    float GetFinalBank() const { return finalBank_; }

    // 入力有効・無効切り替え（タイムオーバー拘束演出時など）
    void SetEnableInput(bool enable) { isInputEnabled_ = enable; }
    bool IsInputEnabled() const { return isInputEnabled_; }

    // 処刑フィニッシャーモード設定（通常弾を抑制し、処刑ミサイル発射に専念）
    void SetExecutionMode(bool active) {
        bool wasExecution = isExecutionMode_;
        isExecutionMode_ = active;
        // 処刑モード突入時：装備中メモリーと武器VFX（ビット・ボム・ファンネル等）を即座に解除・消去
        if (active && !wasExecution) {
            PurgeMemory();
            weaponManager_.ClearVfx();
        }
    }
    bool IsExecutionMode() const { return isExecutionMode_; }

private:
    
    
    void Move(float gameSpeed);

    
    
    
    void Attack(std::list<std::unique_ptr<PlayerBullet>>& bullets, std::list<std::unique_ptr<PlayerMissile>>& missiles, const std::list<std::unique_ptr<Enemy>>& enemies, KHEngine::Object3d* parentCamera, float gameSpeed, ArmoredTrainBoss* boss = nullptr);

private:
    std::unique_ptr<KHEngine::Object3d> object_ = nullptr;
    std::unique_ptr<KHEngine::Object3d> colliderObject_ = nullptr;
    std::unique_ptr<KHEngine::Object3d> reticle_ = nullptr; 
    std::unique_ptr<KHEngine::Object3d> frontReticle_ = nullptr; 
    std::unique_ptr<KHEngine::Object3d> accessory_ = nullptr; 
    std::unique_ptr<KHEngine::Object3d> groundMarkerObject_ = nullptr; // 接地マーカー（プロジェクションシャドウ）
    std::unique_ptr<KHEngine::Object3d> vernierLeft_ = nullptr;        // 左ツインバーニア噴射炎コーン
    std::unique_ptr<KHEngine::Object3d> vernierRight_ = nullptr;       // 右ツインバーニア噴射炎コーン

    // ロール回避残像（アフターイメージ）用データ構造
    struct RollAfterImage {
        std::unique_ptr<KHEngine::Object3d> object = nullptr;
        float lifeTimer = 0.0f;
        float maxLife = 12.0f; // 約0.2秒（12フレーム）
        bool active = false;
    };
    static const int kMaxAfterImages = 6;
    std::array<RollAfterImage, kMaxAfterImages> rollAfterImages_;
    float rollAfterImageSpawnTimer_ = 0.0f;

    void UpdateGroundMarker();
    void UpdateVerniers(float gameSpeed);
    void UpdateRollAfterImages(float gameSpeed, KHEngine::Object3d* parentCamera);
    void InitializeModularParts();
    void ApplyModularPartModels();
    void SyncWeaponPartModels();
    void StartWeaponTransformAnim(MemoryType targetType);
    KHEngine::Vector4 GetMemoryWeaponColor(MemoryType type) const;
    void UpdateModularWingObjectsAndColliders(float gameSpeed);
    KHEngine::Vector3 GetWingRootWorldPosition(int wingIndex) const;
    void GetPartLocalBox(PlayerPart part, KHEngine::Vector3& outLocalOffset, KHEngine::Vector3& outSize) const;

    // -------------------------------------------------------------
    // 翼パーツ＆武器換装スロット管理（0: 左翼, 1: 右翼）
    // 親子階層: 本体(object_) -> 胴体武器(bodyWeaponObject_) / 左右翼(modelObject) -> 左右翼端(tipModelObject)
    // -------------------------------------------------------------
    struct WingSlot {
        static constexpr int kMaxHp = 2;
        WingState state = WingState::kIntact;
        int hp = kMaxHp;
        float hitCooldown = 0.0f;      // 連続フレームでの多重ダメージ防止（フレーム）
        float breakAnimTimer = 0.0f;   // 破損直後のワイヤーフレーム強調演出タイマー（秒）
        float damageFlashTimer = 0.0f; // 損傷・破損直後の警告フラッシュタイマー（秒）
        float glitchPhase = 0.0f;      // ワイヤーフレーム明滅・グリッチ位相
        float prismEmitTimer = 0.0f;   // 次の間欠ショート放電までの待ちタイマー（秒）
        float shortFlashTimer = 0.0f;  // ショート発生瞬間のワイヤーフレーム閃光＆グリッチタイマー（秒）
        int pendingBurstShorts = 0;    // 「バチバチッ」連発ショート残り回数
        std::unique_ptr<KHEngine::Object3d> modelObject = nullptr;         // 通常翼モデル（胴体の子）
        std::unique_ptr<KHEngine::Object3d> tipModelObject = nullptr;      // 翼端パーツ（翼の子・武器交換で差し替え）
        std::unique_ptr<KHEngine::Object3d> wireframeObject = nullptr;     // 破損時ワイヤーフレーム演出用（翼本体）
        std::unique_ptr<KHEngine::Object3d> tipWireframeObject = nullptr;  // 破損時ワイヤーフレーム演出用（翼端パーツ）
        std::unique_ptr<KHEngine::Object3d> colliderObject = nullptr;      // デバッグ用翼OBB可視化
        bool hasDedicatedModel = false; // 専用翼.objがロードされているか
        bool hasTipModel = false;       // 翼端パーツ.objがロードされているか
    };
    std::array<WingSlot, 2> wings_;
    std::unique_ptr<KHEngine::Object3d> bodyWeaponObject_ = nullptr; // 胴体武器パーツ（胴体の子・武器交換で差し替え）
    bool hasBodyWeaponModel_ = false;
    std::string bodyPartModelName_ = "player_body.obj";
    std::string leftWingModelName_ = "player_wing_L.obj";
    std::string rightWingModelName_ = "player_wing_R.obj";
    std::string bodyWeaponModelName_ = "player_weapon.obj";
    std::string leftWingTipModelName_ = "player_wing_tip_L.obj";
    std::string rightWingTipModelName_ = "player_wing_tip_R.obj";
    bool isUsingModularParts_ = false; // 胴体＋左右翼の3パーツが揃っている場合 true
    float bodyColliderWidth_ = 1.3f;   // 胴体OBBの横幅
    KHEngine::Vector3 wingColliderSize_ = { 1.1f, 0.85f, 2.38f };   // 左右翼OBBのサイズ (幅X, 厚みY, 奥行Z)
    KHEngine::Vector3 wingColliderOffset_ = { 1.2f, 0.0f, -0.2f };  // 左右翼OBBのローカル位置オフセット (Xは左翼で反転)
    float wingInstabilityPhase_ = 0.0f; // 翼破損時の機体不安定揺れ位相
    MemoryType pendingMemoryType_ = MemoryType::kNone; // 翼破損中に拾ったメモリ（データ保持のみ、修復時に自動装備）
    MemoryType lastAppliedWeaponModelType_ = MemoryType::kNone; // 武器モデル同期キャッシュ
    // メモリー取得時の武装換装＆パージ/弾切れ時の変身解除演出ステート
    struct WeaponTransformAnim {
        static constexpr float kSwitchTime = 0.28f;          // 取得時：スキャン波が機体中央を通過→モデル差し替え時刻 (秒)
        static constexpr float kScanDuration = 0.52f;        // 取得時：奥(+Z)から手前(-Z)へ機体全体をスキャンし終える時刻 (秒)
        static constexpr float kTotalDuration = 0.66f;       // 取得時：新モデルがメモリ色へ定着完了する時刻 (秒)
        static constexpr float kRevertSwitchTime = 0.16f;    // 解除時：逆スキャンが中央を通過→旧パーツ分離＆通常モデル復帰時刻 (秒)
        static constexpr float kRevertScanDuration = 0.34f;  // 解除時：手前(-Z)から奥(+Z)へスキャンし終える時刻 (秒)
        static constexpr float kRevertTotalDuration = 0.46f; // 解除時：通常色へ定着完了する時刻 (秒)
        bool active = false;
        bool hasSwitchedModel = false;
        bool isRevert = false;
        bool isDepleted = false;
        float timer = 0.0f;
        float emitAccum = 0.0f;
        MemoryType targetType = MemoryType::kNone;
        MemoryType sourceType = MemoryType::kNone;
    };
    WeaponTransformAnim weaponTransformAnim_;
    WingBreakVfxParams wingBreakVfxParams_;
    std::vector<WingVfxEvent> pendingWingVfxEvents_;
    std::vector<WeaponTransformVfxEvent> pendingWeaponTransformEvents_;
    std::vector<WeaponPurgeVfx::SpawnRequest> pendingWeaponPurgeEvents_;

    KHEngine::Object3dCommon* object3dCommon_ = nullptr; 
    KHEngine::Input* input_ = nullptr;
    bool isInputEnabled_ = true; // 操作入力フラグ（タイムオーバー時はfalseで移動不能に拘束）
    bool isExecutionMode_ = false; // 処刑フィニッシャー中フラグ（通常弾発射を抑制）
    
    uint32_t skyboxTexIndex_ = 0; 

    KHEngine::Vector3 reticlePosition_ = { 0.0f, 0.0f, 30.0f }; 
    KHEngine::Vector4 reticleColor_ = { 1.0f, 1.0f, 1.0f, 1.0f }; 

    
    float speed_ = 0.45f;
    float reticleSpeed_ = 0.75f;
    float moveLimitX_ = 35.0f;     
    float moveLimitY_ = 20.0f;     
    float attackInterval_ = 15.0f;
    float rollMaxTime_ = 15.0f;
    float playerLimitX_ = 35.0f;   
    float playerLimitYMin_ = -4.0f;
    float playerLimitYMax_ = 20.0f;
    float targetLimitX_ = 35.0f;   
    float targetLimitYMin_ = -4.0f;
    float targetLimitYMax_ = 20.0f;
    float followSpeed_ = 0.12f;
    float bulletSpeed_ = 5.5f; // 視認性と当てやすさのバランスを取った弾速 (5.5m/フレーム)
    float terrainKnockbackPower_ = 0.35f; // 壁・地面に当たった時の反発速度
    float terrainPushMargin_ = 0.05f;     // めり込み押し戻しマージン
    float terrainCollisionRadius_ = 0.8f; // 地形・障害物との衝突判定球の半径
    float terrainBlockTimer_ = 0.0f;       // 衝突直後の障害物方向への入力遮断タイマー
    KHEngine::Vector2 terrainBlockDir_ = { 0.0f, 0.0f }; // 遮断する方向ベクトル

    // 照準のZ深度適応・エイムアシスト・ヒット確信フィードバック用
    void UpdateReticleAndAimAssist(const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, float gameSpeed);
    Enemy* reticleHoverEnemy_ = nullptr;
    ArmoredTrainBoss* reticleHoverBoss_ = nullptr;
    int reticleHoverCarriage_ = -1;
    KHEngine::Vector3 reticleHoverTargetPos_ = { 0.0f, 0.0f, 0.0f };
    bool isTargetInReticle_ = false;
    bool prevTargetInReticle_ = false;
    float dynamicReticleDistance_ = 45.0f;
    float reticleSnapAnimTimer_ = 0.0f;
    KHEngine::Vector3 baseReticleScale_ = { 1.6f, 1.6f, 1.6f };

    
    std::string modelName_ = "cube.obj";
    KHEngine::Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
    bool reflection_ = false;
    KHEngine::Vector3 modelPosOffset_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 modelRotOffset_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 playerScale_ = { 0.5f, 0.5f, 0.5f };
    KHEngine::Vector3 colliderSize_ = { 4.0f, 4.0f, 4.0f };
    bool isGodMode_ = false;

    
    float currentPitch_ = 0.0f;
    float currentYaw_ = 0.0f;
    float currentBank_ = 0.0f;
    float currentLocalTurnPitch_ = 0.0f;
    float finalBank_ = 0.0f;
    KHEngine::Quaternion currentQuat_ = KHEngine::Quaternion::Identity();

    // プレイヤーの論理的な位置とベース回転
    KHEngine::Vector3 logicalPosition_ = { 0.0f, 0.0f, 0.0f }; 
    KHEngine::Vector3 prevLogicalPosition_ = { 0.0f, 0.0f, 0.0f }; 
    KHEngine::Vector3 baseRotation_ = { 0.0f, 0.0f, 0.0f };

    // 攻撃タイマー
    float attackTimer_ = 0.0f;

    
    KHEngine::Vector2 velocity_ = { 0.0f, 0.0f };

    
    bool isRolling_ = false;
    float rollTimer_ = 0.0f;
    float rollDirection_ = 0.0f; 

    // LB/RB（Q/E）二度押しローリング＆長押し90度傾き（ナイフエッジ）制御用
    float leftShoulderDoubleTapTimer_ = 0.0f;
    float rightShoulderDoubleTapTimer_ = 0.0f;
    const float kDoubleTapWindowFrames_ = 18.0f; // 二度押し受付猶予（約0.3秒）
    bool isTiltingLeft_ = false;
    bool isTiltingRight_ = false;
    

    
    bool isLockOn_ = false;
    KHEngine::Vector3 lockOnTargetPos_ = { 0, 0, 0 };
    Enemy* lockOnTargetEnemy_ = nullptr;
    
    
    Enemy* assistTarget_ = nullptr;

    
    bool isBoosting_ = false;
    float boostEnergy_ = 100.0f;
    float maxBoostEnergy_ = 100.0f;
    float boostConsumeRate_ = 1.5f;          // ブースト消費量/フレーム（約1.11秒で枯渇: さらに1/3減少）
    float boostRecoverRate_ = 0.5f;          // ブースト回復量/フレーム（約3.3秒で全回復）
    float boostRecoverDelayTimer_ = 0.0f;    // ブースト解除後の回復遅延タイマー
    const float kBoostRecoverDelay_ = 12.0f; // 約0.2秒のディレイ
    bool isBoostOverheated_ = false;         // エネルギー枯渇時のオーバーヒート状態

    
    WeaponManager weaponManager_;

    WeaponType currentWeapon_ = WeaponType::kNormal;
    static const int kMaxMissiles = 8;
    int maxMissiles_ = 4;                  // 現在の最大同時ロックオン可能数（初期4、2個目の強化リングで8）
    int powerUpLevel_ = 0;                 // 強化段階 (0: 通常, 1: ダブルショット, 2: ロックオン8 & 高速化)
    std::array<std::unique_ptr<KHEngine::Object3d>, kMaxMissiles> mountedMissiles_;
    std::array<std::unique_ptr<KHEngine::Object3d>, kMaxMissiles> lockOnReticles_;
    /// <summary>
    /// マルチロックオン対象（通常敵またはボス部位）を識別・保持する構造体。
    /// </summary>
    struct LockOnTarget {
        Enemy* enemy = nullptr;
        ArmoredTrainBoss* boss = nullptr;
        int carriageIndex = -1;
        float lockedTime = 0.0f;
    };
    std::vector<LockOnTarget> multiLockedEnemies_;
    float missileReloadTimer_ = 0.0f;
    float missileReloadTime_ = 120.0f;     // 発射後のリロード時間 (フレーム数)
    float lockOnAnimTimer_ = 0.0f; 
    float lockOnDelayTimer_ = 0.0f;
    float lockOnCompleteTime_ = 20.0f;     // ロックオン完了所要時間 (フレーム数)
    float lockOnInterval_ = 60.0f;         // 敵1体を捕捉してから次の敵をロックするまでの間隔 (フレーム数)
    float lockOnMaxDistance_ = 350.0f;     // ロックオン最大射程 (m)
    float defaultLockOnCompleteTime_ = 20.0f;
    float defaultLockOnInterval_ = 60.0f;
    float defaultMissileReloadTime_ = 120.0f;

    
    bool isDodgeTriggered_ = false;

    
    int hp_ = 10000;
    int maxHp_ = 10000;
    float invincibilityTimer_ = 0.0f;
    bool isDead_ = false;
    bool isVisible_ = true;
    bool isDoubleShot_ = false;

    // 被弾サイバーパンク演出用（ポストエフェクト・赤フラッシュ・カメラパンチ・3Dプリズム）
    void TriggerDamageFeedback(const KHEngine::Vector3* hitPos);
    float damageEffectTimer_ = 0.0f;   // ポストエフェクト用 (0.35s)
    float damageFlashTimer_ = 0.0f;    // 自機赤フラッシュ＆HUDグリッチ用 (0.15s)
    float cameraPunchAngle_ = 0.0f;    // カメラロール傾き (rad)
    float cameraPunchVelocity_ = 0.0f; // バネ減衰用角速度
    bool isDamageFlashing_ = false;
    bool hasPendingDamageVfx_ = false;
    KHEngine::Vector3 pendingDamageHitPos_ = { 0.0f, 0.0f, 0.0f };

    // カットシーン演出用
    bool isCutsceneActive_ = false;
    bool isCutsceneUseQuat_ = false;
    bool isCutsceneBoosting_ = false;
    KHEngine::Vector3 cutscenePos_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 cutsceneRot_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Quaternion cutsceneQuat_ = KHEngine::Quaternion::Identity();

    // デモプレイ自動操縦用
    bool isDemoInputActive_ = false;
    float demoInputX_ = 0.0f;
    float demoInputY_ = 0.0f;
    bool demoRollTrigger_ = false;
    float demoRollDir_ = 1.0f;
};


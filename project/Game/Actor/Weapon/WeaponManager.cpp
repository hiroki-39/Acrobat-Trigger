#include "WeaponManager.h"
#include "NormalWeapon.h"
#include "CyberBitWeapon.h"
#include "ChargeShotWeapon.h"
#include "BombWeapon.h"
#include "SpreadWeapon.h"
#include "FunnelWeapon.h"
#include "Game/Actor/Player/Player.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include "KHEngine/Input/Input.h"
#include "KHEngine/Sound/Core/SoundManager.h"

using namespace KHEngine;

void WeaponManager::Initialize(Player* owner, Object3dCommon* object3dCommon) {
    owner_ = owner;
    object3dCommon_ = object3dCommon;
    input_ = EngineServices::GetInstance()->GetInput();

    // 武器テーブルの初期化（std::map を使用）
    // 実行時の武器切り替えごとに new/delete やモデルロードを発生させないよう、
    // 初期化時に全武器インスタンスを生成・キャッシュしておく（メモリプール／フライウェイト的アプローチ）
    weapons_[MemoryType::kNone]        = std::make_unique<NormalWeapon>();
    weapons_[MemoryType::kCyberBit]   = std::make_unique<CyberBitWeapon>();
    weapons_[MemoryType::kChargeShot] = std::make_unique<ChargeShotWeapon>();
    weapons_[MemoryType::kBomb]        = std::make_unique<BombWeapon>();
    weapons_[MemoryType::kSpread]      = std::make_unique<SpreadWeapon>();
    weapons_[MemoryType::kFunnel]      = std::make_unique<FunnelWeapon>();

    // 共通サイバーVFXシステムの初期化
    cyberVfx_.Initialize(object3dCommon_);

    // 全武器の初期化
    for (auto& [type, weapon] : weapons_) {
        weapon->Initialize(owner_, object3dCommon_);
        weapon->SetVfxSystem(&cyberVfx_);
    }

    // 初期状態は通常弾
    currentType_ = MemoryType::kNone;
    currentWeapon_ = weapons_[currentType_].get();
}

void WeaponManager::Update(float gameSpeed, const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, Object3d* parentCamera) {
    // Rキー（またはパッドX/Yボタン）でメモリをパージ（廃棄）して通常弾に戻す
    if (input_ && (input_->TriggerKey(DIK_R) || input_->TriggerPadButton(XINPUT_GAMEPAD_X) || input_->TriggerPadButton(XINPUT_GAMEPAD_Y))) {
        if (currentType_ != MemoryType::kNone) {
            PurgeMemory(WeaponPurgeReason::kManualPurge);
        }
    }

    if (currentWeapon_) {
        currentWeapon_->Update(gameSpeed, enemies, boss, parentCamera);

        // 弾切れ／時間切れによる自動フォールバック
        if (currentType_ != MemoryType::kNone && currentWeapon_->IsDepleted()) {
            PurgeMemory(WeaponPurgeReason::kDepleted);
        }
    }

    cyberVfx_.Update(gameSpeed);
}

void WeaponManager::Attack(Input* input,
                           std::list<std::unique_ptr<PlayerBullet>>& bullets,
                           std::list<std::unique_ptr<PlayerMissile>>& missiles,
                           const std::list<std::unique_ptr<Enemy>>& enemies,
                           ArmoredTrainBoss* boss,
                           Object3d* parentCamera,
                           float gameSpeed) {
    if (currentWeapon_) {
        currentWeapon_->Attack(input, bullets, missiles, enemies, boss, parentCamera, gameSpeed);
    }
}

void WeaponManager::Draw() {
    if (currentWeapon_) {
        currentWeapon_->Draw();
    }
    cyberVfx_.Draw();
}

void WeaponManager::DrawUI() {
    if (currentWeapon_) {
        currentWeapon_->DrawUI();
    }
}

// 指定されたメモリの武器を装備（現在装備中のスロットを上書きして状態をリセット）
bool WeaponManager::EquipWeapon(MemoryType type) {
    if (type == MemoryType::kNone) {
        PurgeMemory();
        return true;
    }

    auto it = weapons_.find(type);
    if (it != weapons_.end()) {
        currentType_ = type;
        // unique_ptr の所有権は weapons_ マップに残したまま、生ポインタで現在の戦略(Strategy)を差し替える
        currentWeapon_ = it->second.get();
        currentWeapon_->Reset();
        // 装備SE再生
        SoundManager::GetInstance()->PlaySE("shot.mp3", 0.6f);
        return true;
    }
    return false;
}

// 装備中のメモリを破棄し、基本装備（MemoryType::kNone = 通常弾）へフォールバックする
void WeaponManager::PurgeMemory(WeaponPurgeReason reason) {
    if (currentType_ != MemoryType::kNone) {
        MemoryType previousType = currentType_;
        currentType_ = MemoryType::kNone;
        currentWeapon_ = weapons_[currentType_].get();
        if (currentWeapon_) {
            currentWeapon_->Reset();
        }
        if (reason != WeaponPurgeReason::kSilentReset && reason != WeaponPurgeReason::kNone) {
            pendingPurgeEvents_.push_back({ previousType, reason });
        }
        // パージSE再生
        SoundManager::GetInstance()->PlaySE("shot.mp3", 0.4f);
    }
}

bool WeaponManager::HasActiveBombExplosion(Vector3* outPos, float* outRadius) const {
    if (currentType_ == MemoryType::kBomb && currentWeapon_) {
        auto bombWeapon = dynamic_cast<BombWeapon*>(currentWeapon_);
        if (bombWeapon) {
            return bombWeapon->HasActiveExplosion(outPos, outRadius);
        }
    }
    return false;
}

std::vector<Vector3> WeaponManager::GetFunnelPositions() const {
    if (currentType_ == MemoryType::kCyberBit && currentWeapon_) {
        auto cyberBitWeapon = dynamic_cast<CyberBitWeapon*>(currentWeapon_);
        if (cyberBitWeapon) {
            return cyberBitWeapon->GetBitPositions();
        }
    }
    if (currentType_ == MemoryType::kFunnel && currentWeapon_) {
        auto funnelWeapon = dynamic_cast<FunnelWeapon*>(currentWeapon_);
        if (funnelWeapon) {
            return funnelWeapon->GetFunnelPositions();
        }
    }
    return {};
}

void WeaponManager::GetFunnelTrailStates(std::vector<Vector3>& outPositions, std::vector<uint8_t>& outIsAttacking) const {
    outPositions.clear();
    outIsAttacking.clear();
    if (currentType_ == MemoryType::kCyberBit && currentWeapon_) {
        if (auto* cyberBitWeapon = dynamic_cast<CyberBitWeapon*>(currentWeapon_)) {
            cyberBitWeapon->GetBitTrailStates(outPositions, outIsAttacking);
        }
    } else if (currentType_ == MemoryType::kFunnel && currentWeapon_) {
        if (auto* funnelWeapon = dynamic_cast<FunnelWeapon*>(currentWeapon_)) {
            funnelWeapon->GetFunnelTrailStates(outPositions, outIsAttacking);
        }
    }
}

float WeaponManager::GetRemainingRatio() const {
    if (currentWeapon_) {
        return currentWeapon_->GetRemainingRatio();
    }
    return 1.0f;
}

std::string WeaponManager::GetAmmoText() const {
    if (currentWeapon_) {
        return currentWeapon_->GetAmmoText();
    }
    return "NORMAL";
}

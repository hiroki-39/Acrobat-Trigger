#include "NormalWeapon.h"
#include "Game/System/CyberVfxSystem.h"
#include "Game/Actor/Player/Player.h"
#include "Game/Actor/Bullet/PlayerBullet.h"
#include "KHEngine/Input/Input.h"
#include "KHEngine/Sound/Core/SoundManager.h"
#include <cmath>

using namespace KHEngine;

namespace {
constexpr float kDefaultAttackInterval = 15.0f;
constexpr float kDefaultBulletSpeed = 5.5f;
constexpr float kNormalBulletDamage = 2.0f;
constexpr float kAimAssistRatio = 0.25f;
constexpr float kDoubleShotSideOffset = 1.0f;
constexpr float kDoubleShotForwardOffset = 5.8f;
constexpr float kSingleShotForwardOffset = 6.5f;
constexpr float kDoubleMuzzleFlashScale = 0.85f;
constexpr float kSingleMuzzleFlashScale = 1.0f;
constexpr float kNormalShotSeVolume = 0.7f;
} // namespace

void NormalWeapon::Initialize(Player* owner, Object3dCommon* object3dCommon) {
    owner_ = owner;
    object3dCommon_ = object3dCommon;
    attackTimer_ = 0.0f;
    attackInterval_ = kDefaultAttackInterval;
    bulletSpeed_ = kDefaultBulletSpeed;
}

void NormalWeapon::Update(float gameSpeed, const std::list<std::unique_ptr<Enemy>>& /*enemies*/, ArmoredTrainBoss* /*boss*/, Object3d* /*parentCamera*/) {
    if (attackTimer_ > 0.0f) {
        attackTimer_ -= gameSpeed;
    }
}

void NormalWeapon::Attack(Input* input,
                          std::list<std::unique_ptr<PlayerBullet>>& bullets,
                          std::list<std::unique_ptr<PlayerMissile>>& /*missiles*/,
                          const std::list<std::unique_ptr<Enemy>>& /*enemies*/,
                          ArmoredTrainBoss* /*boss*/,
                          Object3d* parentCamera,
                          float /*gameSpeed*/) {
    if (!input || !owner_) return;

    if (attackTimer_ <= 0.0f && (input->PushKey(DIK_SPACE) || input->PushPadButton(XINPUT_GAMEPAD_B))) {
        attackTimer_ = attackInterval_;

        Object3d* playerObj = owner_->GetObject3d();
        if (!playerObj) return;

        const Matrix4x4& mat = playerObj->GetmatWorld();
        Vector3 playerPos = { mat.m[3][0], mat.m[3][1], mat.m[3][2] };

        // 自機正面ベクトル
        Vector3 forwardVec = { mat.m[2][0], mat.m[2][1], mat.m[2][2] };
        float fLen = std::sqrt(forwardVec.x * forwardVec.x + forwardVec.y * forwardVec.y + forwardVec.z * forwardVec.z);
        if (fLen > 0.0001f) {
            forwardVec.x /= fLen;
            forwardVec.y /= fLen;
            forwardVec.z /= fLen;
        }

        Vector3 targetPos = owner_->GetReticleWorldPosition();

        // エイムアシスト（プレイヤー自力でのエイミング感を最優先するため、ごく微弱な引き寄せのみ）
        if (owner_->IsTargetInReticle()) {
            Vector3 hoverPos = owner_->GetReticleHoverTargetPos();
            targetPos.x += (hoverPos.x - targetPos.x) * kAimAssistRatio;
            targetPos.y += (hoverPos.y - targetPos.y) * kAimAssistRatio;
            targetPos.z += (hoverPos.z - targetPos.z) * kAimAssistRatio;
        }

        float bulletSpeed = owner_->GetBulletSpeed();
        Enemy* hoverEnemy = owner_->GetReticleHoverEnemy();

        // 指定銃口からターゲット座標へ向けて通常弾を生成・発射する共通ヘルパー
        auto spawnAimedBullet = [&](const Vector3& muzzlePos, float flashScale) {
            Vector3 dir = {
                targetPos.x - muzzlePos.x,
                targetPos.y - muzzlePos.y,
                targetPos.z - muzzlePos.z
            };
            float len = std::sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            if (len > 0.0001f) {
                dir.x /= len;
                dir.y /= len;
                dir.z /= len;
            }
            Vector3 velocity = { dir.x * bulletSpeed, dir.y * bulletSpeed, dir.z * bulletSpeed };

            auto bullet = std::make_unique<PlayerBullet>();
            bullet->Initialize(object3dCommon_, muzzlePos, velocity, parentCamera, hoverEnemy);
            bullet->SetDamage(kNormalBulletDamage);
            bullets.push_back(std::move(bullet));

            if (GetVfxSystem()) {
                GetVfxSystem()->TriggerMuzzleFlash(muzzlePos, flashScale);
            }
        };

        if (owner_->IsDoubleShot()) {
            // 2連装: 左右の銃口（機体中央寄りの胴体脇）から目標座標（奥照準）へ向けて集束射出
            Vector3 rightDir = { mat.m[0][0], mat.m[0][1], mat.m[0][2] };
            Vector3 rightOffset = { playerPos.x + rightDir.x * kDoubleShotSideOffset + forwardVec.x * kDoubleShotForwardOffset, playerPos.y + rightDir.y * kDoubleShotSideOffset + forwardVec.y * kDoubleShotForwardOffset, playerPos.z + rightDir.z * kDoubleShotSideOffset + forwardVec.z * kDoubleShotForwardOffset };
            Vector3 leftOffset = { playerPos.x - rightDir.x * kDoubleShotSideOffset + forwardVec.x * kDoubleShotForwardOffset, playerPos.y - rightDir.y * kDoubleShotSideOffset + forwardVec.y * kDoubleShotForwardOffset, playerPos.z - rightDir.z * kDoubleShotSideOffset + forwardVec.z * kDoubleShotForwardOffset };

            spawnAimedBullet(rightOffset, kDoubleMuzzleFlashScale);
            spawnAimedBullet(leftOffset, kDoubleMuzzleFlashScale);
        } else {
            // 通常の1発発射: 機首銃口から奥照準の中心へ向けて射出
            Vector3 muzzlePos = { playerPos.x + forwardVec.x * kSingleShotForwardOffset, playerPos.y + forwardVec.y * kSingleShotForwardOffset, playerPos.z + forwardVec.z * kSingleShotForwardOffset };
            spawnAimedBullet(muzzlePos, kSingleMuzzleFlashScale);
        }

        // 通常ショットSE再生
        SoundManager::GetInstance()->PlaySE("player_shot_Normal.mp3", kNormalShotSeVolume);
    }
}

void NormalWeapon::Draw() {
    // 通常弾用の追加描画オブジェクトは特になし
}

void NormalWeapon::DrawUI() {
    // 通常弾用のUI（無限表示など）
}

void NormalWeapon::Reset() {
    attackTimer_ = 0.0f;
}

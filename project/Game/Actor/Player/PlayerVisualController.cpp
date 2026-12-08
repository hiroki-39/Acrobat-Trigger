#include "PlayerVisualController.h"
#include "Player.h"
#include "Game/Actor/Enemy/Enemy.h"
#include "Game/Actor/Enemy/ArmoredTrainBoss.h"
#include <algorithm>
#include <cmath>

using namespace KHEngine;

void PlayerVisualController::UpdateGroundMarker(Player& player) {
    if (!player.groundMarkerObject_) return;

    // 自機の地上高度を算出（playerLimitYMin_ を地面基準面とする）
    float groundLevelY = player.playerLimitYMin_ - 0.45f;
    float currentY = player.logicalPosition_.y;
    float altitude = (std::max)(0.0f, currentY - groundLevelY);
    float maxAltitude = (std::max)(1.0f, player.playerLimitYMax_ - groundLevelY);
    float altitudeRatio = (std::clamp)(altitude / maxAltitude, 0.0f, 1.0f);

    // 高度に応じた動的スケール：地面近くではコンパクト (2.2m)、上昇するほど広がる (3.8m)
    float markerScale = 2.2f + 1.6f * altitudeRatio;
    player.groundMarkerObject_->SetScale({ markerScale, 1.0f, markerScale });

    // 投影位置：Xは自機の直下、Yは地面直上、Zは自機よりわずかに前方
    float markerZ = player.logicalPosition_.z + 0.5f;
    player.groundMarkerObject_->SetTranslate({ player.logicalPosition_.x, groundLevelY, markerZ });

    // 自機のバンク角に連動してマーカーを回転し姿勢を投影
    player.groundMarkerObject_->SetRotationQuaternion(Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, player.currentBank_ * 0.45f));

    // 高度に応じたアルファ減衰（地面近く: 0.88f -> 上空: 0.22f）
    float alpha = 0.88f - 0.66f * altitudeRatio;
    player.groundMarkerObject_->SetColor({ 0.0f, 0.92f, 1.0f, alpha });

    player.groundMarkerObject_->Update();
}

void PlayerVisualController::UpdateVerniers(Player& player, float gameSpeed) {
    if (!player.vernierLeft_ || !player.vernierRight_) return;

    static float vernierPulsePhase = 0.0f;
    vernierPulsePhase += 0.35f * gameSpeed;
    float pulse = 1.0f + 0.08f * std::sinf(vernierPulsePhase);

    bool boostActive = player.isBoosting_ || player.isCutsceneActive_;

    float baseScaleZ = boostActive ? 2.4f : 1.25f;
    float scaleX = boostActive ? 0.55f : 0.42f;
    Vector3 vernierScale = { scaleX * pulse, scaleX * pulse, baseScaleZ * pulse };

    Vector4 vernierColor;
    if (boostActive) {
        // ブースト時：超高温ネオンオレンジ〜マゼンタ
        vernierColor = { 1.0f, 0.38f, 0.08f, 1.0f };
    } else {
        // 通常時：ネオンシアン＋白ハイライト
        vernierColor = { 0.30f, 0.90f, 1.0f, 0.92f };
    }

    player.vernierLeft_->SetScale(vernierScale);
    player.vernierRight_->SetScale(vernierScale);

    player.vernierLeft_->SetColor(vernierColor);
    player.vernierRight_->SetColor(vernierColor);

    player.vernierLeft_->Update();
    player.vernierRight_->Update();
}

void PlayerVisualController::UpdateRollAfterImages(Player& player, float gameSpeed, Object3d* parentCamera) {
    // ロール中の残像スポーン処理
    if (player.isRolling_ && player.rollTimer_ > 0.0f) {
        player.rollAfterImageSpawnTimer_ -= gameSpeed;
        if (player.rollAfterImageSpawnTimer_ <= 0.0f) {
            player.rollAfterImageSpawnTimer_ = 2.5f; // 約2〜3フレームごとに1体スポーン

            int targetIdx = -1;
            float maxAge = -1.0f;
            for (int i = 0; i < Player::kMaxAfterImages; ++i) {
                if (!player.rollAfterImages_[i].active) {
                    targetIdx = i;
                    break;
                }
                if (player.rollAfterImages_[i].lifeTimer > maxAge) {
                    maxAge = player.rollAfterImages_[i].lifeTimer;
                    targetIdx = i;
                }
            }

            if (targetIdx >= 0) {
                auto& img = player.rollAfterImages_[targetIdx];
                img.active = true;
                img.lifeTimer = 0.0f;
                img.maxLife = 12.0f; // 約0.2秒（12フレーム）

                if (img.object && player.object_) {
                    if (parentCamera) {
                        img.object->SetParent(parentCamera);
                    }
                    img.object->SetTranslate(player.object_->GetTranslate());
                    img.object->SetRotationQuaternion(player.object_->GetRotationQuaternion());
                    img.object->SetScale(player.object_->GetScale());
                }
            }
        }
    } else {
        player.rollAfterImageSpawnTimer_ = 0.0f;
    }

    // 既存残像の寿命進行とフェードアウト
    for (int i = 0; i < Player::kMaxAfterImages; ++i) {
        auto& img = player.rollAfterImages_[i];
        if (!img.active) continue;

        img.lifeTimer += gameSpeed;
        if (img.lifeTimer >= img.maxLife) {
            img.active = false;
            continue;
        }

        float lifeRatio = img.lifeTimer / img.maxLife;
        float alpha = 0.65f * (1.0f - lifeRatio);

        if (img.object) {
            img.object->SetColor({ 0.15f, 0.85f, 1.0f, alpha });
            img.object->Update();
        }
    }
}

void PlayerVisualController::SetReticleColor(Player& player, const Vector4& color) {
    player.reticleColor_ = color;
    if (player.reticle_) {
        player.reticle_->SetColor(player.reticleColor_);
    }
    if (player.frontReticle_) {
        player.frontReticle_->SetColor({ 1.0f, 0.25f, 0.25f, 0.95f });
    }
}

Vector3 PlayerVisualController::GetReticleWorldPosition(const Player& player) {
    if (!player.reticle_) return { 0.0f, 0.0f, 0.0f };
    const Matrix4x4& mat = player.reticle_->GetmatWorld();
    return { mat.m[3][0], mat.m[3][1], mat.m[3][2] };
}

Vector3 PlayerVisualController::GetFrontReticleWorldPosition(const Player& player) {
    if (!player.object_) return { 0.0f, 0.0f, 0.0f };
    const Matrix4x4& wMat = player.object_->GetmatWorld();
    Vector3 shipPos = { wMat.m[3][0], wMat.m[3][1], wMat.m[3][2] };

    Vector3 forward = { 0.0f, 0.0f, 1.0f };
    if (player.object_->GetParent()) {
        const Matrix4x4& pMat = player.object_->GetParent()->GetmatWorld();
        forward = { pMat.m[2][0], pMat.m[2][1], pMat.m[2][2] };
        float len = std::sqrt(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
        if (len > 0.0001f) {
            forward.x /= len;
            forward.y /= len;
            forward.z /= len;
        }
    }

    float frontDist = 9.0f;
    return Vector3{
        shipPos.x + forward.x * frontDist,
        shipPos.y + forward.y * frontDist + 0.35f,
        shipPos.z + forward.z * frontDist
    };
}

void PlayerVisualController::UpdateReticleAndAimAssist(Player& player,
                                                       const std::list<std::unique_ptr<Enemy>>& enemies,
                                                       ArmoredTrainBoss* boss,
                                                       float gameSpeed) {
    if (!player.reticle_) return;

    Vector3 playerWorldPos = player.GetWorldPosition();
    Vector3 reticleWorldPos = GetReticleWorldPosition(player);

    Vector3 aimDir = {
        reticleWorldPos.x - playerWorldPos.x,
        reticleWorldPos.y - playerWorldPos.y,
        reticleWorldPos.z - playerWorldPos.z
    };
    float aimLen = std::sqrtf(aimDir.x * aimDir.x + aimDir.y * aimDir.y + aimDir.z * aimDir.z);
    if (aimLen > 0.0001f) {
        aimDir.x /= aimLen;
        aimDir.y /= aimLen;
        aimDir.z /= aimLen;
    } else {
        aimDir = { 0.0f, 0.0f, 1.0f };
    }

    Enemy* bestEnemy = nullptr;
    ArmoredTrainBoss* bestBoss = nullptr;
    int bestCarriage = -1;
    Vector3 bestTargetPos = { 0.0f, 0.0f, 0.0f };
    float bestScore = 999999.0f;
    float bestProjDist = player.dynamicReticleDistance_;

    // 1. 通常敵のスキャン
    for (const auto& enemy : enemies) {
        if (!enemy || enemy->IsDead()) continue;

        Vector3 ePos = enemy->GetColliderCenter();
        Vector3 toE = { ePos.x - playerWorldPos.x, ePos.y - playerWorldPos.y, ePos.z - playerWorldPos.z };
        float projDist = toE.x * aimDir.x + toE.y * aimDir.y + toE.z * aimDir.z;

        if (projDist < 10.0f || projDist > 130.0f) continue;

        Vector3 closestPt = {
            playerWorldPos.x + aimDir.x * projDist,
            playerWorldPos.y + aimDir.y * projDist,
            playerWorldPos.z + aimDir.z * projDist
        };

        Vector3 diff = { ePos.x - closestPt.x, ePos.y - closestPt.y, ePos.z - closestPt.z };
        float offsetDist = std::sqrtf(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
        float thresholdRadius = 1.6f + projDist * 0.026f;

        if (offsetDist < thresholdRadius) {
            float score = offsetDist / thresholdRadius;
            if (score < bestScore) {
                bestScore = score;
                bestEnemy = enemy.get();
                bestBoss = nullptr;
                bestCarriage = -1;
                bestTargetPos = ePos;
                bestProjDist = projDist;
            }
        }
    }

    // 2. ボス（ArmoredTrainBoss）のスキャン
    if (boss && !boss->IsDefeated()) {
        int carriageCount = static_cast<int>(boss->GetCarriages().size());
        for (int cIdx = 0; cIdx < carriageCount; ++cIdx) {
            if (boss->IsCarriageDestroyed(cIdx)) continue;

            Vector3 bPos = boss->GetCarriagePosition(cIdx);
            Vector3 toB = { bPos.x - playerWorldPos.x, bPos.y - playerWorldPos.y, bPos.z - playerWorldPos.z };
            float projDist = toB.x * aimDir.x + toB.y * aimDir.y + toB.z * aimDir.z;

            if (projDist < 10.0f || projDist > 280.0f) continue;

            Vector3 closestPt = {
                playerWorldPos.x + aimDir.x * projDist,
                playerWorldPos.y + aimDir.y * projDist,
                playerWorldPos.z + aimDir.z * projDist
            };

            Vector3 diff = { bPos.x - closestPt.x, bPos.y - closestPt.y, bPos.z - closestPt.z };
            float offsetDist = std::sqrtf(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
            float thresholdRadius = 6.0f + projDist * 0.04f;

            if (offsetDist < thresholdRadius) {
                float score = offsetDist / thresholdRadius;
                if (score < bestScore) {
                    bestScore = score;
                    bestEnemy = nullptr;
                    bestBoss = boss;
                    bestCarriage = cIdx;
                    bestTargetPos = bPos;
                    bestProjDist = projDist;
                }
            }
        }
    }

    // 判定結果の更新
    if (bestEnemy || bestBoss) {
        player.isTargetInReticle_ = true;
        player.reticleHoverEnemy_ = bestEnemy;
        player.reticleHoverBoss_ = bestBoss;
        player.reticleHoverCarriage_ = bestCarriage;
        player.reticleHoverTargetPos_ = bestTargetPos;

        float frontMargin = (bestBoss != nullptr) ? 14.0f : 6.0f;
        float targetDist = std::clamp(bestProjDist - frontMargin, 20.0f, 220.0f);
        player.dynamicReticleDistance_ += (targetDist - player.dynamicReticleDistance_) * 0.35f * gameSpeed;

        if (!player.prevTargetInReticle_) {
            player.reticleSnapAnimTimer_ = 1.0f;
        }
    } else {
        player.isTargetInReticle_ = false;
        player.reticleHoverEnemy_ = nullptr;
        player.reticleHoverBoss_ = nullptr;
        player.reticleHoverCarriage_ = -1;

        player.dynamicReticleDistance_ += (45.0f - player.dynamicReticleDistance_) * 0.12f * gameSpeed;
    }

    if (player.reticleSnapAnimTimer_ > 0.0f) {
        player.reticleSnapAnimTimer_ -= 0.12f * gameSpeed;
        if (player.reticleSnapAnimTimer_ < 0.0f) player.reticleSnapAnimTimer_ = 0.0f;
    }

    float distScaleFactor = std::clamp(player.dynamicReticleDistance_ / 32.0f, 1.0f, 2.8f);

    if (player.isTargetInReticle_) {
        SetReticleColor(player, { 1.0f, 0.95f, 0.15f, 1.0f });

        float snapScale = 1.25f;
        if (player.reticleSnapAnimTimer_ > 0.0f) {
            snapScale = 0.88f + 0.37f * (1.0f - player.reticleSnapAnimTimer_);
        } else {
            static float pulsePhase = 0.0f;
            pulsePhase += 0.15f * gameSpeed;
            snapScale = 1.25f + 0.06f * std::sinf(pulsePhase);
        }

        Vector3 finalScale = {
            player.baseReticleScale_.x * distScaleFactor * snapScale,
            player.baseReticleScale_.y * distScaleFactor * snapScale,
            player.baseReticleScale_.z * distScaleFactor * snapScale
        };
        player.reticle_->SetScale(finalScale);
    } else {
        SetReticleColor(player, { 1.0f, 0.58f, 0.08f, 0.95f });
        Vector3 finalScale = {
            player.baseReticleScale_.x * distScaleFactor,
            player.baseReticleScale_.y * distScaleFactor,
            player.baseReticleScale_.z * distScaleFactor
        };
        player.reticle_->SetScale(finalScale);
    }

    player.prevTargetInReticle_ = player.isTargetInReticle_;
}

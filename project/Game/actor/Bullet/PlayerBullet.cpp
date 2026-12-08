#include "PlayerBullet.h"
#include "Game/Actor/Enemy/Enemy.h"
#include <algorithm>
#include <cmath>

using namespace KHEngine;

namespace {
// beam.obj のモデル空間 Z 範囲（-1.0 〜 +1.2）
constexpr float kBeamModelFront = 1.2f;
constexpr float kBeamModelBack = 1.0f;
constexpr float kBeamModelLength = kBeamModelFront + kBeamModelBack;

// 通常弾デフォルト見た目・当たり判定定数
constexpr Vector3 kDefaultBulletScale = { 2.0f, 2.0f, 10.0f };
constexpr Vector3 kDefaultTrailScale = { 1.4f, 1.4f, 14.0f };
constexpr Vector3 kDefaultColliderScale = { 3.6f, 3.6f, 7.5f };
constexpr Vector4 kDefaultBulletColor = { 0.55f, 0.05f, 1.0f, 1.0f };
constexpr Vector4 kDefaultTrailColor = { 0.42f, 0.02f, 0.85f, 0.75f };
constexpr Vector4 kDebugColliderColor = { 0.0f, 1.0f, 0.0f, 1.0f };
constexpr float kTrailLagFactor = 0.12f;
constexpr float kMinVisibleBeamLen = 0.02f;
constexpr float kMinWidthRatio = 0.45f;
constexpr float kWidthExpandScale = 1.5f;

// 弾道かすりアシスト定数
constexpr float kAssistMaxDistance = 75.0f;
constexpr float kAssistMinDot = 0.996f; // 約5度以内
constexpr float kAssistTurnStrength = 0.009f;
} // namespace

void PlayerBullet::Initialize(Object3dCommon* object3dCommon, const Vector3& position, const Vector3& velocity, Object3d* parent, Enemy* targetEnemy) {
    logicalPosition_ = position;
    previousPosition_ = position;
    velocity_ = velocity;
    targetEnemy_ = targetEnemy;
    traveledDistance_ = 0.0f;
    targetScale_ = kDefaultBulletScale;
    targetTrailScale_ = kDefaultTrailScale;
    
    // 進行方向への初期向きを計算
    float speed = std::sqrt(velocity_.x * velocity_.x + velocity_.y * velocity_.y + velocity_.z * velocity_.z);
    if (speed > 0.0001f) {
        rotation_.y = std::atan2(velocity_.x, velocity_.z);
        float xzLen = std::sqrt(velocity_.x * velocity_.x + velocity_.z * velocity_.z);
        rotation_.x = std::atan2(-velocity_.y, xzLen);
    }

    object_ = std::make_unique<Object3d>();
    object_->Initialize(object3dCommon);
    object_->SetModel("beam.obj"); // 専用レーザービームモデル
    object_->SetSelectLightings(Object3d::LightingMode::kNeonEmissive); // 純粋ネオン自己発光（白飛びを抑えて濃い発色を維持）
    object_->SetEnableLighting(false); // 自発光
    object_->SetColor(kDefaultBulletColor); // 濃いネオンパープル

    // 光の尾（ビームトレイル）の生成
    trailObject_ = std::make_unique<Object3d>();
    trailObject_->Initialize(object3dCommon);
    trailObject_->SetModel("beam.obj");
    trailObject_->SetSelectLightings(Object3d::LightingMode::kNeonEmissive);
    trailObject_->SetEnableLighting(false);
    trailObject_->SetColor(kDefaultTrailColor); // 濃い紫の残光トレイル

    colliderObject_ = std::make_unique<Object3d>();
    colliderObject_->Initialize(object3dCommon);
    colliderObject_->SetModel("collider_sphere_player.obj");
    colliderObject_->GetModel()->SetColor(kDebugColliderColor);
    colliderObject_->SetTranslate(logicalPosition_);
    colliderObject_->SetScale(kDefaultColliderScale); // 高速移動時のすり抜け防止しつつ適正サイズに調整

    UpdateVisualTransform();
}

void PlayerBullet::UpdateVisualTransform() {
    float speed = std::sqrt(velocity_.x * velocity_.x + velocity_.y * velocity_.y + velocity_.z * velocity_.z);
    Vector3 dir = { 0.0f, 0.0f, 1.0f };
    if (speed > 0.0001f) {
        dir = { velocity_.x / speed, velocity_.y / speed, velocity_.z / speed };
    }

    // 発射直後は累積飛行距離以内に収まるよう長さをクランプし、
    // モデルの先端を logicalPosition_ に揃えることで銃口より後方への突き抜けを完全に防止する
    const float fullLen = targetScale_.z * kBeamModelLength;
    const float curLen = (std::min)(fullLen, traveledDistance_);

    if (object_) {
        if (curLen <= kMinVisibleBeamLen) {
            object_->SetScale({ 0.001f, 0.001f, 0.001f });
            object_->SetTranslate(logicalPosition_);
        } else {
            const float curScaleZ = curLen / kBeamModelLength;
            const float widthRatio = std::clamp(curLen / (std::max)(1.0f, targetScale_.x * kWidthExpandScale), kMinWidthRatio, 1.0f);
            Vector3 visualPos = {
                logicalPosition_.x - dir.x * (kBeamModelFront * curScaleZ),
                logicalPosition_.y - dir.y * (kBeamModelFront * curScaleZ),
                logicalPosition_.z - dir.z * (kBeamModelFront * curScaleZ)
            };
            object_->SetScale({ targetScale_.x * widthRatio, targetScale_.y * widthRatio, curScaleZ });
            object_->SetTranslate(visualPos);
        }
        object_->SetRotation(rotation_);
        object_->Update();
    }

    if (trailObject_) {
        const float trailLag = speed * kTrailLagFactor;
        const float trailAvailable = traveledDistance_ - trailLag;
        const float trailFullLen = targetTrailScale_.z * kBeamModelLength;
        const float trailCurLen = (std::min)(trailFullLen, trailAvailable);

        if (trailCurLen <= kMinVisibleBeamLen) {
            trailObject_->SetScale({ 0.001f, 0.001f, 0.001f });
            trailObject_->SetTranslate(logicalPosition_);
        } else {
            const float trailScaleZ = trailCurLen / kBeamModelLength;
            const float widthRatio = std::clamp(trailCurLen / (std::max)(1.0f, targetTrailScale_.x * kWidthExpandScale), kMinWidthRatio, 1.0f);
            const float tipOffset = trailLag + kBeamModelFront * trailScaleZ;
            Vector3 trailPos = {
                logicalPosition_.x - dir.x * tipOffset,
                logicalPosition_.y - dir.y * tipOffset,
                logicalPosition_.z - dir.z * tipOffset
            };
            trailObject_->SetScale({ targetTrailScale_.x * widthRatio, targetTrailScale_.y * widthRatio, trailScaleZ });
            trailObject_->SetTranslate(trailPos);
        }
        trailObject_->SetRotation(rotation_);
        trailObject_->Update();
    }
}

void PlayerBullet::Update(float gameSpeed) {
    previousPosition_ = logicalPosition_;
    Vector3 pos = logicalPosition_;

    // 微弱な弾道アシスト（急カーブせず直進性を保ちつつ、微小角度・近中距離のみかすり補正）
    if (targetEnemy_ && !targetEnemy_->IsDead()) {
        Vector3 targetPos = targetEnemy_->GetColliderCenter();
        Vector3 toTarget = {
            targetPos.x - pos.x,
            targetPos.y - pos.y,
            targetPos.z - pos.z
        };

        float length = std::sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z);
        float speed = std::sqrt(velocity_.x * velocity_.x + velocity_.y * velocity_.y + velocity_.z * velocity_.z);

        // 距離75m以内、かつ進行方向から約5度以内の極微小なズレのみ（弾の勝手な急旋回を防止し、直進性を最優先）
        if (length > 0.0f && length < kAssistMaxDistance && speed > 0.0001f) {
            Vector3 curDir = { velocity_.x / speed, velocity_.y / speed, velocity_.z / speed };
            Vector3 targetDir = { toTarget.x / length, toTarget.y / length, toTarget.z / length };
            float dot = curDir.x * targetDir.x + curDir.y * targetDir.y + curDir.z * targetDir.z;

            if (dot > kAssistMinDot) { // 約5度以内の極小ズレのみ
                float homingStrength = kAssistTurnStrength * gameSpeed;
                velocity_.x += (targetDir.x * speed - velocity_.x) * homingStrength;
                velocity_.y += (targetDir.y * speed - velocity_.y) * homingStrength;
                velocity_.z += (targetDir.z * speed - velocity_.z) * homingStrength;

                float newLength = std::sqrt(velocity_.x * velocity_.x + velocity_.y * velocity_.y + velocity_.z * velocity_.z);
                if (newLength > 0.0f) {
                    velocity_.x = (velocity_.x / newLength) * speed;
                    velocity_.y = (velocity_.y / newLength) * speed;
                    velocity_.z = (velocity_.z / newLength) * speed;
                }
            }
        }
    }

    // 速度ベクトルに従って移動
    float moveX = velocity_.x * gameSpeed;
    float moveY = velocity_.y * gameSpeed;
    float moveZ = velocity_.z * gameSpeed;
    pos.x += moveX;
    pos.y += moveY;
    pos.z += moveZ;
    logicalPosition_ = pos;

    // 累積飛行距離による射程制限チェック
    traveledDistance_ += std::sqrt(moveX * moveX + moveY * moveY + moveZ * moveZ);
    if (traveledDistance_ >= maxDistance_) {
        isDead_ = true;
    }

    // 進行方向に向きを同期
    float curSpeed = std::sqrt(velocity_.x * velocity_.x + velocity_.y * velocity_.y + velocity_.z * velocity_.z);
    if (curSpeed > 0.0001f) {
        rotation_.y = std::atan2(velocity_.x, velocity_.z);
        float xzLen = std::sqrt(velocity_.x * velocity_.x + velocity_.z * velocity_.z);
        rotation_.x = std::atan2(-velocity_.y, xzLen);
    }

    // 寿命
    deathTimer_ -= gameSpeed;
    if (deathTimer_ <= 0.0f) {
        isDead_ = true;
    }

    UpdateVisualTransform();

    if (colliderObject_) {
        colliderObject_->SetTranslate(logicalPosition_);
        colliderObject_->Update();
    }
}

void PlayerBullet::Draw() {
    // トレイルを先に描画し、メインビームを前面に重ねる
    if (trailObject_) {
        trailObject_->Draw();
    }
    if (object_) {
        object_->Draw();
    }
}

void PlayerBullet::DrawCollider() {
    if (colliderObject_) {
        colliderObject_->Draw();
    }
}

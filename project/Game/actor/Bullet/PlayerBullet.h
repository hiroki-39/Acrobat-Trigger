#pragma once
#include "BaseBullet.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>

class Enemy;

/// <summary>
/// プレイヤーが発射する通常弾・拡散弾・チャージ弾などの挙動と描画を管理するクラス。
/// </summary>
class PlayerBullet : public BaseBullet {
public:
    /// <summary>
    /// 初期化
    /// </summary>
    void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& position, const KHEngine::Vector3& velocity, KHEngine::Object3d* parent, Enemy* targetEnemy = nullptr);

    /// <summary>
    /// 更新
    /// </summary>
    void Update(float gameSpeed = 1.0f) override;

    void Update3DObjectOnly() override {
        if (object_) object_->Update();
        if (trailObject_) trailObject_->Update();
    }

    /// <summary>
    /// 描画
    /// </summary>
    void Draw() override;

    void DrawCollider() override;

    // デッドフラグ
    bool IsDead() const override { return isDead_; }

    const KHEngine::Vector3& GetPosition() const override { return logicalPosition_; }
    const KHEngine::Vector3& GetPreviousPosition() const override { return previousPosition_; }
    const KHEngine::Vector3& GetVelocity() const { return velocity_; }

    void OnCollision() override {
        if (isPenetrating_) {
            penetrationCount_--;
            if (penetrationCount_ <= 0) {
                isDead_ = true;
            }
        } else {
            isDead_ = true;
        }
    }

    // 威力・貫通・射程・外見カスタマイズ
    float GetDamage() const { return damage_; }
    void SetDamage(float dmg) { damage_ = dmg; }

    float GetMaxDistance() const { return maxDistance_; }
    void SetMaxDistance(float maxDist) { maxDistance_ = maxDist; }

    bool IsPenetrating() const { return isPenetrating_; }
    void SetPenetrating(bool penetrating, int maxPenetrations = 5) {
        isPenetrating_ = penetrating;
        penetrationCount_ = maxPenetrations;
    }

    void SetBulletScale(const KHEngine::Vector3& scale) {
        targetScale_ = scale;
        targetTrailScale_ = { scale.x * 0.8f, scale.y * 0.8f, scale.z * 1.3f };
        if (colliderObject_) colliderObject_->SetScale({ scale.x * 2.8f, scale.y * 2.8f, scale.z * 0.8f });
        UpdateVisualTransform();
    }

    void SetBulletColor(const KHEngine::Vector4& color) {
        if (object_) object_->SetColor(color);
        if (trailObject_) trailObject_->SetColor({ color.x, color.y, color.z, color.w * 0.5f });
    }

private:
    /// <summary>
    /// 発射直後にビーム後端が銃口より後方（自機モデル側）へはみ出さないよう、
    /// 累積飛行距離に応じて見た目スケールと配置オフセットを更新する
    /// </summary>
    void UpdateVisualTransform();

    std::unique_ptr<KHEngine::Object3d> object_ = nullptr; // 高エネルギーレーザービーム本体
    std::unique_ptr<KHEngine::Object3d> trailObject_ = nullptr; // 光の尾（ビームトレイル）
    std::unique_ptr<KHEngine::Object3d> colliderObject_ = nullptr;
    KHEngine::Vector3 logicalPosition_ = { 0.0f, 0.0f, 0.0f }; // 当たり判定・弾道計算用の基準位置（弾先端）
    KHEngine::Vector3 velocity_ = { 0.0f, 0.0f, 1.5f }; // 速度ベクトル
    KHEngine::Vector3 rotation_ = { 0.0f, 0.0f, 0.0f }; // 進行方向への向き
    KHEngine::Vector3 previousPosition_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 targetScale_ = { 2.0f, 2.0f, 10.0f };      // メインビームの目標スケール
    KHEngine::Vector3 targetTrailScale_ = { 1.4f, 1.4f, 14.0f }; // トレイルの目標スケール
    bool isDead_ = false;
    float deathTimer_ = 180.0f; // 寿命（フレーム）
    float traveledDistance_ = 0.0f; // 累積飛行距離
    float maxDistance_ = 200.0f;    // 最大射程距離 (m)
    Enemy* targetEnemy_ = nullptr;

    float damage_ = 1.0f;
    bool isPenetrating_ = false;
    int penetrationCount_ = 1;
};

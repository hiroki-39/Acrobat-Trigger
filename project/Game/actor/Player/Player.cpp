#include "Player.h"
#include "PlayerSettings.h"
#include "PlayerVisualController.h"
#include "PlayerModularParts.h"
#include "Game/Actor/Bullet/PlayerMissile.h"
#include "Game/Actor/Enemy/ArmoredTrainBoss.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include "KHEngine/Debug/Imgui/ImGuiManager.h"
#include "externals/nlohmann/json.hpp"
#include <fstream>
#include <algorithm>
#include "Game/Actor/Enemy/Enemy.h"
#include "KHEngine/Graphics/3d/Particle/ParticleManager.h"
#include "KHEngine/Sound/Core/SoundManager.h"

using namespace KHEngine;

namespace {
// プレイヤー被弾・地形衝突・演出の定数群
constexpr int kEnemyHitDamage = 1000;
constexpr int kTerrainBodyDamage = 1000;
constexpr int kTerrainWingDamage = 500;
constexpr float kEnemyHitInvincibilityFrames = 60.0f;
constexpr float kTerrainHitInvincibilityFrames = 45.0f;
constexpr float kFrameDeltaSec = 1.0f / 60.0f;
constexpr float kCameraPunchStiffness = 180.0f;
constexpr float kCameraPunchDamping = 14.0f;
constexpr float kCameraPunchStopAngle = 0.0005f;
constexpr float kCameraPunchStopVelocity = 0.002f;
constexpr float kAccessorySpinSpeed = 0.05f;
constexpr Vector4 kDamageFlashColor = { 1.45f, 0.12f, 0.28f, 1.0f };
constexpr Vector4 kDefaultBodyColor = { 1.0f, 1.0f, 1.0f, 1.0f };
} // namespace

void Player::Initialize(Object3dCommon* object3dCommon, uint32_t skyboxTexIndex) {
    // プレイヤーと関連オブジェクトの初期化
    object3dCommon_ = object3dCommon;
    input_ = EngineServices::GetInstance()->GetInput();
    isInputEnabled_ = true;

    skyboxTexIndex_ = skyboxTexIndex;

    // プレイヤー本体のモデル設定（タイトルシーンのサイバー機体と完全に統一）
    object_ = std::make_unique<Object3d>();
    object_->Initialize(object3dCommon);
    object_->SetModel(modelName_);
    color_ = { 1.0f, 1.0f, 1.0f, 1.0f }; // タイトルシーンと同一のクリアホワイト（シェーダー発色を完全再現）
    object_->SetColor(color_);
    object_->SetSelectLightings(Object3d::LightingMode::kPlayerCyber); // サイバー仮想空間自機シェーダー（ホログラム装甲・ネオンパネル・ネオンリム発光）
    object_->SetEnvironmentTextureIndex(skyboxTexIndex);
    object_->SetEnvironmentCoefficient(0.0f); // ホログラム発光を純粋に保つため環境反射オフ
    object_->SetEnableLighting(true);
    object_->SetScale(playerScale_);
     
    // 奥側のレティクル（敵追従照準枠）設定
    reticle_ = std::make_unique<Object3d>();
    reticle_->Initialize(object3dCommon);
    reticle_->SetModel("crossHair.obj");
    reticleColor_ = { 1.0f, 0.58f, 0.08f, 0.95f }; 
    reticle_->SetColor(reticleColor_);
    reticle_->SetEnvironmentTextureIndex(skyboxTexIndex);
    reticle_->SetEnvironmentCoefficient(0.0f);
    reticle_->SetEnableLighting(false);
    reticle_->SetSelectLightings(Object3d::LightingMode::kNone);
    baseReticleScale_ = Vector3(1.6f, 1.6f, 1.6f);
    dynamicReticleDistance_ = 45.0f; // 俊敏な照準追従を実現する標準距離45m
    reticle_->SetScale(baseReticleScale_);
    
    // 手前側のレティクル（自機前方の赤丸ビルボード・銃口ポインタ）設定
    frontReticle_ = std::make_unique<Object3d>();
    frontReticle_->Initialize(object3dCommon);
    frontReticle_->SetModel("frontReticle.obj");
    frontReticle_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    frontReticle_->SetEnvironmentTextureIndex(skyboxTexIndex);
    frontReticle_->SetEnvironmentCoefficient(0.0f);
    frontReticle_->SetEnableLighting(false);
    frontReticle_->SetSelectLightings(Object3d::LightingMode::kNone);
    frontReticle_->SetScale(Vector3(1.2f, 1.2f, 1.2f)); 
    
    reticlePosition_ = { 0.0f, 0.0f, 45.0f }; 

    
    if (auto pp = EngineServices::GetInstance()->GetPostProcess()) {
        pp->SetEffectActive("Grayscale", false);
    }
    
    ModelManager::GetInstance()->LoadModel("collider_cube_player.obj");
    colliderObject_ = std::make_unique<Object3d>();
    colliderObject_->Initialize(object3dCommon);
    colliderObject_->SetModel("collider_cube_player.obj"); 
    colliderObject_->GetModel()->SetColor({ 0.0f, 1.0f, 0.0f, 1.0f }); 
    colliderObject_->SetEnvironmentCoefficient(0.0f);
    colliderObject_->SetEnableLighting(false);
    colliderObject_->SetScale(colliderSize_); 

    
    ModelManager::GetInstance()->LoadModel("missile.obj");
    ModelManager::GetInstance()->LoadModel("RockOn.obj");
    for (int i = 0; i < kMaxMissiles; ++i) {
        mountedMissiles_[i] = std::make_unique<Object3d>();
        mountedMissiles_[i]->Initialize(object3dCommon);
        mountedMissiles_[i]->SetModel("missile.obj");
        mountedMissiles_[i]->SetColor({ 0.15f, 0.92f, 1.0f, 1.0f });
        mountedMissiles_[i]->SetEnvironmentCoefficient(0.0f);
        mountedMissiles_[i]->SetEnableLighting(true);
        mountedMissiles_[i]->SetSelectLightings(Object3d::LightingMode::kWeaponMissileCyber);
        mountedMissiles_[i]->SetParent(object_.get());
        float xOffset = 0.0f;
        float yOffset = -0.2f;
        float zOffset = 0.0f;
        if (i == 0) { xOffset = -1.5f; yOffset = -0.2f; zOffset = 0.0f; } 
        else if (i == 1) { xOffset = 1.5f; yOffset = -0.2f; zOffset = 0.0f; } 
        else if (i == 2) { xOffset = -2.8f; yOffset = -0.2f; zOffset = 0.0f; } 
        else if (i == 3) { xOffset = 2.8f; yOffset = -0.2f; zOffset = 0.0f; } 
        else if (i == 4) { xOffset = -2.0f; yOffset = -0.35f; zOffset = -0.8f; } 
        else if (i == 5) { xOffset = 2.0f; yOffset = -0.35f; zOffset = -0.8f; } 
        else if (i == 6) { xOffset = -3.4f; yOffset = -0.35f; zOffset = -0.8f; } 
        else if (i == 7) { xOffset = 3.4f; yOffset = -0.35f; zOffset = -0.8f; } 
        
        mountedMissiles_[i]->SetTranslate({xOffset, yOffset, zOffset});
        mountedMissiles_[i]->SetScale({1.0f, 1.0f, 1.0f}); 
        
        lockOnReticles_[i] = std::make_unique<Object3d>();
        lockOnReticles_[i]->Initialize(object3dCommon);
        lockOnReticles_[i]->SetModel("RockOn.obj");
        lockOnReticles_[i]->GetModel()->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
        lockOnReticles_[i]->SetScale({0.001f, 0.001f, 0.001f}); 
        lockOnReticles_[i]->SetEnableLighting(false);
        
        mountedMissiles_[i]->Update();
        lockOnReticles_[i]->Update();
    }

    // 接地マーカー（プロジェクションシャドウ）の初期化
    ModelManager::GetInstance()->LoadModel("ground_marker.obj");
    groundMarkerObject_ = std::make_unique<Object3d>();
    groundMarkerObject_->Initialize(object3dCommon);
    groundMarkerObject_->SetModel("ground_marker.obj");
    groundMarkerObject_->SetEnableLighting(false);
    groundMarkerObject_->SetSelectLightings(Object3d::LightingMode::kNone);
    groundMarkerObject_->SetColor({ 0.0f, 0.90f, 1.0f, 0.85f });
    groundMarkerObject_->SetScale({ 2.2f, 1.0f, 2.2f });

    // ツインバーニア（推進噴射炎コーン）の初期化
    ModelManager::GetInstance()->LoadModel("vernier_cone.obj");
    vernierLeft_ = std::make_unique<Object3d>();
    vernierLeft_->Initialize(object3dCommon);
    vernierLeft_->SetModel("vernier_cone.obj");
    vernierLeft_->SetParent(object_.get());
    vernierLeft_->SetTranslate({ -0.55f, -0.05f, -1.85f });
    vernierLeft_->SetScale({ 0.45f, 0.45f, 1.2f });
    vernierLeft_->SetEnableLighting(false);
    vernierLeft_->SetSelectLightings(Object3d::LightingMode::kNone);
    vernierLeft_->SetColor({ 0.35f, 0.90f, 1.0f, 0.95f });

    vernierRight_ = std::make_unique<Object3d>();
    vernierRight_->Initialize(object3dCommon);
    vernierRight_->SetModel("vernier_cone.obj");
    vernierRight_->SetParent(object_.get());
    vernierRight_->SetTranslate({ 0.55f, -0.05f, -1.85f });
    vernierRight_->SetScale({ 0.45f, 0.45f, 1.2f });
    vernierRight_->SetEnableLighting(false);
    vernierRight_->SetSelectLightings(Object3d::LightingMode::kNone);
    vernierRight_->SetColor({ 0.35f, 0.90f, 1.0f, 0.95f });

    vernierLeft_->Update();
    vernierRight_->Update();

    // ロール回避残像（ワイヤーフレーム アフターイメージ）オブジェクトプール初期化
    for (int i = 0; i < kMaxAfterImages; ++i) {
        rollAfterImages_[i].object = std::make_unique<Object3d>();
        rollAfterImages_[i].object->Initialize(object3dCommon);
        rollAfterImages_[i].object->SetModel(modelName_);
        rollAfterImages_[i].object->SetColor({ 0.15f, 0.85f, 1.0f, 0.0f });
        rollAfterImages_[i].active = false;
        rollAfterImages_[i].lifeTimer = 0.0f;
    }

    // 共有モデル player.obj 本体のマテリアルカラーを不透明ホワイトに完全リセット
    if (auto pModel = ModelManager::GetInstance()->FindModel(modelName_)) {
        pModel->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
    }
    object_->SetColor(color_);

    // モジュラーパーツ（胴体・左右翼・破損ワイヤーフレーム・部位別コライダー）の初期化
    InitializeModularParts();

    SetPowerUpLevel(0);
    ResetBoost();

    // 武器管理システム（メモリシステム）の初期化
    weaponManager_.Initialize(this, object3dCommon);
}

void Player::ClearVisualEffects() {
    damageEffectTimer_ = 0.0f;
    damageFlashTimer_ = 0.0f;
    cameraPunchAngle_ = 0.0f;
    cameraPunchVelocity_ = 0.0f;
    isDamageFlashing_ = false;
    hasPendingDamageVfx_ = false;
    pendingWingVfxEvents_.clear();
    pendingWeaponTransformEvents_.clear();
    pendingWeaponPurgeEvents_.clear();
    weaponTransformAnim_.active = false;
    weaponTransformAnim_.hasSwitchedModel = false;
    weaponTransformAnim_.timer = 0.0f;
    weaponTransformAnim_.emitAccum = 0.0f;
    invincibilityTimer_ = 0.0f;
    isRolling_ = false;
    rollTimer_ = 0.0f;
    isBoosting_ = false;
    rollAfterImageSpawnTimer_ = 0.0f;
    for (int i = 0; i < kMaxAfterImages; ++i) {
        rollAfterImages_[i].active = false;
        rollAfterImages_[i].lifeTimer = 0.0f;
    }
    weaponManager_.ClearVfx();
}

void Player::TriggerDamageFeedback(const Vector3* hitPos) {
    damageEffectTimer_ = 0.35f;
    damageFlashTimer_ = 0.15f;
    isDamageFlashing_ = true;
    // カメラロールを ±4度 (約 0.07 rad) 弾く
    float sign = ((std::rand() % 2) == 0) ? 1.0f : -1.0f;
    cameraPunchAngle_ = sign * 0.07f;
    cameraPunchVelocity_ = sign * 0.35f;

    hasPendingDamageVfx_ = true;
    pendingDamageHitPos_ = hitPos ? *hitPos : GetWorldPosition();
}

// プレイヤー被弾時の処理
void Player::OnCollision(const Vector3* hitPos) {
    if (isGodMode_ || invincibilityTimer_ > 0.0f || isDead_ || isRolling_ || isCutsceneActive_ || isExecutionMode_) return; 
    
    hp_ -= kEnemyHitDamage;
    TriggerDamageFeedback(hitPos);
    // 被弾しても強化状態（ダブルショット）は維持する
    if (hp_ <= 0) {
        isDead_ = true;
    } else {
        invincibilityTimer_ = kEnemyHitInvincibilityFrames;
    }
}

// 地形・壁との衝突およびノックバック（はじかれ）処理
// メッシュコリジョンで得たワールド法線・めり込み深さを受け取り、
// レールシューターの移動空間（カメラローカルXY平面）へ射影して安全な押し戻しとノックバックを行う
bool Player::OnTerrainCollision(const Vector3& worldNormal, float penetrationDepth, Object3d* parentCamera, const Vector3* hitPoint, PlayerPart hitPart) {
    if (isDead_) return false;

    // ワールド法線をカメラのローカル空間（X:左右, Y:上下, Z:前後）に変換
    // カメラが傾いたりカーブを曲がったりしていても、常に画面基準の左右上下に正しく弾くため
    Vector3 localNormal = worldNormal;
    if (parentCamera) {
        const Matrix4x4& cMat = parentCamera->GetmatWorld();
        localNormal.x = worldNormal.x * cMat.m[0][0] + worldNormal.y * cMat.m[0][1] + worldNormal.z * cMat.m[0][2];
        localNormal.y = worldNormal.x * cMat.m[1][0] + worldNormal.y * cMat.m[1][1] + worldNormal.z * cMat.m[1][2];
        localNormal.z = worldNormal.x * cMat.m[2][0] + worldNormal.y * cMat.m[2][1] + worldNormal.z * cMat.m[2][2];
        float len = std::sqrt(localNormal.x * localNormal.x + localNormal.y * localNormal.y + localNormal.z * localNormal.z);
        if (len > 0.0001f) {
            localNormal.x /= len;
            localNormal.y /= len;
            localNormal.z /= len;
        }
    }

    // 衝突点から自機中心へのベクトル（もし渡されていればカメラ空間へ変換）
    Vector3 hitOffsetLocal = { 0.0f, 0.0f, 0.0f };
    bool hasHitOffset = false;
    if (hitPoint && parentCamera) {
        OBB myOBB = GetWorldOBB();
        Vector3 diffWorld = { myOBB.center.x - hitPoint->x, myOBB.center.y - hitPoint->y, myOBB.center.z - hitPoint->z };
        const Matrix4x4& cMat = parentCamera->GetmatWorld();
        hitOffsetLocal.x = diffWorld.x * cMat.m[0][0] + diffWorld.y * cMat.m[0][1] + diffWorld.z * cMat.m[0][2];
        hitOffsetLocal.y = diffWorld.x * cMat.m[1][0] + diffWorld.y * cMat.m[1][1] + diffWorld.z * cMat.m[1][2];
        hitOffsetLocal.z = diffWorld.x * cMat.m[2][0] + diffWorld.y * cMat.m[2][1] + diffWorld.z * cMat.m[2][2];
        hasHitOffset = true;
    }

    // 移動制限枠（画面端）の空きスペース状況を計算
    constexpr float kBorderMargin = 2.5f; // 枠端と判定する安全マージン
    float spaceLeft = logicalPosition_.x - (-playerLimitX_);
    float spaceRight = playerLimitX_ - logicalPosition_.x;
    float spaceDown = logicalPosition_.y - playerLimitYMin_;
    float spaceUp = playerLimitYMax_ - logicalPosition_.y;

    // 弾き出し（押し出し・スライド）方向の決定
    float pushDirX = localNormal.x;
    float pushDirY = localNormal.y;
    float pushScale = 1.0f;

    // 正面衝突判定（壁の法線が手前・カメラ向きを向いており、Z方向への突入である場合）
    bool isHeadOn = (localNormal.z < -0.2f);
    if (isHeadOn) {
        pushScale = 1.6f; // 正面激突時は建物から素早く脱出できるように押し出し力を強化

        // 水平方向（左右）の弾き先決定
        float desiredX = 0.0f;
        if (hasHitOffset && std::abs(hitOffsetLocal.x) > 0.15f) {
            desiredX = (hitOffsetLocal.x > 0.0f) ? 1.0f : -1.0f;
        } else if (std::abs(localNormal.x) > 0.15f) {
            desiredX = (localNormal.x > 0.0f) ? 1.0f : -1.0f;
        } else {
            // 中心に近い場合は、より移動スペースが広く空いている方へ逃げる
            desiredX = (spaceRight >= spaceLeft) ? 1.0f : -1.0f;
        }

        // 【移動範囲外対策】弾き先が枠外になりそうな場合は逆方向へ反転
        if (desiredX > 0.0f && spaceRight < kBorderMargin) {
            desiredX = -1.0f; // 右が壁なら左へ
        } else if (desiredX < 0.0f && spaceLeft < kBorderMargin) {
            desiredX = 1.0f;  // 左が壁なら右へ
        }

        // 垂直方向（上下）の弾き先決定
        float desiredY = 0.0f;
        if (hasHitOffset && std::abs(hitOffsetLocal.y) > 0.15f) {
            desiredY = (hitOffsetLocal.y > 0.0f) ? 1.0f : -1.0f;
        } else if (std::abs(localNormal.y) > 0.15f) {
            desiredY = (localNormal.y > 0.0f) ? 1.0f : -1.0f;
        } else {
            // 基本は地面激突を避けて上空へ弾く
            desiredY = 1.0f;
        }

        // 【移動範囲外対策】上下の枠外チェック
        if (desiredY < 0.0f && spaceDown < kBorderMargin) {
            desiredY = 1.0f; // 下が地面なら上へ反転
        } else if (desiredY > 0.0f && spaceUp < kBorderMargin) {
            desiredY = -1.0f; // 天井なら下へ
        }

        pushDirX = desiredX;
        pushDirY = desiredY;
    } else {
        // 斜め・側面壁の場合の移動範囲外対策
        if (pushDirX > 0.0f && spaceRight < kBorderMargin) {
            pushDirX = 0.0f;
        } else if (pushDirX < 0.0f && spaceLeft < kBorderMargin) {
            pushDirX = 0.0f;
        }
        if (pushDirY < 0.0f && spaceDown < kBorderMargin) {
            pushDirY = 0.0f;
        } else if (pushDirY > 0.0f && spaceUp < kBorderMargin) {
            pushDirY = 0.0f;
        }
    }

    // 押し出し方向ベクトルの正規化
    float dirLen = std::sqrt(pushDirX * pushDirX + pushDirY * pushDirY);
    if (dirLen > 0.0001f) {
        pushDirX /= dirLen;
        pushDirY /= dirLen;
    } else {
        // 逃げ場がない場合は安全な上空（+Y）方向をデフォルトとする
        pushDirX = 0.0f;
        pushDirY = 1.0f;
    }

    // めり込み押し戻しの適用（板や建物の厚みを確実に一発で脱出できるよう最低脱出量を確保）
    constexpr float kMinEscapePush = 1.6f;
    float basePenetration = (std::max)(penetrationDepth + terrainPushMargin_, kMinEscapePush);
    float clampedPenetration = (std::min)(basePenetration, 3.0f);
    float pushAmount = clampedPenetration * pushScale;

    // 自機位置の押し戻し
    logicalPosition_.x += pushDirX * pushAmount;
    logicalPosition_.y += pushDirY * pushAmount;

    // 【最重要】レティクルも自機と全く同じ量だけ外側へ押し出す！
    // （レティクルが建物内に残っていると自機がゴム紐のように引き戻されてしまう現象を完全に遮断）
    reticlePosition_.x += pushDirX * pushAmount;
    reticlePosition_.y += pushDirY * pushAmount;

    // 【最重要】移動制限枠（playerLimitX_, playerLimitYMin_, playerLimitYMax_）内に厳格にクランプ
    logicalPosition_.x = std::clamp(logicalPosition_.x, -playerLimitX_, playerLimitX_);
    logicalPosition_.y = std::clamp(logicalPosition_.y, playerLimitYMin_, playerLimitYMax_);
    reticlePosition_.x = std::clamp(reticlePosition_.x, -playerLimitX_ * 1.05f, playerLimitX_ * 1.05f);
    reticlePosition_.y = std::clamp(reticlePosition_.y, playerLimitYMin_ * 1.05f, playerLimitYMax_ * 1.05f);

    // 障害物方向へのスティック入力を一時遮断（ノックバック中の再突入をブロック）
    terrainBlockTimer_ = 14.0f;
    terrainBlockDir_ = { -pushDirX, -pushDirY };

    // 速度（慣性）の制御: 壁へ向かう速度成分を完全に打ち消す
    float velDot = velocity_.x * pushDirX + velocity_.y * pushDirY;
    if (velDot < 0.0f) {
        velocity_.x -= velDot * pushDirX;
        velocity_.y -= velDot * pushDirY;
    }

    // 衝突中は外側への反発速度（ノックバック）を付与
    velocity_.x += pushDirX * (terrainKnockbackPower_ * 1.5f);
    velocity_.y += pushDirY * (terrainKnockbackPower_ * 1.5f);

    // 枠端に到達している方向の速度はゼロにリセット
    if (logicalPosition_.x <= -playerLimitX_ + 0.1f && velocity_.x < 0.0f) velocity_.x = 0.0f;
    if (logicalPosition_.x >= playerLimitX_ - 0.1f && velocity_.x > 0.0f) velocity_.x = 0.0f;
    if (logicalPosition_.y <= playerLimitYMin_ + 0.1f && velocity_.y < 0.0f) velocity_.y = 0.0f;
    if (logicalPosition_.y >= playerLimitYMax_ - 0.1f && velocity_.y > 0.0f) velocity_.y = 0.0f;

    // 翼部位への接触時は2段階の翼破損ダメージを適用（1回目: 損傷警告 → 2回目: 破損）
    bool wingDamaged = false;
    if (hitPart == PlayerPart::kLeftWing || hitPart == PlayerPart::kRightWing) {
        wingDamaged = DamageWing(hitPart, hitPoint);
    }

    // ダメージ＆無敵時間（処刑モード・カットシーン中は地形ダメージも完全無敵）
    bool causedDamage = wingDamaged;
    if (!isGodMode_ && !isExecutionMode_ && !isCutsceneActive_ && invincibilityTimer_ <= 0.0f) {
        int terrainDamage = (hitPart == PlayerPart::kBody) ? kTerrainBodyDamage : kTerrainWingDamage;
        hp_ -= terrainDamage;
        TriggerDamageFeedback(hitPoint);
        if (hp_ <= 0) {
            isDead_ = true;
        } else {
            invincibilityTimer_ = kTerrainHitInvincibilityFrames;
        }
        causedDamage = true;
    }

    // 位置更新を即時3Dオブジェクトに反映
    Update3DObjectOnly();

    return causedDamage;
}

void Player::GetPartLocalBox(PlayerPart part, Vector3& outLocalOffset, Vector3& outSize) const {
    PlayerModularParts::GetPartLocalBox(*this, part, outLocalOffset, outSize);
}

OBB Player::GetPartWorldOBB(PlayerPart part) const {
    return PlayerModularParts::GetPartWorldOBB(*this, part);
}

std::vector<Player::PartOBB> Player::GetActivePartOBBs() const {
    return PlayerModularParts::GetActivePartOBBs(*this);
}

void Player::SetColliderColor(const Vector4& color) {
    PlayerModularParts::SetColliderColor(*this, color);
}

void Player::InitializeModularParts() {
    PlayerModularParts::Initialize(*this);
}

void Player::ApplyModularPartModels() {
    PlayerModularParts::ApplyPartModels(*this);
}

void Player::SetModularPartModels(const std::string& bodyModel, const std::string& leftWingModel, const std::string& rightWingModel) {
    PlayerModularParts::SetModularPartModels(*this, bodyModel, leftWingModel, rightWingModel);
}

void Player::SetWingModels(const std::string& leftWingModel, const std::string& rightWingModel) {
    PlayerModularParts::SetWingModels(*this, leftWingModel, rightWingModel);
}

void Player::SetWeaponAttachmentModels(const std::string& bodyWeaponModel, const std::string& leftTipModel, const std::string& rightTipModel) {
    PlayerModularParts::SetWeaponAttachmentModels(*this, bodyWeaponModel, leftTipModel, rightTipModel);
}

void Player::SyncWeaponPartModels() {
    PlayerModularParts::SyncWeaponPartModels(*this);
}

Vector4 Player::GetMemoryWeaponColor(MemoryType type) const {
    return PlayerModularParts::GetMemoryWeaponColor(*this, type);
}

void Player::StartWeaponTransformAnim(MemoryType targetType) {
    PlayerModularParts::StartWeaponTransformAnim(*this, targetType);
}

void Player::EquipMemory(MemoryType type) {
    PlayerModularParts::EquipMemory(*this, type);
}

void Player::PurgeMemory() {
    PlayerModularParts::PurgeMemory(*this);
}

Vector3 Player::GetWingRootWorldPosition(int wingIndex) const {
    return PlayerModularParts::GetWingRootWorldPosition(*this, wingIndex);
}

bool Player::DamageWing(PlayerPart wingPart, const Vector3* hitPos) {
    return PlayerModularParts::DamageWing(*this, wingPart, hitPos);
}

void Player::RepairWings() {
    PlayerModularParts::RepairWings(*this);
}

void Player::SetColor(const Vector4& color) {
    PlayerModularParts::SetColor(*this, color);
}

void Player::SetSelectLightings(int32_t mode) {
    PlayerModularParts::SetSelectLightings(*this, mode);
}

void Player::UpdateModularWingObjectsAndColliders(float gameSpeed) {
    PlayerModularParts::Update(*this, gameSpeed);
}
// 自機の現在のワールド姿勢・位置から当たり判定用のOBBを構築して返す
OBB Player::GetWorldOBB() const {
    Object3d* targetObj = colliderObject_ ? colliderObject_.get() : object_.get();
    if (!targetObj) {
        return CollisionMath::CreateOBB(logicalPosition_, colliderSize_, Matrix4x4::Identity());
    }

    const Matrix4x4& wMat = targetObj->GetmatWorld();
    Vector3 pWorldPos = { wMat.m[3][0], wMat.m[3][1], wMat.m[3][2] };

    // ワールド行列の左上3x3にはスケール成分も含まれているため、各軸ベクトルを正規化して純粋な回転基底を取り出す
    Matrix4x4 rotMat = wMat;
    for (int i = 0; i < 3; ++i) {
        float len = std::sqrt(rotMat.m[i][0] * rotMat.m[i][0] + rotMat.m[i][1] * rotMat.m[i][1] + rotMat.m[i][2] * rotMat.m[i][2]);
        if (len > 0.0001f) {
            rotMat.m[i][0] /= len;
            rotMat.m[i][1] /= len;
            rotMat.m[i][2] /= len;
        }
    }

    return CollisionMath::CreateOBB(pWorldPos, colliderSize_, rotMat);
}

// プレイヤーの毎フレームの更新処理
void Player::Update(std::list<std::unique_ptr<PlayerBullet>>& bullets, std::list<std::unique_ptr<PlayerMissile>>& missiles, const std::list<std::unique_ptr<Enemy>>& enemies, Object3d* parentCamera, float gameSpeed, ArmoredTrainBoss* boss) {
    if (isCutsceneActive_) {
        prevLogicalPosition_ = logicalPosition_;
        logicalPosition_ = cutscenePos_;
        baseRotation_ = cutsceneRot_;
        velocity_ = { 0.0f, 0.0f };
        Update3DObjectOnly();
        return;
    }

    prevLogicalPosition_ = logicalPosition_;
    Move(gameSpeed);
    UpdateReticleAndAimAssist(enemies, boss, gameSpeed);
    if (!isExecutionMode_) {
        weaponManager_.Update(gameSpeed, enemies, boss, parentCamera);
        // 手動パージ・弾切れイベントを検知して3Dパーツ分離演出を積む
        PlayerModularParts::ProcessWeaponPurgeEvents(*this);
        // 弾切れやパージで装備武器が変わった場合、胴体武器・翼端モデルを自動同期（換装アニメ中は待機）
        if (!weaponTransformAnim_.active && weaponManager_.GetCurrentType() != lastAppliedWeaponModelType_) {
            SyncWeaponPartModels();
        }
    }
    Attack(bullets, missiles, enemies, parentCamera, gameSpeed, boss);

    if (invincibilityTimer_ > 0.0f) {
        invincibilityTimer_ -= gameSpeed;
    }

    // 被弾サイバーパンク演出タイマー＆カメラパンチ（バネ減衰）＆瞬間赤フラッシュ更新
    const float dtSec = kFrameDeltaSec * gameSpeed;
    if (damageEffectTimer_ > 0.0f) {
        damageEffectTimer_ = (std::max)(0.0f, damageEffectTimer_ - dtSec);
    }
    if (damageFlashTimer_ > 0.0f) {
        damageFlashTimer_ = (std::max)(0.0f, damageFlashTimer_ - dtSec);
        if (object_) {
            object_->SetColor(kDamageFlashColor);
        }
    } else if (isDamageFlashing_) {
        isDamageFlashing_ = false;
        if (object_) {
            object_->SetColor(kDefaultBodyColor);
        }
    }
    if (std::abs(cameraPunchAngle_) > 0.0001f || std::abs(cameraPunchVelocity_) > 0.0001f) {
        float accel = -kCameraPunchStiffness * cameraPunchAngle_ - kCameraPunchDamping * cameraPunchVelocity_;
        cameraPunchVelocity_ += accel * dtSec;
        cameraPunchAngle_ += cameraPunchVelocity_ * dtSec;
        if (std::abs(cameraPunchAngle_) < kCameraPunchStopAngle && std::abs(cameraPunchVelocity_) < kCameraPunchStopVelocity) {
            cameraPunchAngle_ = 0.0f;
            cameraPunchVelocity_ = 0.0f;
        }
    }

    object_->Update();
    
    if (accessory_) {
        Quaternion qRot = Quaternion::Multiply(
            Quaternion::FromAxisAngle({ 0.0f, 1.0f, 0.0f }, kAccessorySpinSpeed * gameSpeed),
            accessory_->GetRotationQuaternion()
        );
        accessory_->SetRotationQuaternion(qRot);
        accessory_->Update();
    }
    
    if (colliderObject_) {
        colliderObject_->SetTranslate(object_->GetTranslate());
        colliderObject_->SetRotationQuaternion(object_->GetRotationQuaternion());
        colliderObject_->Update();
    }

    UpdateModularWingObjectsAndColliders(gameSpeed);

    for (int i = 0; i < kMaxMissiles; ++i) {
        if (mountedMissiles_[i]) mountedMissiles_[i]->Update();
        if (lockOnReticles_[i]) lockOnReticles_[i]->Update();
    }

    UpdateGroundMarker();
    UpdateVerniers(gameSpeed);
    UpdateRollAfterImages(gameSpeed, parentCamera);
}

void Player::Draw() {
    if (!isVisible_) return;

    // カットシーン演出中は照準UIを非表示にして映画的没入感を高める
    if (!isCutsceneActive_) {
        // 奥照準・手前照準ともに、GamePlayScene::DrawUI（最前面2D UIオーバーレイ）で
        // スターフォックス風のデュアル・スクエア・レティクルとして描画（地形潜り込み・Z遮蔽・解像度低下を完全解消）
        // reticle_->Draw();
        // if (frontReticle_) {
        //     frontReticle_->Draw();
        // }
    }

    // 接地マーカー（プロジェクションシャドウ）描画（自機生存時かつ自機が表示されている時）
    if (!isDead_ && groundMarkerObject_) {
        float playerAlpha = object_ ? object_->GetColor().w : 1.0f;
        if (playerAlpha > 0.05f) {
            groundMarkerObject_->Draw();
        }
    }
    
    bool shouldDrawPlayer = true;
    if (object_ && object_->GetColor().w <= 0.001f) {
        shouldDrawPlayer = false;
    }
    
    // 武器・発射エフェクト・ファンネル等は自機の被弾点滅に巻き込まれないよう常時描画する（処刑モード中は非表示）
    if (!isExecutionMode_) {
        weaponManager_.Draw();
    }

    if (shouldDrawPlayer) {
        if (object_) {
            object_->Draw();
        }
        // 分割パーツモード時は胴体武器および左右翼を描画
        // 翼破損時も翼本体はシェーダー側で「根元の装甲を残し先端側だけ崩壊」させて描画する
        if (isUsingModularParts_) {
            if (hasBodyWeaponModel_ && bodyWeaponObject_) {
                bodyWeaponObject_->Draw();
            }
            for (int i = 0; i < 2; ++i) {
                if (wings_[i].modelObject) {
                    wings_[i].modelObject->Draw();
                }
                // 先端の翼端パーツは破損時にテクスチャ完全崩壊（ワイヤーフレーム側で描画）
                if (wings_[i].state != WingState::kBroken && wings_[i].hasTipModel && wings_[i].tipModelObject) {
                    wings_[i].tipModelObject->Draw();
                }
            }
        }
        if (accessory_) {
            accessory_->Draw();
        }
        for (int i = 0; i < maxMissiles_; ++i) {
            if (mountedMissiles_[i]) {
                // 折れた側の翼下ミサイルは非表示にする（偶数=左翼, 奇数=右翼）
                bool wingBroken = (i % 2 == 0) ? IsLeftWingBroken() : IsRightWingBroken();
                if (!wingBroken && currentWeapon_ == WeaponType::kMissile && missileReloadTimer_ <= 0.0f) {
                    mountedMissiles_[i]->Draw();
                }
            }
        }
    }

    // 翼欠損時のサイバーホログラム・ワイヤーフレーム描画（1回目損傷時は出さず、欠損時のみ先端側＋翼端パーツを露出）
    if (!isDead_ && !isCutsceneActive_ && object3dCommon_) {
        bool drawWingWire[2] = { false, false };
        bool drawTipWire[2] = { false, false };
        for (int i = 0; i < 2; ++i) {
            const auto& w = wings_[i];
            if (!w.wireframeObject) continue;
            if (w.state == WingState::kBroken) {
                // 欠損中は常に見やすくワイヤーフレームを露出（先端側＋翼端パーツ）
                drawWingWire[i] = true;
                drawTipWire[i] = (w.hasTipModel && w.hasDedicatedModel && w.tipWireframeObject != nullptr);
            }
        }
        if (drawWingWire[0] || drawWingWire[1]) {
            object3dCommon_->SetWireframeDrawSetting();
            for (int i = 0; i < 2; ++i) {
                if (drawWingWire[i] && wings_[i].wireframeObject) {
                    wings_[i].wireframeObject->Draw();
                    if (drawTipWire[i]) {
                        wings_[i].tipWireframeObject->Draw();
                    }
                }
            }
            object3dCommon_->SetCommonDrawSetting();
        }
    }
    
    // ロール回避残像（ワイヤーフレーム アフターイメージ）描画
    if (!isDead_ && object3dCommon_) {
        bool hasActiveAfterImage = false;
        for (int i = 0; i < kMaxAfterImages; ++i) {
            if (rollAfterImages_[i].active && rollAfterImages_[i].object) {
                hasActiveAfterImage = true;
                break;
            }
        }
        if (hasActiveAfterImage) {
            object3dCommon_->SetWireframeDrawSetting();
            for (int i = 0; i < kMaxAfterImages; ++i) {
                if (rollAfterImages_[i].active && rollAfterImages_[i].object) {
                    rollAfterImages_[i].object->Draw();
                }
            }
            object3dCommon_->SetCommonDrawSetting();
        }
    }

    for (int i = 0; i < kMaxMissiles; ++i) {
        // if (lockOnReticles_[i]) lockOnReticles_[i]->Draw();
    }
}

// -------------------------------------------------------------
// 接地マーカー（プロジェクションシャドウ）更新処理
// -------------------------------------------------------------
void Player::UpdateGroundMarker() {
    PlayerVisualController::UpdateGroundMarker(*this);
}

void Player::UpdateVerniers(float gameSpeed) {
    PlayerVisualController::UpdateVerniers(*this, gameSpeed);
}

void Player::UpdateRollAfterImages(float gameSpeed, Object3d* parentCamera) {
    PlayerVisualController::UpdateRollAfterImages(*this, gameSpeed, parentCamera);
}
void Player::DrawCollider() {
    if (colliderObject_) {
        colliderObject_->Draw();
    }
    // 破損していない翼のコライダーのみ描画（破損した翼の当たり判定消失を可視化）
    for (int i = 0; i < 2; ++i) {
        if (wings_[i].state != WingState::kBroken && wings_[i].colliderObject) {
            wings_[i].colliderObject->Draw();
        }
    }
}

void Player::SetReticleColor(const Vector4& color) {
    PlayerVisualController::SetReticleColor(*this, color);
}

Vector3 Player::GetReticleWorldPosition() const {
    return PlayerVisualController::GetReticleWorldPosition(*this);
}

Vector3 Player::GetFrontReticleWorldPosition() const {
    return PlayerVisualController::GetFrontReticleWorldPosition(*this);
}

void Player::UpdateReticleAndAimAssist(const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, float gameSpeed) {
    PlayerVisualController::UpdateReticleAndAimAssist(*this, enemies, boss, gameSpeed);
}
void Player::Move(float gameSpeed) {
    if (!input_) return;

    // 二度押し受付タイマーの減算
    if (leftShoulderDoubleTapTimer_ > 0.0f) {
        leftShoulderDoubleTapTimer_ = (std::max)(0.0f, leftShoulderDoubleTapTimer_ - gameSpeed);
    }
    if (rightShoulderDoubleTapTimer_ > 0.0f) {
        rightShoulderDoubleTapTimer_ = (std::max)(0.0f, rightShoulderDoubleTapTimer_ - gameSpeed);
    }

    // LB / RB（および Q / E キー）のトリガー・長押し状態取得
    bool triggerLeft = isInputEnabled_ && !isDemoInputActive_ &&
                       (input_->TriggerPadButton(XINPUT_GAMEPAD_LEFT_SHOULDER) || input_->TriggerKey(DIK_Q));
    bool triggerRight = isInputEnabled_ && !isDemoInputActive_ &&
                        (input_->TriggerPadButton(XINPUT_GAMEPAD_RIGHT_SHOULDER) || input_->TriggerKey(DIK_E));
    bool holdLeft = isInputEnabled_ && !isDemoInputActive_ &&
                    (input_->PushPadButton(XINPUT_GAMEPAD_LEFT_SHOULDER) || input_->PushKey(DIK_Q));
    bool holdRight = isInputEnabled_ && !isDemoInputActive_ &&
                     (input_->PushPadButton(XINPUT_GAMEPAD_RIGHT_SHOULDER) || input_->PushKey(DIK_E));

    // 回避（バレルロール）判定：LB / Q 二度押しで左ローリング、RB / E 二度押しで右ローリング
    if (isInputEnabled_ && !isRolling_) {
        if (isDemoInputActive_) {
            if (demoRollTrigger_) {
                demoRollTrigger_ = false;
                isRolling_ = true;
                rollTimer_ = 0.0f;
                rollDirection_ = demoRollDir_;
                isDodgeTriggered_ = true;
            }
        } else {
            if (triggerLeft) {
                if (leftShoulderDoubleTapTimer_ > 0.0f) {
                    // 二度押し成立：左バレルロール発動
                    isRolling_ = true;
                    rollTimer_ = 0.0f;
                    rollDirection_ = -1.0f;
                    isDodgeTriggered_ = true;
                    leftShoulderDoubleTapTimer_ = 0.0f;
                } else {
                    leftShoulderDoubleTapTimer_ = kDoubleTapWindowFrames_;
                }
            }
            if (triggerRight) {
                if (rightShoulderDoubleTapTimer_ > 0.0f) {
                    // 二度押し成立：右バレルロール発動
                    isRolling_ = true;
                    rollTimer_ = 0.0f;
                    rollDirection_ = 1.0f;
                    isDodgeTriggered_ = true;
                    rightShoulderDoubleTapTimer_ = 0.0f;
                } else {
                    rightShoulderDoubleTapTimer_ = kDoubleTapWindowFrames_;
                }
            }
        }
    }

    if (isRolling_) {
        rollTimer_ += gameSpeed;
        if (rollTimer_ >= rollMaxTime_) {
            isRolling_ = false;
        }
    }

    // 片方長押しでの90度機体傾き（ナイフエッジ）判定
    isTiltingLeft_ = (holdLeft && !holdRight);
    isTiltingRight_ = (holdRight && !holdLeft);

    // ブーストボタン判定（Aボタン または LSHIFTキー。入力無効時は強制OFF）
    bool boostKeyPressed = isInputEnabled_ ? (input_->PushKey(DIK_LSHIFT) || input_->PushPadButton(XINPUT_GAMEPAD_A)) : false;
    
    // オーバーヒートからの復帰判定（25%まで回復したら再使用可能）
    if (isBoostOverheated_) {
        if (boostEnergy_ >= maxBoostEnergy_ * 0.25f) {
            isBoostOverheated_ = false;
        }
    }

    if (boostKeyPressed && !isBoostOverheated_ && boostEnergy_ > 0.0f) {
        isBoosting_ = true;
        boostEnergy_ -= boostConsumeRate_ * gameSpeed;
        boostRecoverDelayTimer_ = kBoostRecoverDelay_;
        if (boostEnergy_ <= 0.0f) {
            boostEnergy_ = 0.0f;
            isBoostOverheated_ = true;
            isBoosting_ = false; // 枯渇した瞬間にブースト強制終了
        }
    } else {
        isBoosting_ = false;
        // ブースト非使用時のエネルギー回復処理（少しディレイを置いてから自然回復）
        if (boostRecoverDelayTimer_ > 0.0f) {
            boostRecoverDelayTimer_ -= gameSpeed;
        } else {
            boostEnergy_ = std::min(maxBoostEnergy_, boostEnergy_ + boostRecoverRate_ * gameSpeed);
        }
    }

    bool isBraking = isInputEnabled_ ? input_->PushKey(DIK_LCONTROL) : false;
    
    float targetZ = 0.0f; 
    if (isBoosting_) {
        targetZ = 3.0f;  // ブーストで少し前へ
    } else if (isBraking) {
        targetZ = -2.0f; // ブレーキで少し後ろへ
    }
    logicalPosition_.z += (targetZ - logicalPosition_.z) * 0.1f * gameSpeed;

    
    // 翼破損による操作への影響（片翼破損で少し傾き・重くなる、両翼破損でさらに重く不安定に）
    const bool leftBroken = IsLeftWingBroken();
    const bool rightBroken = IsRightWingBroken();
    const int brokenWingCount = (leftBroken ? 1 : 0) + (rightBroken ? 1 : 0);
    const float wingSpeedMult = (brokenWingCount == 0) ? 1.0f : ((brokenWingCount == 1) ? 0.86f : 0.74f);
    const float wingFollowMult = (brokenWingCount == 0) ? 1.0f : ((brokenWingCount == 1) ? 0.82f : 0.68f);
    const float wingBankLerpMult = (brokenWingCount == 0) ? 1.0f : ((brokenWingCount == 1) ? 0.78f : 0.65f);
    if (brokenWingCount > 0) {
        wingInstabilityPhase_ += 0.14f * gameSpeed;
    }

    float currentSpeed = speed_ * wingSpeedMult;
    if (isBoosting_) currentSpeed *= 1.4f;

    // スティック / キー入力の検出（入力無効時は0、デモプレイ時は自動操縦値を使用）
    float inputX = 0.0f;
    float inputY = 0.0f;
    if (isInputEnabled_) {
        if (isDemoInputActive_) {
            inputX = std::clamp(demoInputX_, -1.0f, 1.0f);
            inputY = std::clamp(demoInputY_, -1.0f, 1.0f);
        } else {
            // キーボード入力
            if (input_->PushKey(DIK_A) || input_->PushKey(DIK_LEFT))  inputX -= 1.0f;
            if (input_->PushKey(DIK_D) || input_->PushKey(DIK_RIGHT)) inputX += 1.0f;
            if (input_->PushKey(DIK_W) || input_->PushKey(DIK_UP))    inputY += 1.0f;
            if (input_->PushKey(DIK_S) || input_->PushKey(DIK_DOWN))  inputY -= 1.0f;

            // パッド左スティック入力の加算・統合
            inputX += input_->GetPadLeftStickX();
            inputY += input_->GetPadLeftStickY();

            inputX = std::clamp(inputX, -1.0f, 1.0f);
            inputY = std::clamp(inputY, -1.0f, 1.0f);
        }
    }

    // 傾き・ロールボタン押下時の横移動速度（旋回スピードを上げすぎず程よい1.25倍に抑える）
    float currentSpeedX = currentSpeed;
    if (isInputEnabled_ && (holdLeft || holdRight)) {
        currentSpeedX *= 1.25f;
    }


    // 移動制限（バウンディング枠）の目標値へ滑らかに補間
    float limitLerpSpeed = 0.05f * gameSpeed;
    playerLimitX_ += (targetLimitX_ - playerLimitX_) * limitLerpSpeed;
    playerLimitYMin_ += (targetLimitYMin_ - playerLimitYMin_) * limitLerpSpeed;
    playerLimitYMax_ += (targetLimitYMax_ - playerLimitYMax_) * limitLerpSpeed;

    // -------------------------------------------------------------
    // 1. レティクルの先行移動（プレイヤー入力に応じたキビキビとした照準移動）
    // -------------------------------------------------------------
    float reticleSpeedX = currentSpeedX * 1.55f;
    float reticleSpeedY = currentSpeed * 1.55f;
    // 片翼破損時は壊れた側へごくわずかに流される（操作の違和感・重みの演出）
    float wingDriftX = 0.0f;
    if (leftBroken && !rightBroken) {
        wingDriftX = -0.032f;
    } else if (rightBroken && !leftBroken) {
        wingDriftX = 0.032f;
    }
    float targetVelX = inputX * reticleSpeedX + wingDriftX;
    float targetVelY = inputY * reticleSpeedY;

    // 障害物・壁方向への入力遮断（ノックバック中の再突入防止）
    if (terrainBlockTimer_ > 0.0f) {
        terrainBlockTimer_ -= gameSpeed;
        float inputDot = targetVelX * terrainBlockDir_.x + targetVelY * terrainBlockDir_.y;
        if (inputDot > 0.0f) {
            targetVelX -= terrainBlockDir_.x * inputDot;
            targetVelY -= terrainBlockDir_.y * inputDot;
        }
    }

    // レティクル速度の加減速（滑らかな慣性）
    float reticleAccel = 0.28f * gameSpeed;
    velocity_.x += (targetVelX - velocity_.x) * reticleAccel;
    velocity_.y += (targetVelY - velocity_.y) * reticleAccel;

    reticlePosition_.x += velocity_.x * gameSpeed;
    reticlePosition_.y += velocity_.y * gameSpeed;
    reticlePosition_.x = std::clamp(reticlePosition_.x, -playerLimitX_ * 1.05f, playerLimitX_ * 1.05f);
    reticlePosition_.y = std::clamp(reticlePosition_.y, playerLimitYMin_ * 1.05f, playerLimitYMax_ * 1.05f);
    reticlePosition_.z = logicalPosition_.z + dynamicReticleDistance_;

    // -------------------------------------------------------------
    // 2. 自機の遅延追従（レティクルを追いかけるスターフォックス特有の浮遊感・操作感）
    // -------------------------------------------------------------
    float shipFollowLerp = 0.13f * wingFollowMult * gameSpeed;
    logicalPosition_.x += (reticlePosition_.x - logicalPosition_.x) * shipFollowLerp;
    logicalPosition_.y += (reticlePosition_.y - logicalPosition_.y) * shipFollowLerp;
    logicalPosition_.x = std::clamp(logicalPosition_.x, -playerLimitX_, playerLimitX_);
    logicalPosition_.y = std::clamp(logicalPosition_.y, playerLimitYMin_, playerLimitYMax_);

    // -------------------------------------------------------------
    // 3. 機体姿勢制御（全てクォータニオンによる回転・Slerp補間）
    // ・90度機体を傾けた状態（ナイフエッジ）で左右に移動する際、
    //   機体ローカルのX軸（ピッチ軸）を大きく回転させることで、
    //   90度傾いた機体が機首をグッと引き起こして横へバンク旋回する挙動を実現！
    // -------------------------------------------------------------
    const float maxBankAngle = 0.87f;         // 通常移動時の最大バンク角：約50度
    const float tilt90BankAngle = 1.5707963f; // LB/RB片方長押し時のバンク角：90度 (π/2 rad)
    const float maxYawAngle = 0.35f;          // 機首の左右旋回角
    const float maxPitchAngle = 0.50f;        // 通常上下移動時の機首の上下角（約28.6度）
    const float maxLocalTurnPitch = 0.85f;    // 90度傾き＋左右移動時の機体ローカルX軸回転角（約48.7度まで大きくピッチ角を上げる）

    float targetBank = 0.0f;
    if (isTiltingLeft_) {
        targetBank = tilt90BankAngle;    // LB長押しで左に90度傾ける
    } else if (isTiltingRight_) {
        targetBank = -tilt90BankAngle;   // RB長押しで右に90度傾ける
    } else {
        if (std::abs(inputX) > 0.01f) {
            targetBank = -inputX * maxBankAngle; // 左移動(inputX < 0)で左傾斜(+)、右移動(inputX > 0)で右傾斜(-)
        }
        // 翼破損時の常時傾き（片翼破損で破損側へ約14度傾く／両翼破損で不安定に揺れる）
        if (leftBroken && !rightBroken) {
            targetBank += 0.24f;
        } else if (rightBroken && !leftBroken) {
            targetBank -= 0.24f;
        } else if (leftBroken && rightBroken) {
            targetBank += std::sinf(wingInstabilityPhase_) * 0.10f;
        }
    }

    // 機体を90度傾けた状態で左右に移動する際の、機体ローカルX軸回転（ピッチ引き起こし・押し下げによる横旋回）
    // ・LB/RB長押し中は現在の傾き途中の段階でも即座にピッチ角がしっかり入るように targetBank の符号も加味
    float tiltFactor = std::clamp(currentBank_ / tilt90BankAngle, -1.0f, 1.0f);
    if (isTiltingLeft_) {
        tiltFactor = (std::max)(tiltFactor, 0.85f);
    } else if (isTiltingRight_) {
        tiltFactor = (std::min)(tiltFactor, -0.85f);
    }
    float targetLocalTurnPitch = 0.0f;
    if (isTiltingLeft_ || isTiltingRight_ || std::abs(tiltFactor) > 0.45f) {
        // 入力に加えてレティクルと自機の横位置差も反映し、移動中もピッチ角が深く維持されるようにする
        float turnDriveX = std::clamp(inputX + (reticlePosition_.x - logicalPosition_.x) * 0.08f, -1.0f, 1.0f);
        targetLocalTurnPitch = turnDriveX * tiltFactor * maxLocalTurnPitch;
    }

    // レティクルと自機のオフセットおよびスティック入力から、ワールド（カメラ）基準のYaw/Pitch角を算出
    float offsetX = reticlePosition_.x - logicalPosition_.x;
    float offsetY = reticlePosition_.y - logicalPosition_.y;
    // 90度傾いている間はローカルX軸回転が横旋回を担うため、ワールドYawは傾き度合いに応じて自然にブレンド
    float worldYawScale = 1.0f - 0.75f * std::abs(tiltFactor);
    float targetYaw = std::clamp((offsetX * 0.065f + inputX * 0.14f) * worldYawScale, -maxYawAngle, maxYawAngle);
    float targetPitch = std::clamp(-offsetY * 0.065f - inputY * 0.22f, -maxPitchAngle, maxPitchAngle);
    if (logicalPosition_.y >= playerLimitYMax_ && targetPitch < 0.0f) targetPitch = 0.0f;
    if (logicalPosition_.y <= playerLimitYMin_ && targetPitch > 0.0f) targetPitch = 0.0f;

    // 90度傾き（ナイフエッジ）へ移行する際は一瞬でパッと90度にならないよう、滑らかで重厚感のある補間速度(0.085f)にする
    float bankLerp = ((isTiltingLeft_ || isTiltingRight_) ? 0.085f : 0.12f) * wingBankLerpMult * gameSpeed;
    bankLerp = std::clamp(bankLerp, 0.0f, 1.0f);
    currentBank_ += (targetBank - currentBank_) * bankLerp;

    // ローカルX軸の旋回ピッチの補間
    float localTurnLerp = std::clamp(0.18f * gameSpeed, 0.0f, 1.0f);
    currentLocalTurnPitch_ += (targetLocalTurnPitch - currentLocalTurnPitch_) * localTurnLerp;

    float aimLerp = std::clamp(0.15f * gameSpeed, 0.0f, 1.0f);
    currentYaw_ += (targetYaw - currentYaw_) * aimLerp;
    currentPitch_ += (targetPitch - currentPitch_) * aimLerp;

    // 目標とする基本姿勢クォータニオンを構築
    // 適用順（右から左へ適用）：
    // 1. qOffset         : モデルの初期向き補正
    // 2. qLocalTurnPitch : 機体ローカルX軸回転（傾いた状態での機首引き起こしによる素早い横旋回）
    // 3. qBank           : 機体Z軸バンク角（90度傾き / 通常ロール）
    // 4. qPitch / qYaw   : カメラ空間での上下・左右の照準向き
    // 5. qBase           : ベース回転
    Quaternion qBase           = Quaternion::FromEuler(baseRotation_);
    Quaternion qOffset         = Quaternion::FromEuler(modelRotOffset_);
    Quaternion qLocalTurnPitch = Quaternion::FromAxisAngle({ 1.0f, 0.0f, 0.0f }, currentLocalTurnPitch_);
    Quaternion qBank           = Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, currentBank_);
    Quaternion qPitch          = Quaternion::FromAxisAngle({ 1.0f, 0.0f, 0.0f }, currentPitch_);
    Quaternion qYaw            = Quaternion::FromAxisAngle({ 0.0f, 1.0f, 0.0f }, currentYaw_);

    Quaternion qLocalPosture = Quaternion::Multiply(qBank, Quaternion::Multiply(qLocalTurnPitch, qOffset));
    Quaternion targetPostureQuat = Quaternion::Multiply(
        qBase,
        Quaternion::Multiply(qYaw, Quaternion::Multiply(qPitch, qLocalPosture))
    );

    // クォータニオン球面線形補間（Slerp）で現在の基本姿勢を滑らかに更新
    float slerpT = std::clamp(0.24f * gameSpeed, 0.0f, 1.0f);
    currentQuat_ = Quaternion::Slerp(currentQuat_, targetPostureQuat, slerpT);

    // バレルロール（回避）アクション時は機体ローカルZ軸回りの回転クォータニオンを合成
    float finalBank = currentBank_;
    Quaternion finalQuat = currentQuat_;
    if (isRolling_) {
        float rollAngle = (static_cast<float>(rollTimer_) / rollMaxTime_) * 3.14159265f * 2.0f * -rollDirection_;
        finalBank += rollAngle;
        Quaternion qBarrelRoll = Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, rollAngle);
        // 現在の機首向きを維持したまま機体自身の前後軸でバレルロール回転
        finalQuat = Quaternion::Multiply(currentQuat_, qBarrelRoll).Normalized();
    }
    finalBank_ = finalBank;

    // -------------------------------------------------------------
    // レティクル自体のロール回転（クォータニオンで設定）
    // -------------------------------------------------------------
    float reticleRoll = finalBank * 0.08f; // 最大傾斜に対してレティクルはわずかに傾けるのみ
    reticle_->SetTranslate(reticlePosition_);
    reticle_->SetRotationQuaternion(Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, reticleRoll));
    reticle_->Update();

    object_->SetScale(playerScale_);
    object_->SetRotationQuaternion(finalQuat);
    object_->SetTranslate(Vector3(
        logicalPosition_.x + modelPosOffset_.x, 
        logicalPosition_.y + modelPosOffset_.y, 
        logicalPosition_.z + modelPosOffset_.z
    ));
    object_->Update();

    // -------------------------------------------------------------
    // 手前照準（赤丸 / frontReticle_）: 3D自機追従ビルボード（クォータニオンでロール打ち消し）
    // -------------------------------------------------------------
    if (frontReticle_) {
        frontReticle_->SetTranslate(Vector3(0.0f, 0.0f, 8.5f));
        frontReticle_->SetRotationQuaternion(Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, -finalBank));
        frontReticle_->Update();
    }
}

// プレイヤーの攻撃（弾・ミサイル発射）処理
void Player::Attack(std::list<std::unique_ptr<PlayerBullet>>& bullets, std::list<std::unique_ptr<PlayerMissile>>& missiles, const std::list<std::unique_ptr<Enemy>>& enemies, Object3d* parentCamera, float gameSpeed, ArmoredTrainBoss* boss) {
    if (!input_ || !isInputEnabled_) return;

    // 処刑フィニッシャー中（ExecutionMode）は通常弾やサブ武器の発射を完全に抑制
    if (isExecutionMode_) return;

    // 武器管理システム（メモリシステム）に攻撃処理を委譲
    weaponManager_.Attack(input_, bullets, missiles, enemies, boss, parentCamera, gameSpeed);
}

void Player::LoadSettings(const std::string& filepath) {
    PlayerSettings::Load(*this, filepath);
}

void Player::SaveSettings(const std::string& filepath) {
    PlayerSettings::Save(*this, filepath);
}

// プレイヤー関連のUI描画処理
void Player::DrawUI() {
    if (!isExecutionMode_) {
        weaponManager_.DrawUI();
    }
#ifdef USE_IMGUI
    ImGui::Begin("Player Editor");
    DrawImGuiContent();
    ImGui::End();
#endif
}

void Player::DrawImGuiContent() {
    PlayerSettings::DrawImGui(*this);
}
bool Player::IsBanking() const {
    return std::abs(currentBank_) > 0.45f || isRolling_ || std::abs(currentPitch_) > 0.25f;
}

Vector3 Player::GetLeftWingPosition() const {
    const Matrix4x4& mat = object_->GetmatWorld();
    float wingSpan = 3.8f;
    Vector3 leftWingLocal = { -wingSpan, 0.0f, -0.5f };
    return Vector3{
        leftWingLocal.x * mat.m[0][0] + leftWingLocal.y * mat.m[1][0] + leftWingLocal.z * mat.m[2][0] + mat.m[3][0],
        leftWingLocal.x * mat.m[0][1] + leftWingLocal.y * mat.m[1][1] + leftWingLocal.z * mat.m[2][1] + mat.m[3][1],
        leftWingLocal.x * mat.m[0][2] + leftWingLocal.y * mat.m[1][2] + leftWingLocal.z * mat.m[2][2] + mat.m[3][2]
    };
}

Vector3 Player::GetRightWingPosition() const {
    const Matrix4x4& mat = object_->GetmatWorld();
    float wingSpan = 3.8f;
    Vector3 rightWingLocal = { wingSpan, 0.0f, -0.5f };
    return Vector3{
        rightWingLocal.x * mat.m[0][0] + rightWingLocal.y * mat.m[1][0] + rightWingLocal.z * mat.m[2][0] + mat.m[3][0],
        rightWingLocal.x * mat.m[0][1] + rightWingLocal.y * mat.m[1][1] + rightWingLocal.z * mat.m[2][1] + mat.m[3][1],
        rightWingLocal.x * mat.m[0][2] + rightWingLocal.y * mat.m[1][2] + rightWingLocal.z * mat.m[2][2] + mat.m[3][2]
    };
}

void Player::PowerUp() {
    SetPowerUpLevel(powerUpLevel_ + 1);
}

void Player::SetPowerUpLevel(int level) {
    powerUpLevel_ = level;
    if (level <= 0) {
        // 通常状態
        isDoubleShot_ = false;
        maxMissiles_ = 4;
        lockOnCompleteTime_ = defaultLockOnCompleteTime_;
        lockOnInterval_ = defaultLockOnInterval_;
        missileReloadTime_ = defaultMissileReloadTime_;
    } else if (level == 1) {
        // 強化リング1個目: ダブルショット解放
        isDoubleShot_ = true;
        maxMissiles_ = 4;
        lockOnCompleteTime_ = defaultLockOnCompleteTime_;
        lockOnInterval_ = defaultLockOnInterval_;
        missileReloadTime_ = defaultMissileReloadTime_;
    } else if (level >= 2) {
        // 強化リング2個目: 最大ロックオン数が4から8へ拡張 & ロックオン速度大幅向上！
        isDoubleShot_ = true;
        maxMissiles_ = 8;
        lockOnCompleteTime_ = 10.0f; // 20f -> 10f (ロックオン所要時間半分・高速化)
        lockOnInterval_ = 24.0f;     // 60f -> 24f (連続捕捉間隔が大幅短縮)
        missileReloadTime_ = 90.0f;  // 120f -> 90f (リロード短縮)
    }
}

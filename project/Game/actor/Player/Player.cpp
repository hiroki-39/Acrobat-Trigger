#include "Player.h"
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
    object_->SetSelectLightings(8); // タイトルシーンと同一のサイバー仮想空間自機シェーダー（case 8: ホログラム装甲・ネオンパネル・ネオンリム発光）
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
    reticle_->SetSelectLightings(0);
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
    frontReticle_->SetSelectLightings(0);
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
    for (int i = 0; i < MAX_MISSILES; ++i) {
        mountedMissiles_[i] = std::make_unique<Object3d>();
        mountedMissiles_[i]->Initialize(object3dCommon);
        mountedMissiles_[i]->SetModel("missile.obj");
        mountedMissiles_[i]->SetColor({ 0.15f, 0.92f, 1.0f, 1.0f });
        mountedMissiles_[i]->SetEnvironmentCoefficient(0.0f);
        mountedMissiles_[i]->SetEnableLighting(true);
        mountedMissiles_[i]->SetSelectLightings(11);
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
    groundMarkerObject_->SetSelectLightings(0);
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
    vernierLeft_->SetSelectLightings(0);
    vernierLeft_->SetColor({ 0.35f, 0.90f, 1.0f, 0.95f });

    vernierRight_ = std::make_unique<Object3d>();
    vernierRight_->Initialize(object3dCommon);
    vernierRight_->SetModel("vernier_cone.obj");
    vernierRight_->SetParent(object_.get());
    vernierRight_->SetTranslate({ 0.55f, -0.05f, -1.85f });
    vernierRight_->SetScale({ 0.45f, 0.45f, 1.2f });
    vernierRight_->SetEnableLighting(false);
    vernierRight_->SetSelectLightings(0);
    vernierRight_->SetColor({ 0.35f, 0.90f, 1.0f, 0.95f });

    vernierLeft_->Update();
    vernierRight_->Update();

    // ロール回避残像（ワイヤーフレーム アフターイメージ）オブジェクトプール初期化
    for (int i = 0; i < MAX_AFTER_IMAGES; ++i) {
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
    weaponTransformAnim_.active = false;
    weaponTransformAnim_.hasSwitchedModel = false;
    weaponTransformAnim_.timer = 0.0f;
    weaponTransformAnim_.emitAccum = 0.0f;
    invincibilityTimer_ = 0.0f;
    isRolling_ = false;
    rollTimer_ = 0.0f;
    isBoosting_ = false;
    rollAfterImageSpawnTimer_ = 0.0f;
    for (int i = 0; i < MAX_AFTER_IMAGES; ++i) {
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
    
    hp_ -= 1000;
    TriggerDamageFeedback(hitPos);
    // 被弾しても強化状態（ダブルショット）は維持する
    if (hp_ <= 0) {
        isDead_ = true;
    } else {
        invincibilityTimer_ = 60.0f; 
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
    if (hitPart == PlayerPart::LeftWing || hitPart == PlayerPart::RightWing) {
        wingDamaged = DamageWing(hitPart, hitPoint);
    }

    // ダメージ＆無敵時間（処刑モード・カットシーン中は地形ダメージも完全無敵）
    bool causedDamage = wingDamaged;
    if (!isGodMode_ && !isExecutionMode_ && !isCutsceneActive_ && invincibilityTimer_ <= 0.0f) {
        int terrainDamage = (hitPart == PlayerPart::Body) ? 1000 : 500;
        hp_ -= terrainDamage;
        TriggerDamageFeedback(hitPoint);
        if (hp_ <= 0) {
            isDead_ = true;
        } else {
            invincibilityTimer_ = 45.0f; // 45フレーム無敵
        }
        causedDamage = true;
    }

    // 位置更新を即時3Dオブジェクトに反映
    Update3DObjectOnly();

    return causedDamage;
}

void Player::GetPartLocalBox(PlayerPart part, Vector3& outLocalOffset, Vector3& outSize) const {
    float bodyW = (std::max)(0.2f, bodyColliderWidth_);
    Vector3 wingSize = {
        (std::max)(0.1f, wingColliderSize_.x),
        (std::max)(0.1f, wingColliderSize_.y),
        (std::max)(0.1f, wingColliderSize_.z)
    };

    switch (part) {
    case PlayerPart::LeftWing:
        outLocalOffset = { -wingColliderOffset_.x, wingColliderOffset_.y, wingColliderOffset_.z };
        outSize = wingSize;
        break;
    case PlayerPart::RightWing:
        outLocalOffset = { wingColliderOffset_.x, wingColliderOffset_.y, wingColliderOffset_.z };
        outSize = wingSize;
        break;
    case PlayerPart::Body:
    default:
        outLocalOffset = { 0.0f, 0.0f, 0.0f };
        outSize = { bodyW, colliderSize_.y, colliderSize_.z };
        break;
    }
}

OBB Player::GetPartWorldOBB(PlayerPart part) const {
    Vector3 localOffset = { 0.0f, 0.0f, 0.0f };
    Vector3 localSize = colliderSize_;
    GetPartLocalBox(part, localOffset, localSize);

    Object3d* targetObj = colliderObject_ ? colliderObject_.get() : object_.get();
    if (!targetObj) {
        return CollisionMath::CreateOBB(logicalPosition_ + localOffset, localSize, Matrix4x4::Identity());
    }

    const Matrix4x4& wMat = targetObj->GetmatWorld();
    Vector3 pWorldPos = { wMat.m[3][0], wMat.m[3][1], wMat.m[3][2] };

    // ワールド行列の左上3x3からスケールを除いた純粋な回転基底（右・上・前軸）を取り出す
    Matrix4x4 rotMat = wMat;
    for (int i = 0; i < 3; ++i) {
        float len = std::sqrt(rotMat.m[i][0] * rotMat.m[i][0] + rotMat.m[i][1] * rotMat.m[i][1] + rotMat.m[i][2] * rotMat.m[i][2]);
        if (len > 0.0001f) {
            rotMat.m[i][0] /= len;
            rotMat.m[i][1] /= len;
            rotMat.m[i][2] /= len;
        }
    }

    Vector3 rightAxis   = { rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] };
    Vector3 upAxis      = { rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] };
    Vector3 forwardAxis = { rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] };

    Vector3 partCenter = {
        pWorldPos.x + rightAxis.x * localOffset.x + upAxis.x * localOffset.y + forwardAxis.x * localOffset.z,
        pWorldPos.y + rightAxis.y * localOffset.x + upAxis.y * localOffset.y + forwardAxis.y * localOffset.z,
        pWorldPos.z + rightAxis.z * localOffset.x + upAxis.z * localOffset.y + forwardAxis.z * localOffset.z
    };

    return CollisionMath::CreateOBB(partCenter, localSize, rotMat);
}

std::vector<Player::PartOBB> Player::GetActivePartOBBs() const {
    std::vector<PartOBB> parts;
    parts.reserve(3);
    // 胴体は常に有効
    parts.push_back({ PlayerPart::Body, GetPartWorldOBB(PlayerPart::Body) });
    // 破損していない翼のみ当たり判定を有効化（破損した翼の当たり判定は消滅）
    if (wings_[0].state != WingState::Broken) {
        parts.push_back({ PlayerPart::LeftWing, GetPartWorldOBB(PlayerPart::LeftWing) });
    }
    if (wings_[1].state != WingState::Broken) {
        parts.push_back({ PlayerPart::RightWing, GetPartWorldOBB(PlayerPart::RightWing) });
    }
    return parts;
}

void Player::SetColliderColor(const Vector4& color) {
    if (colliderObject_ && colliderObject_->GetModel()) {
        colliderObject_->GetModel()->SetColor(color);
    }
    for (int i = 0; i < 2; ++i) {
        if (!wings_[i].colliderObject) continue;
        if (wings_[i].state == WingState::Damaged) {
            wings_[i].colliderObject->SetColor({ 1.0f, 0.55f, 0.08f, 1.0f }); // 損傷中: 警告オレンジ
        } else {
            wings_[i].colliderObject->SetColor(color);
        }
    }
}

void Player::InitializeModularParts() {
    if (!object3dCommon_ || !object_) return;

    // 胴体武器パーツ（胴体 object_ の子として配置・武器交換で差し替え可能）
    bodyWeaponObject_ = std::make_unique<Object3d>();
    bodyWeaponObject_->Initialize(object3dCommon_);
    bodyWeaponObject_->SetParent(object_.get());
    bodyWeaponObject_->SetColor(color_);
    bodyWeaponObject_->SetSelectLightings(8);
    bodyWeaponObject_->SetEnvironmentTextureIndex(skyboxTexIndex_);
    bodyWeaponObject_->SetEnvironmentCoefficient(0.0f);
    bodyWeaponObject_->SetEnableLighting(true);

    for (int i = 0; i < 2; ++i) {
        auto& w = wings_[i];
        w.state = WingState::Intact;
        w.hp = WingSlot::kMaxHp;
        w.hitCooldown = 0.0f;
        w.breakAnimTimer = 0.0f;
        w.damageFlashTimer = 0.0f;
        w.glitchPhase = static_cast<float>(i) * 1.7f;
        w.prismEmitTimer = 0.0f;

        // 通常翼パーツ（胴体 object_ の子として配置）
        w.modelObject = std::make_unique<Object3d>();
        w.modelObject->Initialize(object3dCommon_);
        w.modelObject->SetParent(object_.get());
        w.modelObject->SetColor(color_);
        w.modelObject->SetSelectLightings(8);
        w.modelObject->SetEnvironmentTextureIndex(skyboxTexIndex_);
        w.modelObject->SetEnvironmentCoefficient(0.0f);
        w.modelObject->SetEnableLighting(true);

        // 翼端パーツ（翼 modelObject の子として配置・武器交換で差し替え＆翼破損と完全連動）
        w.tipModelObject = std::make_unique<Object3d>();
        w.tipModelObject->Initialize(object3dCommon_);
        w.tipModelObject->SetParent(w.modelObject.get());
        w.tipModelObject->SetColor(color_);
        w.tipModelObject->SetSelectLightings(8);
        w.tipModelObject->SetEnvironmentTextureIndex(skyboxTexIndex_);
        w.tipModelObject->SetEnvironmentCoefficient(0.0f);
        w.tipModelObject->SetEnableLighting(true);

        // 破損時ワイヤーフレーム演出用オブジェクト（翼本体）
        w.wireframeObject = std::make_unique<Object3d>();
        w.wireframeObject->Initialize(object3dCommon_);
        w.wireframeObject->SetParent(object_.get());
        w.wireframeObject->SetEnableLighting(false);
        w.wireframeObject->SetSelectLightings(0);
        w.wireframeObject->SetEnvironmentCoefficient(0.0f);
        w.wireframeObject->SetColor({ 0.15f, 0.90f, 1.0f, 0.85f });

        // 破損時ワイヤーフレーム演出用オブジェクト（翼端パーツ：翼ワイヤーフレームの子）
        w.tipWireframeObject = std::make_unique<Object3d>();
        w.tipWireframeObject->Initialize(object3dCommon_);
        w.tipWireframeObject->SetParent(w.wireframeObject.get());
        w.tipWireframeObject->SetEnableLighting(false);
        w.tipWireframeObject->SetSelectLightings(0);
        w.tipWireframeObject->SetEnvironmentCoefficient(0.0f);
        w.tipWireframeObject->SetColor({ 0.15f, 0.90f, 1.0f, 0.85f });

        // 部位別翼コライダー可視化用オブジェクト
        w.colliderObject = std::make_unique<Object3d>();
        w.colliderObject->Initialize(object3dCommon_);
        w.colliderObject->SetModel("collider_cube_player.obj");
        w.colliderObject->SetParent(object_.get());
        w.colliderObject->SetEnableLighting(false);
        w.colliderObject->SetSelectLightings(0);
        w.colliderObject->SetEnvironmentCoefficient(0.0f);
        w.colliderObject->SetColor({ 0.0f, 1.0f, 1.0f, 1.0f });
    }

    SyncWeaponPartModels();
    UpdateModularWingObjectsAndColliders(0.0f);
}

namespace {
// 候補パス群から最初に見つかった3Dモデルを読み込み、その論理パスを返す
std::string ResolveFirstExistingModel(ModelManager* modelMgr, const std::vector<std::string>& candidates) {
    if (!modelMgr) return "";
    for (const auto& path : candidates) {
        if (path.empty()) continue;
        modelMgr->LoadModel(path);
        if (modelMgr->FindModel(path) != nullptr) {
            return path;
        }
    }
    return "";
}

// 共有パーツ（player_body / player_wing_L / player_wing_R 等）の探索候補を構築
// 例: "player_body.obj" -> player/player_body/player_body.obj, player/player_body.obj, player_body.obj
std::vector<std::string> BuildSharedPlayerPartCandidates(const std::string& modelName) {
    std::vector<std::string> candidates;
    if (modelName.empty()) return candidates;

    std::filesystem::path p(modelName);
    std::string stem = p.stem().string();
    std::string fileName = p.filename().string();

    if (modelName.find('/') != std::string::npos || modelName.find('\\') != std::string::npos) {
        candidates.push_back(modelName);
    }
    if (!stem.empty()) {
        candidates.push_back("player/" + stem + "/" + fileName);
        candidates.push_back("player/" + fileName);
        candidates.push_back(fileName);
    }
    return candidates;
}

// 武器パーツ（player/weapon/{normal|bomb|funnel|spread|charge|laser}/ 以下）の探索候補を構築
std::vector<std::string> BuildWeaponPartCandidates(const std::string& weaponKey, const std::vector<std::string>& prefixes) {
    std::vector<std::string> candidates;

    auto appendForKey = [&](const std::string& key) {
        std::string dir = "player/weapon/" + key + "/";
        for (const auto& prefix : prefixes) {
            // 1. 武器フォルダ直下の「prefix_武器名.obj」（例: player/weapon/bomb/player_weapon_bomb.obj）
            candidates.push_back(dir + prefix + "_" + key + ".obj");
            // 2. 同名サブフォルダ内（例: player/weapon/bomb/player_weapon_bomb/player_weapon_bomb.obj）
            candidates.push_back(dir + prefix + "_" + key + "/" + prefix + "_" + key + ".obj");
            // 3. サフィックス無し配置（例: player/weapon/bomb/player_weapon.obj）
            candidates.push_back(dir + prefix + ".obj");
            candidates.push_back(dir + prefix + "/" + prefix + ".obj");
        }
    };

    // 現在の武器フォルダを最優先で探索
    appendForKey(weaponKey);

    // player/ 直下配置（後方互換）
    for (const auto& prefix : prefixes) {
        candidates.push_back("player/" + prefix + "_" + weaponKey + ".obj");
    }

    // 見つからない場合は normal フォルダおよびデフォルト名へフォールバック
    if (weaponKey != "normal") {
        appendForKey("normal");
    }
    for (const auto& prefix : prefixes) {
        candidates.push_back("player/" + prefix + ".obj");
        candidates.push_back(prefix + ".obj");
    }

    return candidates;
}
} // namespace

void Player::ApplyModularPartModels() {
    auto* modelMgr = ModelManager::GetInstance();
    if (!modelMgr || !object_) return;

    // 共有パーツ（胴体＋左翼＋右翼）を player/<part>/ および player/ 直下から自動探索
    std::string resolvedBody = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(bodyPartModelName_));
    std::string resolvedLeft = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(leftWingModelName_));
    std::string resolvedRight = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(rightWingModelName_));

    // 武器パーツ（胴体武器＋左右翼端）は既に解決済みパスまたは候補としてロード
    std::string resolvedBodyWeapon = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(bodyWeaponModelName_));
    std::string resolvedLeftTip = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(leftWingTipModelName_));
    std::string resolvedRightTip = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(rightWingTipModelName_));

    Model* bodyModel = resolvedBody.empty() ? nullptr : modelMgr->FindModel(resolvedBody);
    Model* leftModel = resolvedLeft.empty() ? nullptr : modelMgr->FindModel(resolvedLeft);
    Model* rightModel = resolvedRight.empty() ? nullptr : modelMgr->FindModel(resolvedRight);
    Model* bodyWeaponModel = resolvedBodyWeapon.empty() ? nullptr : modelMgr->FindModel(resolvedBodyWeapon);
    Model* leftTipModel = resolvedLeftTip.empty() ? nullptr : modelMgr->FindModel(resolvedLeftTip);
    Model* rightTipModel = resolvedRightTip.empty() ? nullptr : modelMgr->FindModel(resolvedRightTip);

    isUsingModularParts_ = (bodyModel != nullptr && leftModel != nullptr && rightModel != nullptr);

    if (isUsingModularParts_) {
        object_->SetModel(resolvedBody);
        for (int i = 0; i < MAX_AFTER_IMAGES; ++i) {
            if (rollAfterImages_[i].object) {
                rollAfterImages_[i].object->SetModel(resolvedBody);
            }
        }
    } else {
        // 分割モデル未配置時は従来の単一モデル（player.obj等）へ安全にフォールバック
        modelMgr->LoadModel(modelName_);
        object_->SetModel(modelName_);
    }

    hasBodyWeaponModel_ = (bodyWeaponModel != nullptr);
    if (hasBodyWeaponModel_ && bodyWeaponObject_) {
        bodyWeaponObject_->SetModel(resolvedBodyWeapon);
        bodyWeaponObject_->SetTranslate({ 0.0f, 0.0f, 0.0f });
        bodyWeaponObject_->SetScale({ 1.0f, 1.0f, 1.0f });
        bodyWeaponObject_->SetRotation({ 0.0f, 0.0f, 0.0f });
    }

    const std::string wingNames[2] = { resolvedLeft, resolvedRight };
    Model* wingModels[2] = { leftModel, rightModel };
    const std::string tipNames[2] = { resolvedLeftTip, resolvedRightTip };
    Model* tipModels[2] = { leftTipModel, rightTipModel };

    for (int i = 0; i < 2; ++i) {
        auto& w = wings_[i];
        w.hasDedicatedModel = (wingModels[i] != nullptr);
        w.hasTipModel = (tipModels[i] != nullptr);

        if (w.hasDedicatedModel) {
            if (w.modelObject) {
                w.modelObject->SetModel(wingNames[i]);
                w.modelObject->SetTranslate({ 0.0f, 0.0f, 0.0f });
                w.modelObject->SetScale({ 1.0f, 1.0f, 1.0f });
                w.modelObject->SetRotation({ 0.0f, 0.0f, 0.0f });
            }
            if (w.wireframeObject) {
                w.wireframeObject->SetModel(wingNames[i]);
                w.wireframeObject->SetTranslate({ 0.0f, 0.0f, 0.0f });
                w.wireframeObject->SetScale({ 1.0f, 1.0f, 1.0f });
                w.wireframeObject->SetRotation({ 0.0f, 0.0f, 0.0f });
            }
        } else {
            // 専用翼.obj未配置時：破損ワイヤーフレーム演出を仮ボックス形状でプレビュー可能にする
            if (w.wireframeObject) {
                w.wireframeObject->SetModel("collider_cube_player.obj");
            }
        }

        if (w.hasTipModel) {
            if (w.tipModelObject) {
                w.tipModelObject->SetModel(tipNames[i]);
                w.tipModelObject->SetTranslate({ 0.0f, 0.0f, 0.0f });
                w.tipModelObject->SetScale({ 1.0f, 1.0f, 1.0f });
                w.tipModelObject->SetRotation({ 0.0f, 0.0f, 0.0f });
            }
            if (w.tipWireframeObject) {
                w.tipWireframeObject->SetModel(tipNames[i]);
                w.tipWireframeObject->SetTranslate({ 0.0f, 0.0f, 0.0f });
                w.tipWireframeObject->SetScale({ 1.0f, 1.0f, 1.0f });
                w.tipWireframeObject->SetRotation({ 0.0f, 0.0f, 0.0f });
            }
        }
    }
}

void Player::SetModularPartModels(const std::string& bodyModel, const std::string& leftWingModel, const std::string& rightWingModel) {
    bodyPartModelName_ = bodyModel;
    leftWingModelName_ = leftWingModel;
    rightWingModelName_ = rightWingModel;
    ApplyModularPartModels();
    UpdateModularWingObjectsAndColliders(0.0f);
}

void Player::SetWingModels(const std::string& leftWingModel, const std::string& rightWingModel) {
    leftWingModelName_ = leftWingModel;
    rightWingModelName_ = rightWingModel;
    ApplyModularPartModels();
    UpdateModularWingObjectsAndColliders(0.0f);
}

void Player::SetWeaponAttachmentModels(const std::string& bodyWeaponModel, const std::string& leftTipModel, const std::string& rightTipModel) {
    bodyWeaponModelName_ = bodyWeaponModel;
    leftWingTipModelName_ = leftTipModel;
    rightWingTipModelName_ = rightTipModel;
    ApplyModularPartModels();
    UpdateModularWingObjectsAndColliders(0.0f);
}

void Player::SyncWeaponPartModels() {
    auto* modelMgr = ModelManager::GetInstance();
    MemoryType activeType = weaponManager_.GetCurrentType();
    lastAppliedWeaponModelType_ = activeType;

    // 武器フォルダ名・ファイル名サフィックスを決定（normal / bomb / spread / funnel / charge / laser）
    std::string weaponKey = "normal";
    switch (activeType) {
    case MemoryType::BOMB:        weaponKey = "bomb";   break;
    case MemoryType::SPREAD:      weaponKey = "spread"; break;
    case MemoryType::CHARGE_SHOT: weaponKey = "charge"; break;
    case MemoryType::FUNNEL:
    case MemoryType::CYBER_BIT:   weaponKey = "funnel"; break;
    case MemoryType::LASER_BEAM:  weaponKey = "laser";  break;
    case MemoryType::NONE:
    default:                      weaponKey = "normal"; break;
    }

    // player/weapon/{weaponKey}/ 以下のモデルを探索し、未配置時は normal へフォールバック
    std::string bodyWeapon = ResolveFirstExistingModel(
        modelMgr,
        BuildWeaponPartCandidates(weaponKey, { "player_weapon" })
    );
    std::string leftTip = ResolveFirstExistingModel(
        modelMgr,
        BuildWeaponPartCandidates(weaponKey, { "player_wing_tip_L", "player_weapon_tip_L", "wing_tip_L" })
    );
    std::string rightTip = ResolveFirstExistingModel(
        modelMgr,
        BuildWeaponPartCandidates(weaponKey, { "player_wing_tip_R", "player_weapon_tip_R", "wing_tip_R" })
    );

    SetWeaponAttachmentModels(bodyWeapon, leftTip, rightTip);
}

Vector4 Player::GetMemoryWeaponColor(MemoryType type) const {
    switch (type) {
    case MemoryType::CYBER_BIT:   return { 1.0f, 0.65f, 0.12f, 1.0f }; // エレクトリックオレンジ
    case MemoryType::CHARGE_SHOT: return { 1.0f, 0.95f, 0.15f, 1.0f }; // ネオンイエロー
    case MemoryType::BOMB:        return { 1.0f, 0.20f, 0.20f, 1.0f }; // ネオンレッド
    case MemoryType::SPREAD:      return { 0.20f, 1.0f, 0.35f, 1.0f }; // ネオングリーン
    case MemoryType::FUNNEL:      return { 0.90f, 0.20f, 1.0f, 1.0f }; // ネオンマゼンタ
    case MemoryType::LASER_BEAM:  return { 0.20f, 0.60f, 1.0f, 1.0f }; // ディープブルー
    case MemoryType::NONE:
    default:                      return color_;
    }
}

void Player::StartWeaponTransformAnim(MemoryType targetType) {
    weaponTransformAnim_.active = true;
    weaponTransformAnim_.hasSwitchedModel = false;
    weaponTransformAnim_.timer = 0.0f;
    weaponTransformAnim_.emitAccum = 0.0f;
    weaponTransformAnim_.targetType = targetType;

    // 開始直後に最初の包み込みパーティクルを即発生させる
    WeaponTransformVfxEvent ev;
    ev.bodyWeaponPos = GetWorldPosition();
    ev.leftTipPos = GetLeftWingPosition();
    ev.rightTipPos = GetRightWingPosition();
    ev.rightAxis = GetWorldRight();
    ev.upAxis = GetWorldUp();
    ev.forwardAxis = GetWorldForward();
    ev.targetColor = GetMemoryWeaponColor(targetType);
    ev.progress = 0.0f;
    ev.isSwitchBurst = false;
    pendingWeaponTransformEvents_.push_back(ev);
}

void Player::EquipMemory(MemoryType type) {
    // 処刑モード・カットシーン中は新規メモリー装備を受け付けない
    if (isExecutionMode_ || isCutsceneActive_) {
        return;
    }

    if (type == MemoryType::NONE) {
        PurgeMemory();
        return;
    }

    // 翼が片方破損している間は、メモリデータのみ保持し武器は切り替えない（通常弾で攻撃可能を維持）
    if (HasBrokenWing()) {
        pendingMemoryType_ = type;
        return;
    }

    pendingMemoryType_ = MemoryType::NONE;
    weaponManager_.EquipWeapon(type);
    // 即座にモデルを変えず、旧モデル白熱→パーティクル包み込み＆移動→新モデル切替演出を開始
    StartWeaponTransformAnim(type);
}

void Player::PurgeMemory() {
    weaponManager_.PurgeMemory();
    pendingMemoryType_ = MemoryType::NONE;
    weaponTransformAnim_.active = false;
    weaponTransformAnim_.hasSwitchedModel = false;
    SyncWeaponPartModels();
}

Vector3 Player::GetWingRootWorldPosition(int wingIndex) const {
    PlayerPart part = (wingIndex == 0) ? PlayerPart::LeftWing : PlayerPart::RightWing;
    return GetPartWorldOBB(part).center;
}

bool Player::DamageWing(PlayerPart wingPart, const Vector3* hitPos) {
    if (isGodMode_ || isDead_ || isRolling_ || isCutsceneActive_ || isExecutionMode_) return false;
    if (wingPart != PlayerPart::LeftWing && wingPart != PlayerPart::RightWing) return false;

    int idx = (wingPart == PlayerPart::LeftWing) ? 0 : 1;
    int otherIdx = 1 - idx;

    // 片翼が既に破損している場合、もう片方の翼は絶対に破損させない（飛行不能の理不尽防止）
    if (wings_[otherIdx].state == WingState::Broken) {
        return false;
    }

    auto& w = wings_[idx];
    if (w.state == WingState::Broken || w.hitCooldown > 0.0f) {
        return false;
    }

    w.hp = (std::max)(0, w.hp - 1);
    w.hitCooldown = 50.0f; // 同一障害物との連続フレーム接触による即破損を防止
    Vector3 fxPos = hitPos ? *hitPos : GetWingRootWorldPosition(idx);

    if (w.hp == 1) {
        // 1回目：損傷警告状態（破損演出は入れず警告色のみ）
        w.state = WingState::Damaged;
        w.damageFlashTimer = 0.25f;
        SoundManager::GetInstance()->PlaySE("small_explosion.mp3", 0.65f);
    } else {
        // 2回目：翼破損（ワイヤーフレーム露出＆三角プリズム大バースト）
        w.state = WingState::Broken;
        w.breakAnimTimer = 1.4f;
        w.damageFlashTimer = 0.65f;
        w.prismEmitTimer = 0.45f; // 初期バーストの余韻後に最初のショート放電が入る
        w.shortFlashTimer = 0.25f;
        w.pendingBurstShorts = 1;
        float wingSign = (idx == 0) ? -1.0f : 1.0f;
        pendingWingVfxEvents_.push_back({ fxPos, GetWorldRight(), GetWorldForward(), wingSign, true, false, wingBreakVfxParams_ });

        // メモリ武器を装備していた場合、翼破損の衝撃でメモリ効果を喪失（通常弾へ強制パージ）
        if (weaponManager_.GetCurrentType() != MemoryType::NONE || pendingMemoryType_ != MemoryType::NONE) {
            weaponManager_.PurgeMemory();
            pendingMemoryType_ = MemoryType::NONE;
            weaponTransformAnim_.active = false;
            weaponTransformAnim_.hasSwitchedModel = false;
            SyncWeaponPartModels();
        }

        // カメラを破損側へ強めにロールパンチ
        float sign = (idx == 0) ? 1.0f : -1.0f;
        cameraPunchAngle_ = sign * 0.11f;
        cameraPunchVelocity_ = sign * 0.48f;
        damageEffectTimer_ = (std::max)(damageEffectTimer_, 0.35f);
        SoundManager::GetInstance()->PlaySE("explosion.mp3", 0.75f);
    }

    return true;
}

void Player::RepairWings() {
    for (int i = 0; i < 2; ++i) {
        auto& w = wings_[i];
        w.state = WingState::Intact;
        w.hp = WingSlot::kMaxHp;
        w.hitCooldown = 0.0f;
        w.breakAnimTimer = 0.0f;
        w.damageFlashTimer = 0.0f;
        w.prismEmitTimer = 0.0f;
        w.shortFlashTimer = 0.0f;
        w.pendingBurstShorts = 0;
        if (w.modelObject) {
            w.modelObject->SetColor(color_);
        }
        if (w.tipModelObject) {
            w.tipModelObject->SetColor(color_);
        }
    }

    // 翼破損中に拾ってデータ保持していたメモリがあれば、翼修復と同時に換装演出付きで自動起動する
    if (pendingMemoryType_ != MemoryType::NONE) {
        MemoryType toEquip = pendingMemoryType_;
        pendingMemoryType_ = MemoryType::NONE;
        weaponManager_.EquipWeapon(toEquip);
        StartWeaponTransformAnim(toEquip);
    } else {
        SyncWeaponPartModels();
    }
    UpdateModularWingObjectsAndColliders(0.0f);
}

void Player::SetColor(const Vector4& color) {
    if (object_) {
        object_->SetColor(color);
    }
    if (bodyWeaponObject_) {
        bodyWeaponObject_->SetColor(color);
    }
    for (int i = 0; i < 2; ++i) {
        if (wings_[i].modelObject) {
            wings_[i].modelObject->SetColor(color);
        }
        if (wings_[i].tipModelObject) {
            wings_[i].tipModelObject->SetColor(color);
        }
    }
}

void Player::SetSelectLightings(int32_t mode) {
    if (object_) {
        object_->SetSelectLightings(mode);
    }
    if (bodyWeaponObject_) {
        bodyWeaponObject_->SetSelectLightings(mode);
    }
    for (int i = 0; i < 2; ++i) {
        if (wings_[i].modelObject) {
            wings_[i].modelObject->SetSelectLightings(mode);
        }
        if (wings_[i].tipModelObject) {
            wings_[i].tipModelObject->SetSelectLightings(mode);
        }
    }
}

void Player::UpdateModularWingObjectsAndColliders(float gameSpeed) {
    const float dtSec = (1.0f / 60.0f) * gameSpeed;

    // 胴体コライダーのサイズを胴体幅へ同期
    if (colliderObject_) {
        Vector3 bodyOffset{}, bodySize{};
        GetPartLocalBox(PlayerPart::Body, bodyOffset, bodySize);
        colliderObject_->SetScale(bodySize);
        colliderObject_->Update();
    }

    // 親 object_ のスケールを打ち消す逆スケール（子配置するコライダー・仮ワイヤーフレーム用）
    float invSX = (std::abs(playerScale_.x) > 0.0001f) ? (1.0f / playerScale_.x) : 1.0f;
    float invSY = (std::abs(playerScale_.y) > 0.0001f) ? (1.0f / playerScale_.y) : 1.0f;
    float invSZ = (std::abs(playerScale_.z) > 0.0001f) ? (1.0f / playerScale_.z) : 1.0f;

    // 装備中メモリ武器に対応する発光カラー（モデルが変化する胴体武器・左右翼端のみに適用）
    MemoryType activeMemType = weaponManager_.GetCurrentType();
    bool hasMemoryColor = (activeMemType != MemoryType::NONE);
    Vector4 memoryWeaponColor = GetMemoryWeaponColor(activeMemType);

    // メモリー取得時の武装換装演出（白→変換先武装色のグラデーション＋奥から手前への全体スキャン→モデル切替→新メモリ色定着）
    bool isTransformActive = weaponTransformAnim_.active && !isCutsceneActive_ && !isDead_;
    float transformProgress = 0.0f;
    int32_t transformPartLighting = hasMemoryColor ? 11 : 8;
    Vector4 transformPartColor = hasMemoryColor ? memoryWeaponColor : color_;

    if (isTransformActive && gameSpeed > 0.0f) {
        weaponTransformAnim_.timer += dtSec;
        weaponTransformAnim_.emitAccum -= dtSec;

        // モデル差し替えタイミング（パーティクルがパーツを包み込んだピークで旧モデル→新モデルへ切替）
        if (!weaponTransformAnim_.hasSwitchedModel && weaponTransformAnim_.timer >= WeaponTransformAnim::kSwitchTime) {
            weaponTransformAnim_.hasSwitchedModel = true;
            SyncWeaponPartModels();

            // モデル切替瞬間の収束バーストVFXを発行
            WeaponTransformVfxEvent burstEv;
            burstEv.bodyWeaponPos = GetWorldPosition();
            burstEv.leftTipPos = GetLeftWingPosition();
            burstEv.rightTipPos = GetRightWingPosition();
            burstEv.rightAxis = GetWorldRight();
            burstEv.upAxis = GetWorldUp();
            burstEv.forwardAxis = GetWorldForward();
            burstEv.targetColor = GetMemoryWeaponColor(weaponTransformAnim_.targetType);
            burstEv.progress = 1.0f;
            burstEv.isSwitchBurst = true;
            pendingWeaponTransformEvents_.push_back(burstEv);
        }

        // 機体の奥（機首側）から手前（機尾側）へ全体を通過するスキャン帯パーティクルを連続放出
        if (weaponTransformAnim_.timer <= WeaponTransformAnim::kScanDuration && weaponTransformAnim_.emitAccum <= 0.0f) {
            weaponTransformAnim_.emitAccum = 0.016f;
            WeaponTransformVfxEvent ev;
            ev.bodyWeaponPos = GetWorldPosition();
            ev.leftTipPos = GetLeftWingPosition();
            ev.rightTipPos = GetRightWingPosition();
            ev.rightAxis = GetWorldRight();
            ev.upAxis = GetWorldUp();
            ev.forwardAxis = GetWorldForward();
            ev.targetColor = GetMemoryWeaponColor(weaponTransformAnim_.targetType);
            ev.progress = std::clamp(weaponTransformAnim_.timer / WeaponTransformAnim::kScanDuration, 0.0f, 1.0f);
            ev.isSwitchBurst = false;
            pendingWeaponTransformEvents_.push_back(ev);
        }

        if (weaponTransformAnim_.timer >= WeaponTransformAnim::kTotalDuration) {
            weaponTransformAnim_.active = false;
            isTransformActive = false;
        }
    }

    if (isTransformActive) {
        Vector4 targetCol = (weaponTransformAnim_.targetType != MemoryType::NONE)
            ? GetMemoryWeaponColor(weaponTransformAnim_.targetType)
            : Vector4{ 0.20f, 1.0f, 0.90f, 1.0f };
        // 白色から変換する武装の色へ奥→手前＆時間経過で滑らかにグラデーション変化する専用シェーダー (case 16)
        transformProgress = std::clamp(weaponTransformAnim_.timer / WeaponTransformAnim::kTotalDuration, 0.0f, 1.0f);
        transformPartLighting = 16;
        transformPartColor = targetCol;
    }

    for (int i = 0; i < 2; ++i) {
        auto& w = wings_[i];
        PlayerPart part = (i == 0) ? PlayerPart::LeftWing : PlayerPart::RightWing;
        Vector3 localOffset{}, localSize{};
        GetPartLocalBox(part, localOffset, localSize);

        if (gameSpeed > 0.0f) {
            if (w.hitCooldown > 0.0f) {
                w.hitCooldown = (std::max)(0.0f, w.hitCooldown - gameSpeed);
            }
            if (w.breakAnimTimer > 0.0f) {
                w.breakAnimTimer = (std::max)(0.0f, w.breakAnimTimer - dtSec);
            }
            if (w.damageFlashTimer > 0.0f) {
                w.damageFlashTimer = (std::max)(0.0f, w.damageFlashTimer - dtSec);
            }
            if (w.shortFlashTimer > 0.0f) {
                w.shortFlashTimer = (std::max)(0.0f, w.shortFlashTimer - dtSec);
            }
            w.glitchPhase += dtSec * 14.0f;

            // 欠損状態（Broken）の翼：常時放出ではなく不定期に一瞬「バチッ！」「バチバチッ！」と回路ショート放電を起こす
            if (!isDead_ && !isCutsceneActive_ && w.state == WingState::Broken) {
                w.prismEmitTimer -= dtSec;
                if (w.prismEmitTimer <= 0.0f) {
                    auto rand01 = []() -> float { return static_cast<float>(std::rand() % 1000) * 0.001f; };
                    float wingSign = (i == 0) ? -1.0f : 1.0f;
                    pendingWingVfxEvents_.push_back({ GetWingRootWorldPosition(i), GetWorldRight(), GetWorldForward(), wingSign, true, true, wingBreakVfxParams_ });

                    // ショート瞬間にワイヤーフレームも一瞬バチッと閃光＆微グリッチ連動
                    w.shortFlashTimer = (std::max)(0.09f, wingBreakVfxParams_.sparkLife * 1.25f);

                    if (w.pendingBurstShorts > 0) {
                        // 2連発「バチバチッ！」用の短い追い放電間隔 (0.07s〜0.16s)
                        --w.pendingBurstShorts;
                        w.prismEmitTimer = 0.07f + rand01() * 0.09f;
                    } else {
                        // 次のショートまでの不規則な休止時間（破損直後の余韻だけ少し発生しやすい）
                        float minGap = (std::max)(0.10f, wingBreakVfxParams_.shortIntervalMin);
                        float maxGap = (std::max)(minGap, wingBreakVfxParams_.shortIntervalMax);
                        float nextWait = minGap + rand01() * (maxGap - minGap);
                        if (w.breakAnimTimer > 0.0f) {
                            nextWait *= 0.45f;
                        }
                        w.prismEmitTimer = nextWait;

                        // 一定確率で次回ショート時に2連発「バチバチッ！」にする
                        float chance = std::clamp(wingBreakVfxParams_.doubleShortChance, 0.0f, 1.0f);
                        if (rand01() < chance) {
                            w.pendingBurstShorts = (rand01() < 0.25f) ? 2 : 1;
                        }
                    }
                }
            }
        }

        // 翼の先端崩壊パラメータ（通常fresnelF0=0.04と分離するため1.0加算）
        // 1回目損傷(Damaged)は崩壊させず警告色のみ。2回目欠損(Broken)で先端側崩壊(1.35f)を適用
        float wingDecayParam = (w.state == WingState::Broken) ? 1.35f : 0.0f;

        // スタート演出・カットシーン中（またはディゾルブ透明化中）は、
        // 胴体 object_ に設定された演出カラー（アルファ・白熱フラッシュ）＆シェーダーを全パーツへ完全同期する
        const Vector4 bodyCurCol = object_ ? object_->GetColor() : color_;
        const int32_t bodyCurLight = object_ ? object_->GetSelectLightings() : 8;
        const bool isSyncingCutsceneVisual = isCutsceneActive_ || (bodyCurCol.w < 0.999f);

        // 1. 胴体武器パーツ（モデルが変化する部位）のカラー＆シェーダー更新
        if (i == 0 && bodyWeaponObject_ && hasBodyWeaponModel_) {
            bodyWeaponObject_->SetScale({ 1.0f, 1.0f, 1.0f });
            if (isSyncingCutsceneVisual) {
                bodyWeaponObject_->SetSelectLightings(bodyCurLight);
                bodyWeaponObject_->SetColor(bodyCurCol);
            } else if (isTransformActive) {
                bodyWeaponObject_->SetSelectLightings(transformPartLighting);
                bodyWeaponObject_->SetColor(transformPartColor);
                bodyWeaponObject_->SetShininess(transformProgress);
            } else {
                bodyWeaponObject_->SetSelectLightings(hasMemoryColor ? 11 : 8);
                if (damageFlashTimer_ > 0.0f) {
                    bodyWeaponObject_->SetColor({ 1.45f, 0.18f, 0.28f, 1.0f });
                } else {
                    bodyWeaponObject_->SetColor(hasMemoryColor ? memoryWeaponColor : color_);
                }
            }
            bodyWeaponObject_->Update();
        }

        // 2. 翼本体（元の機体色を維持しつつ先端崩壊シェーダーを適用）＆翼端パーツ（変化部位のみメモリ色・換装演出適用）
        if (w.modelObject && isUsingModularParts_) {
            if (isSyncingCutsceneVisual) {
                w.modelObject->SetSelectLightings(bodyCurLight);
                w.modelObject->SetColor(bodyCurCol);
                w.modelObject->SetFresnelF0(0.0f);
                w.modelObject->Update();

                if (w.tipModelObject && w.hasTipModel) {
                    w.tipModelObject->SetSelectLightings(bodyCurLight);
                    w.tipModelObject->SetColor(bodyCurCol);
                    w.tipModelObject->SetScale({ 1.0f, 1.0f, 1.0f });
                    w.tipModelObject->Update();
                }
            } else {
                Vector4 wingCol = color_;
                if (damageFlashTimer_ > 0.0f || w.damageFlashTimer > 0.0f) {
                    wingCol = { 1.45f, 0.18f, 0.28f, 1.0f };
                // 1回目損傷時は分かりやすい警告色（赤〜オレンジ脈動）のみ適用
                } else if (w.state == WingState::Damaged) {
                    float pulse = 0.5f + 0.5f * std::sinf(w.glitchPhase * 1.4f);
                    wingCol = { 1.50f + 0.25f * pulse, 0.28f + 0.18f * pulse, 0.12f, 1.0f };
                }
                w.modelObject->SetSelectLightings(8);
                w.modelObject->SetColor(wingCol);
                w.modelObject->SetFresnelF0(wingDecayParam);
                w.modelObject->SetShininess(w.glitchPhase);
                w.modelObject->Update();

                if (w.tipModelObject && w.hasTipModel) {
                    w.tipModelObject->SetScale({ 1.0f, 1.0f, 1.0f });
                    if (isTransformActive) {
                        w.tipModelObject->SetSelectLightings(transformPartLighting);
                        w.tipModelObject->SetColor(transformPartColor);
                        w.tipModelObject->SetShininess(transformProgress);
                    } else {
                        w.tipModelObject->SetSelectLightings(hasMemoryColor ? 11 : 8);
                        if (damageFlashTimer_ > 0.0f || w.damageFlashTimer > 0.0f) {
                            w.tipModelObject->SetColor({ 1.45f, 0.18f, 0.28f, 1.0f });
                        } else {
                            w.tipModelObject->SetColor(hasMemoryColor ? memoryWeaponColor : wingCol);
                        }
                    }
                    w.tipModelObject->Update();
                }
            }
        }

        // 3. 破損・損傷ワイヤーフレーム（背景シアンに対して視認性が高いネオンオレンジ〜エレクトリックレッド）
        if (w.wireframeObject) {
            float glitchJitter = 0.0f;
            Vector4 wireCol = { 1.0f, 0.45f, 0.08f, 1.0f };
            if (w.state == WingState::Broken) {
                float burstRatio = std::clamp(w.breakAnimTimer / 1.4f, 0.0f, 1.0f);
                float shortRatio = std::clamp(w.shortFlashTimer / 0.14f, 0.0f, 1.0f);
                // 破損直後およびショート放電の瞬間だけ軽くグリッチ振動し、普段は根元装甲とズレなく接続して維持
                glitchJitter = (0.14f * burstRatio + 0.065f * shortRatio) * std::sinf(w.glitchPhase * (shortRatio > 0.0f ? 6.5f : 2.7f));
                float pulse = 0.5f + 0.5f * std::sinf(w.glitchPhase * 0.9f);
                // シアン系背景に映えるネオンオレンジ〜レッド＋ショート瞬間はエレクトリックホワイト〜シアンへ一瞬閃光
                float baseR = 1.0f;
                float baseG = (1.0f - burstRatio) * (0.38f + 0.26f * pulse) + burstRatio * (0.16f + 0.48f * pulse);
                float baseB = 0.06f + 0.08f * burstRatio;
                wireCol = {
                    baseR + 0.45f * shortRatio,
                    baseG + (1.35f - baseG) * (shortRatio * 0.85f),
                    baseB + (1.50f - baseB) * (shortRatio * 0.90f),
                    1.0f
                };
            } else if (w.state == WingState::Damaged) {
                float pulse = 0.5f + 0.5f * std::sinf(w.glitchPhase * 1.4f);
                glitchJitter = 0.02f * std::sinf(w.glitchPhase * 3.1f);
                wireCol = { 1.0f, 0.55f + 0.22f * pulse, 0.08f, 1.0f };
            }
            w.wireframeObject->SetColor(wireCol);

            if (w.hasDedicatedModel) {
                // 装甲が残っている根元側ではワイヤーフレームを非表示にし、崩壊した先端側だけ露出させる
                w.wireframeObject->SetFresnelF0(wingDecayParam);
                w.wireframeObject->SetTranslate({ glitchJitter, glitchJitter * 0.4f, 0.0f });
                w.wireframeObject->SetScale({ 1.0f, 1.0f, 1.0f });
            } else {
                w.wireframeObject->SetFresnelF0(0.0f);
                w.wireframeObject->SetTranslate({
                    (localOffset.x + glitchJitter) * invSX,
                    (localOffset.y + glitchJitter * 0.4f) * invSY,
                    localOffset.z * invSZ
                });
                w.wireframeObject->SetScale({
                    localSize.x * invSX,
                    localSize.y * invSY,
                    localSize.z * invSZ
                });
            }
            w.wireframeObject->Update();

            if (w.tipWireframeObject && w.hasTipModel && w.hasDedicatedModel) {
                // 翼端パーツは最先端のため全体がワイヤーフレーム露出
                w.tipWireframeObject->SetFresnelF0(0.0f);
                w.tipWireframeObject->SetColor(wireCol);
                w.tipWireframeObject->Update();
            }
        }

        // 3. 翼デバッグコライダーの更新
        if (w.colliderObject) {
            w.colliderObject->SetTranslate({
                localOffset.x * invSX,
                localOffset.y * invSY,
                localOffset.z * invSZ
            });
            w.colliderObject->SetScale({
                localSize.x * invSX,
                localSize.y * invSY,
                localSize.z * invSZ
            });
            w.colliderObject->Update();
        }
    }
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
    const float dtSec = (1.0f / 60.0f) * gameSpeed;
    if (damageEffectTimer_ > 0.0f) {
        damageEffectTimer_ = (std::max)(0.0f, damageEffectTimer_ - dtSec);
    }
    if (damageFlashTimer_ > 0.0f) {
        damageFlashTimer_ = (std::max)(0.0f, damageFlashTimer_ - dtSec);
        if (object_) {
            object_->SetColor({ 1.45f, 0.12f, 0.28f, 1.0f });
        }
    } else if (isDamageFlashing_) {
        isDamageFlashing_ = false;
        if (object_) {
            object_->SetColor({ 1.0f, 1.0f, 1.0f, 1.0f });
        }
    }
    if (std::abs(cameraPunchAngle_) > 0.0001f || std::abs(cameraPunchVelocity_) > 0.0001f) {
        float accel = -180.0f * cameraPunchAngle_ - 14.0f * cameraPunchVelocity_;
        cameraPunchVelocity_ += accel * dtSec;
        cameraPunchAngle_ += cameraPunchVelocity_ * dtSec;
        if (std::abs(cameraPunchAngle_) < 0.0005f && std::abs(cameraPunchVelocity_) < 0.002f) {
            cameraPunchAngle_ = 0.0f;
            cameraPunchVelocity_ = 0.0f;
        }
    }

    object_->Update();
    
    if (accessory_) {
        Quaternion qRot = Quaternion::Multiply(
            Quaternion::FromAxisAngle({ 0.0f, 1.0f, 0.0f }, 0.05f * gameSpeed),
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

    for (int i = 0; i < MAX_MISSILES; ++i) {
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
    if (!isCutsceneActive_ && invincibilityTimer_ > 0.0f) {
        if (std::fmod(invincibilityTimer_ / 4.0f, 2.0f) < 1.0f) {
            shouldDrawPlayer = false;
        }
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
                if (wings_[i].state != WingState::Broken && wings_[i].hasTipModel && wings_[i].tipModelObject) {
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
                if (!wingBroken && currentWeapon_ == WeaponType::MISSILE && missileReloadTimer_ <= 0.0f) {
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
            if (w.state == WingState::Broken) {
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
        for (int i = 0; i < MAX_AFTER_IMAGES; ++i) {
            if (rollAfterImages_[i].active && rollAfterImages_[i].object) {
                hasActiveAfterImage = true;
                break;
            }
        }
        if (hasActiveAfterImage) {
            object3dCommon_->SetWireframeDrawSetting();
            for (int i = 0; i < MAX_AFTER_IMAGES; ++i) {
                if (rollAfterImages_[i].active && rollAfterImages_[i].object) {
                    rollAfterImages_[i].object->Draw();
                }
            }
            object3dCommon_->SetCommonDrawSetting();
        }
    }

    for (int i = 0; i < MAX_MISSILES; ++i) {
        // if (lockOnReticles_[i]) lockOnReticles_[i]->Draw();
    }
}

// -------------------------------------------------------------
// 接地マーカー（プロジェクションシャドウ）更新処理
// -------------------------------------------------------------
void Player::UpdateGroundMarker() {
    if (!groundMarkerObject_) return;

    // 自機の地上高度を算出（playerLimitYMin_ を地面基準面とする）
    float groundLevelY = playerLimitYMin_ - 0.45f;
    float currentY = logicalPosition_.y;
    float altitude = (std::max)(0.0f, currentY - groundLevelY);
    float maxAltitude = (std::max)(1.0f, playerLimitYMax_ - groundLevelY);
    float altitudeRatio = (std::clamp)(altitude / maxAltitude, 0.0f, 1.0f);

    // 高度に応じた動的スケール：
    // 地面近くではコンパクトに締まり (2.2m)、上昇するほど淡く広がる (3.8m)
    float markerScale = 2.2f + 1.6f * altitudeRatio;
    groundMarkerObject_->SetScale({ markerScale, 1.0f, markerScale });

    // 投影位置：Xは自機の直下、Yは地面直上、Zは自機と同等（わずかに前方に配置して視認性向上）
    float markerZ = logicalPosition_.z + 0.5f;
    groundMarkerObject_->SetTranslate({ logicalPosition_.x, groundLevelY, markerZ });

    // 自機のバンク角（左右ロール傾き）に連動してマーカーもクォータニオンで回転し姿勢を投影
    groundMarkerObject_->SetRotationQuaternion(Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, currentBank_ * 0.45f));

    // 高度に応じた透明度（アルファ減衰）：
    // 地面近くでは鮮烈に発光（0.88f）、上空では淡く溶け込む（0.22f）
    float alpha = 0.88f - 0.66f * altitudeRatio;
    groundMarkerObject_->SetColor({ 0.0f, 0.92f, 1.0f, alpha });

    groundMarkerObject_->Update();
}

// -------------------------------------------------------------
// ツインバーニア（推進噴射炎コーン）更新処理
// -------------------------------------------------------------
void Player::UpdateVerniers(float gameSpeed) {
    if (!vernierLeft_ || !vernierRight_) return;

    static float vernierPulsePhase = 0.0f;
    vernierPulsePhase += 0.35f * gameSpeed;
    float pulse = 1.0f + 0.08f * std::sinf(vernierPulsePhase);

    // ブースト中判定
    bool boostActive = isBoosting_ || isCutsceneActive_;

    // コーンの基本スケールとカラー
    float baseScaleZ = boostActive ? 2.4f : 1.25f;
    float scaleX = boostActive ? 0.55f : 0.42f;
    Vector3 vernierScale = { scaleX * pulse, scaleX * pulse, baseScaleZ * pulse };

    Vector4 vernierColor;
    if (boostActive) {
        // ブースト時：超高温ネオンオレンジ〜マゼンタ
        vernierColor = { 1.0f, 0.38f, 0.08f, 1.0f };
    } else {
        // 通常時：鮮烈なネオンシアン＋白ハイライト
        vernierColor = { 0.30f, 0.90f, 1.0f, 0.92f };
    }

    vernierLeft_->SetScale(vernierScale);
    vernierRight_->SetScale(vernierScale);

    vernierLeft_->SetColor(vernierColor);
    vernierRight_->SetColor(vernierColor);

    vernierLeft_->Update();
    vernierRight_->Update();
}

// -------------------------------------------------------------
// ロール回避残像（アフターイメージ）更新処理
// -------------------------------------------------------------
void Player::UpdateRollAfterImages(float gameSpeed, Object3d* parentCamera) {
    // ロール中の残像スポーン処理
    if (isRolling_ && rollTimer_ > 0.0f) {
        rollAfterImageSpawnTimer_ -= gameSpeed;
        if (rollAfterImageSpawnTimer_ <= 0.0f) {
            rollAfterImageSpawnTimer_ = 2.5f; // 約2〜3フレームごとに1体スポーン

            // 空きスロットまたは最も古いスロットを探す
            int targetIdx = -1;
            float maxAge = -1.0f;
            for (int i = 0; i < MAX_AFTER_IMAGES; ++i) {
                if (!rollAfterImages_[i].active) {
                    targetIdx = i;
                    break;
                }
                if (rollAfterImages_[i].lifeTimer > maxAge) {
                    maxAge = rollAfterImages_[i].lifeTimer;
                    targetIdx = i;
                }
            }

            if (targetIdx >= 0) {
                auto& img = rollAfterImages_[targetIdx];
                img.active = true;
                img.lifeTimer = 0.0f;
                img.maxLife = 12.0f; // 約0.2秒（12フレーム）

                if (img.object) {
                    if (parentCamera) {
                        img.object->SetParent(parentCamera);
                    }
                    // 現在の自機の姿勢（Translate, Quaternion Rotation, Scale）をスナップショット記録
                    img.object->SetTranslate(object_->GetTranslate());
                    img.object->SetRotationQuaternion(object_->GetRotationQuaternion());
                    img.object->SetScale(object_->GetScale());
                }
            }
        }
    } else {
        rollAfterImageSpawnTimer_ = 0.0f;
    }

    // 既存残像の寿命進行とフェードアウト
    for (int i = 0; i < MAX_AFTER_IMAGES; ++i) {
        if (!rollAfterImages_[i].active) continue;

        rollAfterImages_[i].lifeTimer += gameSpeed;
        if (rollAfterImages_[i].lifeTimer >= rollAfterImages_[i].maxLife) {
            rollAfterImages_[i].active = false;
            continue;
        }

        // 残り寿命に応じたアルファフェードアウト (0.65f -> 0.0f)
        float lifeRatio = rollAfterImages_[i].lifeTimer / rollAfterImages_[i].maxLife;
        float alpha = 0.65f * (1.0f - lifeRatio);

        if (rollAfterImages_[i].object) {
            // クールな半透明ネオンシアン（加算合成的に残像が浮かぶ）
            rollAfterImages_[i].object->SetColor({ 0.15f, 0.85f, 1.0f, alpha });
            rollAfterImages_[i].object->Update();
        }
    }
}

void Player::DrawCollider() {
    if (colliderObject_) {
        colliderObject_->Draw();
    }
    // 破損していない翼のコライダーのみ描画（破損した翼の当たり判定消失を可視化）
    for (int i = 0; i < 2; ++i) {
        if (wings_[i].state != WingState::Broken && wings_[i].colliderObject) {
            wings_[i].colliderObject->Draw();
        }
    }
}

void Player::SetReticleColor(const Vector4& color) {
    reticleColor_ = color;
    if (reticle_) {
        reticle_->SetColor(reticleColor_);
    }
    if (frontReticle_) {
        frontReticle_->SetColor({ 1.0f, 0.25f, 0.25f, 0.95f });
    }
}

Vector3 Player::GetReticleWorldPosition() const {
    if (!reticle_) return {0,0,0};
    const Matrix4x4& mat = reticle_->GetmatWorld();
    return { mat.m[3][0], mat.m[3][1], mat.m[3][2] };
}

Vector3 Player::GetFrontReticleWorldPosition() const {
    if (!object_) return { 0, 0, 0 };
    const Matrix4x4& wMat = object_->GetmatWorld();
    Vector3 shipPos = { wMat.m[3][0], wMat.m[3][1], wMat.m[3][2] };

    // Parent (camera) forward vector without ship aim skew
    Vector3 forward = { 0.0f, 0.0f, 1.0f };
    if (object_->GetParent()) {
        const Matrix4x4& pMat = object_->GetParent()->GetmatWorld();
        forward = { pMat.m[2][0], pMat.m[2][1], pMat.m[2][2] };
        float len = std::sqrt(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
        if (len > 0.0001f) {
            forward.x /= len;
            forward.y /= len;
            forward.z /= len;
        }
    }

    // Position front reticle forward (Z+9m) from ship
    float frontDist = 9.0f;
    return Vector3{
        shipPos.x + forward.x * frontDist,
        shipPos.y + forward.y * frontDist + 0.35f,
        shipPos.z + forward.z * frontDist
    };
}

// -------------------------------------------------------------
// 照準のZ深度適応・エイムアシスト・ヒット確信フィードバック処理
// -------------------------------------------------------------
void Player::UpdateReticleAndAimAssist(const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, float gameSpeed) {
    if (!reticle_) return;

    Vector3 playerWorldPos = GetWorldPosition();
    Vector3 reticleWorldPos = GetReticleWorldPosition();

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
    float bestProjDist = dynamicReticleDistance_;

    // 1. 通常敵のスキャン
    for (const auto& enemy : enemies) {
        if (!enemy || enemy->IsDead()) continue;

        Vector3 ePos = enemy->GetColliderCenter();
        Vector3 toE = { ePos.x - playerWorldPos.x, ePos.y - playerWorldPos.y, ePos.z - playerWorldPos.z };
        float projDist = toE.x * aimDir.x + toE.y * aimDir.y + toE.z * aimDir.z;

        // 自機の前方の実効交戦距離（10m 〜 130m）内の敵のみスキャン
        if (projDist < 10.0f || projDist > 130.0f) continue;

        Vector3 closestPt = {
            playerWorldPos.x + aimDir.x * projDist,
            playerWorldPos.y + aimDir.y * projDist,
            playerWorldPos.z + aimDir.z * projDist
        };

        Vector3 diff = { ePos.x - closestPt.x, ePos.y - closestPt.y, ePos.z - closestPt.z };
        float offsetDist = std::sqrtf(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);

        // 照準枠の許容半径（プレイヤーが自力で狙って撃つ感覚を重視したタイトな判定: 50mで約2.9m）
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

            // ボス実効射程（10m 〜 280m：全長130m超の全車両をマルチロックオン可能に拡大）
            if (projDist < 10.0f || projDist > 280.0f) continue;

            Vector3 closestPt = {
                playerWorldPos.x + aimDir.x * projDist,
                playerWorldPos.y + aimDir.y * projDist,
                playerWorldPos.z + aimDir.z * projDist
            };

            Vector3 diff = { bPos.x - closestPt.x, bPos.y - closestPt.y, bPos.z - closestPt.z };
            float offsetDist = std::sqrtf(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
            // 巨大車両のサイズ（幅約19m）に合わせて適度に照準吸い付き範囲を確保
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
        isTargetInReticle_ = true;
        reticleHoverEnemy_ = bestEnemy;
        reticleHoverBoss_ = bestBoss;
        reticleHoverCarriage_ = bestCarriage;
        reticleHoverTargetPos_ = bestTargetPos;

        // 敵のメッシュ厚み・半径（通常敵: 約5〜6m、ボス車体: 約14m）を差し引き、
        // 必ず敵のモデル前面（手前側）に照準枠を配置。敵の立体モデルに埋もれてオクルード（消滅）するのを完全に防止！
        float frontMargin = (bestBoss != nullptr) ? 14.0f : 6.0f;
        float targetDist = std::clamp(bestProjDist - frontMargin, 20.0f, 220.0f);
        dynamicReticleDistance_ += (targetDist - dynamicReticleDistance_) * 0.35f * gameSpeed;

        // 初回捕捉時：スナップ収束アニメーション開始
        if (!prevTargetInReticle_) {
            reticleSnapAnimTimer_ = 1.0f;
        }
    } else {
        isTargetInReticle_ = false;
        reticleHoverEnemy_ = nullptr;
        reticleHoverBoss_ = nullptr;
        reticleHoverCarriage_ = -1;

        // 敵がいない時は標準距離 45.0f へスムーズに復帰
        dynamicReticleDistance_ += (45.0f - dynamicReticleDistance_) * 0.12f * gameSpeed;
    }

    // スナップ収束アニメーションタイマー更新
    if (reticleSnapAnimTimer_ > 0.0f) {
        reticleSnapAnimTimer_ -= 0.12f * gameSpeed;
        if (reticleSnapAnimTimer_ < 0.0f) reticleSnapAnimTimer_ = 0.0f;
    }

    // 距離に応じた視覚スケール補正（遠くの敵でもレティクルが極小にならず敵を囲めるよう調整）
    float distScaleFactor = std::clamp(dynamicReticleDistance_ / 32.0f, 1.0f, 2.8f);

    if (isTargetInReticle_) {
        // ヒット確信フィードバック：どんな背景・敵色の上でも際立つ超高輝度ネオンエレクトリックゴールド（黄色）
        SetReticleColor({ 1.0f, 0.95f, 0.15f, 1.0f });

        // スナップ収束演出：捉えた瞬間にキュッと収束（0.88倍）してから、敵を囲む迫力あるサイズに弾む
        float snapScale = 1.25f;
        if (reticleSnapAnimTimer_ > 0.0f) {
            snapScale = 0.88f + 0.37f * (1.0f - reticleSnapAnimTimer_);
        } else {
            // ロックオン中の微細なパルス（脈動）
            static float pulsePhase = 0.0f;
            pulsePhase += 0.15f * gameSpeed;
            snapScale = 1.25f + 0.06f * std::sinf(pulsePhase);
        }

        Vector3 finalScale = {
            baseReticleScale_.x * distScaleFactor * snapScale,
            baseReticleScale_.y * distScaleFactor * snapScale,
            baseReticleScale_.z * distScaleFactor * snapScale
        };
        reticle_->SetScale(finalScale);
    } else {
        // 通常状態：地形（シアン・白系）に対して最大の補色コントラストを発揮するエレクトリックオレンジ
        SetReticleColor({ 1.0f, 0.58f, 0.08f, 0.95f });
        Vector3 finalScale = {
            baseReticleScale_.x * distScaleFactor,
            baseReticleScale_.y * distScaleFactor,
            baseReticleScale_.z * distScaleFactor
        };
        reticle_->SetScale(finalScale);
    }

    prevTargetInReticle_ = isTargetInReticle_;
}

// プレイヤーの移動とカメラ追従処理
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
    std::ifstream file(filepath);
    if (file.is_open()) {
        nlohmann::json j;
        file >> j;
        if (j.contains("speed")) speed_ = j["speed"];
        if (j.contains("reticleSpeed")) reticleSpeed_ = j["reticleSpeed"];
        if (j.contains("moveLimitX")) moveLimitX_ = j["moveLimitX"];
        if (j.contains("moveLimitY")) moveLimitY_ = j["moveLimitY"];
        if (j.contains("attackInterval")) attackInterval_ = j["attackInterval"];
        if (j.contains("rollMaxTime")) rollMaxTime_ = j["rollMaxTime"];
        if (j.contains("playerLimitX")) { playerLimitX_ = j["playerLimitX"]; targetLimitX_ = playerLimitX_; }
        if (j.contains("playerLimitYMin")) { playerLimitYMin_ = j["playerLimitYMin"]; targetLimitYMin_ = playerLimitYMin_; }
        if (j.contains("playerLimitYMax")) { playerLimitYMax_ = j["playerLimitYMax"]; targetLimitYMax_ = playerLimitYMax_; }
        if (j.contains("followSpeed")) followSpeed_ = j["followSpeed"];
        if (j.contains("bulletSpeed")) bulletSpeed_ = j["bulletSpeed"];
        if (j.contains("modelName")) modelName_ = j["modelName"];
        if (j.contains("reflection")) reflection_ = j["reflection"];
        if (j.contains("playerScale")) {
            playerScale_ = { j["playerScale"][0], j["playerScale"][1], j["playerScale"][2] };
        }
        if (j.contains("colliderSize")) {
            colliderSize_ = { j["colliderSize"][0], j["colliderSize"][1], j["colliderSize"][2] };
            if (colliderObject_) {
                colliderObject_->SetScale(colliderSize_);
            }
        }
        if (j.contains("bodyColliderWidth")) {
            bodyColliderWidth_ = j["bodyColliderWidth"];
        }
        if (j.contains("wingColliderSize")) {
            auto arr = j["wingColliderSize"];
            if (arr.is_array() && arr.size() == 3) {
                wingColliderSize_ = { arr[0], arr[1], arr[2] };
            }
        }
        if (j.contains("wingColliderOffset")) {
            auto arr = j["wingColliderOffset"];
            if (arr.is_array() && arr.size() == 3) {
                wingColliderOffset_ = { arr[0], arr[1], arr[2] };
            }
        }
        if (j.contains("wingShortVfx") && j["wingShortVfx"].is_object()) {
            const auto& v = j["wingShortVfx"];
            if (v.contains("shortIntervalMin"))  wingBreakVfxParams_.shortIntervalMin = v["shortIntervalMin"];
            if (v.contains("shortIntervalMax"))  wingBreakVfxParams_.shortIntervalMax = v["shortIntervalMax"];
            if (v.contains("doubleShortChance")) wingBreakVfxParams_.doubleShortChance = v["doubleShortChance"];
            if (v.contains("sparkCount"))        wingBreakVfxParams_.sparkCount = v["sparkCount"];
            if (v.contains("sparkLength"))       wingBreakVfxParams_.sparkLength = v["sparkLength"];
            if (v.contains("sparkLife"))         wingBreakVfxParams_.sparkLife = v["sparkLife"];
            if (v.contains("emitCount"))         wingBreakVfxParams_.emitCount = v["emitCount"];
            if (v.contains("scaleMin"))          wingBreakVfxParams_.scaleMin = v["scaleMin"];
            if (v.contains("scaleMax"))          wingBreakVfxParams_.scaleMax = v["scaleMax"];
            if (v.contains("lifeMin"))           wingBreakVfxParams_.lifeMin = v["lifeMin"];
            if (v.contains("lifeMax"))           wingBreakVfxParams_.lifeMax = v["lifeMax"];
            if (v.contains("backSpeed"))         wingBreakVfxParams_.backSpeed = v["backSpeed"];
            if (v.contains("spreadSpeed"))       wingBreakVfxParams_.spreadSpeed = v["spreadSpeed"];
            if (v.contains("drag"))              wingBreakVfxParams_.drag = v["drag"];
            if (v.contains("playerFollowRate"))  wingBreakVfxParams_.playerFollowRate = v["playerFollowRate"];
            if (v.contains("spawnOffsetX"))      wingBreakVfxParams_.spawnOffsetX = v["spawnOffsetX"];
            if (v.contains("spawnAreaWidth"))    wingBreakVfxParams_.spawnAreaWidth = v["spawnAreaWidth"];
            if (v.contains("spawnAreaDepth"))    wingBreakVfxParams_.spawnAreaDepth = v["spawnAreaDepth"];
            if (v.contains("spawnAreaHeight"))   wingBreakVfxParams_.spawnAreaHeight = v["spawnAreaHeight"];
        }
        if (j.contains("hp")) {
            hp_ = j["hp"];
        }
        if (j.contains("maxHp")) {
            maxHp_ = j["maxHp"];
        }
        if (j.contains("color")) {
            auto c = j["color"];
            if (c.is_array() && c.size() == 4) {
                color_ = { c[0], c[1], c[2], c[3] };
            }
        }
        if (j.contains("modelPosOffset")) {
            auto arr = j["modelPosOffset"];
            if (arr.is_array() && arr.size() == 3) modelPosOffset_ = { arr[0], arr[1], arr[2] };
        }
        if (j.contains("modelRotOffset")) {
            auto arr = j["modelRotOffset"];
            if (arr.is_array() && arr.size() == 3) modelRotOffset_ = { arr[0], arr[1], arr[2] };
        }
        if (j.contains("terrainKnockbackPower")) terrainKnockbackPower_ = j["terrainKnockbackPower"];
        if (j.contains("terrainPushMargin")) terrainPushMargin_ = j["terrainPushMargin"];
        if (j.contains("terrainCollisionRadius")) terrainCollisionRadius_ = j["terrainCollisionRadius"];
        if (j.contains("lockOnCompleteTime")) lockOnCompleteTime_ = j["lockOnCompleteTime"];
        if (j.contains("lockOnInterval")) lockOnInterval_ = j["lockOnInterval"];
        if (j.contains("missileReloadTime")) missileReloadTime_ = j["missileReloadTime"];
        if (j.contains("lockOnMaxDistance")) lockOnMaxDistance_ = j["lockOnMaxDistance"];
        file.close();
        
        if (object_) {
            ApplyModularPartModels();
            object_->SetColor(color_);
            object_->SetEnvironmentCoefficient(reflection_ ? 1.0f : 0.0f);
            if (accessory_) {
                accessory_->SetParent(object_.get());
            }
            UpdateModularWingObjectsAndColliders(0.0f);
        }
    }
}

void Player::SaveSettings(const std::string& filepath) {
    nlohmann::json j;
    j["speed"] = speed_;
    j["reticleSpeed"] = reticleSpeed_;
    j["moveLimitX"] = moveLimitX_;
    j["moveLimitY"] = moveLimitY_;
    j["attackInterval"] = attackInterval_;
    j["rollMaxTime"] = rollMaxTime_;
    j["playerLimitX"] = playerLimitX_;
    j["playerLimitYMin"] = playerLimitYMin_;
    j["playerLimitYMax"] = playerLimitYMax_;
    j["followSpeed"] = followSpeed_;
    j["bulletSpeed"] = bulletSpeed_;
    j["modelName"] = modelName_;
    j["reflection"] = reflection_;
    j["color"] = { color_.x, color_.y, color_.z, color_.w };
    j["modelPosOffset"] = { modelPosOffset_.x, modelPosOffset_.y, modelPosOffset_.z };
    j["modelRotOffset"] = { modelRotOffset_.x, modelRotOffset_.y, modelRotOffset_.z };
    j["playerScale"] = { playerScale_.x, playerScale_.y, playerScale_.z };
    j["colliderSize"] = { colliderSize_.x, colliderSize_.y, colliderSize_.z };
    j["bodyColliderWidth"] = bodyColliderWidth_;
    j["wingColliderSize"] = { wingColliderSize_.x, wingColliderSize_.y, wingColliderSize_.z };
    j["wingColliderOffset"] = { wingColliderOffset_.x, wingColliderOffset_.y, wingColliderOffset_.z };
    j["wingShortVfx"] = {
        { "shortIntervalMin", wingBreakVfxParams_.shortIntervalMin },
        { "shortIntervalMax", wingBreakVfxParams_.shortIntervalMax },
        { "doubleShortChance", wingBreakVfxParams_.doubleShortChance },
        { "sparkCount", wingBreakVfxParams_.sparkCount },
        { "sparkLength", wingBreakVfxParams_.sparkLength },
        { "sparkLife", wingBreakVfxParams_.sparkLife },
        { "emitCount", wingBreakVfxParams_.emitCount },
        { "scaleMin", wingBreakVfxParams_.scaleMin },
        { "scaleMax", wingBreakVfxParams_.scaleMax },
        { "lifeMin", wingBreakVfxParams_.lifeMin },
        { "lifeMax", wingBreakVfxParams_.lifeMax },
        { "backSpeed", wingBreakVfxParams_.backSpeed },
        { "spreadSpeed", wingBreakVfxParams_.spreadSpeed },
        { "drag", wingBreakVfxParams_.drag },
        { "playerFollowRate", wingBreakVfxParams_.playerFollowRate },
        { "spawnOffsetX", wingBreakVfxParams_.spawnOffsetX },
        { "spawnAreaWidth", wingBreakVfxParams_.spawnAreaWidth },
        { "spawnAreaDepth", wingBreakVfxParams_.spawnAreaDepth },
        { "spawnAreaHeight", wingBreakVfxParams_.spawnAreaHeight }
    };
    j["hp"] = hp_;
    j["maxHp"] = maxHp_;
    j["terrainKnockbackPower"] = terrainKnockbackPower_;
    j["terrainPushMargin"] = terrainPushMargin_;
    j["terrainCollisionRadius"] = terrainCollisionRadius_;
    j["lockOnCompleteTime"] = lockOnCompleteTime_;
    j["lockOnInterval"] = lockOnInterval_;
    j["missileReloadTime"] = missileReloadTime_;
    j["lockOnMaxDistance"] = lockOnMaxDistance_;

    std::filesystem::path p(filepath);
    if (p.has_parent_path()) {
        std::filesystem::create_directories(p.parent_path());
    }

    std::ofstream file(filepath);
    if (file.is_open()) {
        file << j.dump(4);
        file.close();
    }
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
#ifdef USE_IMGUI
    // デバッグ・チート機能
    if (ImGui::CollapsingHeader("Debug & Cheats", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("ゴッドモード (無敵 / God Mode)", &isGodMode_);
        ImGui::SameLine();
        if (ImGui::Button("HP 全快 (Heal Full)")) {
            hp_ = maxHp_;
            isDead_ = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("即死 (Instant Kill)")) {
            hp_ = 0;
            isDead_ = true;
        }

        ImGui::DragInt("HP", &hp_, 10, 0, 10000);
        ImGui::DragInt("Max HP", &maxHp_, 10, 1, 10000);
        ImGui::Checkbox("ダブルショット (Double Shot)", &isDoubleShot_);

        ImGui::Separator();
        ImGui::Text("【翼破損＆モジュラーパーツ (Wing Damage)】");
        auto wingStateName = [](WingState s) -> const char* {
            switch (s) {
            case WingState::Intact:  return "正常 (INTACT)";
            case WingState::Damaged: return "損傷警告 (DAMAGED)";
            case WingState::Broken:  return "破損 (BROKEN)";
            default:                 return "UNKNOWN";
            }
        };
        ImGui::Text("モデル構成: %s", isUsingModularParts_ ? "分割パーツ (body + wing_L/R)" : "単一フォールバック (player.obj)");
        ImGui::Text("左翼: %s [HP %d/%d] | 右翼: %s [HP %d/%d]",
            wingStateName(wings_[0].state), wings_[0].hp, WingSlot::kMaxHp,
            wingStateName(wings_[1].state), wings_[1].hp, WingSlot::kMaxHp);
        if (ImGui::Button("左翼ダメージ")) {
            wings_[0].hitCooldown = 0.0f;
            DamageWing(PlayerPart::LeftWing);
        }
        ImGui::SameLine();
        if (ImGui::Button("右翼ダメージ")) {
            wings_[1].hitCooldown = 0.0f;
            DamageWing(PlayerPart::RightWing);
        }
        ImGui::SameLine();
        if (ImGui::Button("両翼修復 (Repair)")) {
            RepairWings();
        }

        ImGui::Spacing();
        ImGui::Text("■ 翼・胴体コライダー調整 (Wing Collider)");
        bool colliderChanged = false;
        colliderChanged |= ImGui::DragFloat("胴体幅 (Body Width)", &bodyColliderWidth_, 0.05f, 0.2f, 6.0f, "%.2f");
        colliderChanged |= ImGui::DragFloat3("翼サイズ (W / H / D)", &wingColliderSize_.x, 0.05f, 0.1f, 8.0f, "%.2f");
        colliderChanged |= ImGui::DragFloat3("翼オフセット (X鏡像 / Y / Z)", &wingColliderOffset_.x, 0.05f, -5.0f, 5.0f, "%.2f");
        if (colliderChanged) {
            UpdateModularWingObjectsAndColliders(0.0f);
        }
        if (ImGui::Button("翼コライダー設定を保存 (Save JSON)")) {
            SaveSettings("resources/json/player/player_settings.json");
        }
        ImGui::SameLine();
        if (ImGui::Button("再読込 (Reload JSON)")) {
            LoadSettings("resources/json/player/player_settings.json");
        }

        ImGui::Spacing();
        if (ImGui::TreeNode("■ 翼破損ショート演出調整 (Wing Short VFX)")) {
            ImGui::SliderFloat("最小休止間隔 (Interval Min s)", &wingBreakVfxParams_.shortIntervalMin, 0.15f, 3.00f, "%.2f s");
            ImGui::SliderFloat("最大休止間隔 (Interval Max s)", &wingBreakVfxParams_.shortIntervalMax, 0.25f, 5.00f, "%.2f s");
            if (wingBreakVfxParams_.shortIntervalMax < wingBreakVfxParams_.shortIntervalMin) {
                wingBreakVfxParams_.shortIntervalMax = wingBreakVfxParams_.shortIntervalMin;
            }
            ImGui::SliderFloat("連発ショート確率 (Double Chance)", &wingBreakVfxParams_.doubleShortChance, 0.0f, 1.0f, "%.2f");

            ImGui::Separator();
            ImGui::SliderInt("放電アーク本数 (Spark Count)", &wingBreakVfxParams_.sparkCount, 1, 16);
            ImGui::SliderFloat("放電アーク長さ (Spark Length)", &wingBreakVfxParams_.sparkLength, 0.20f, 2.50f, "%.2f");
            ImGui::SliderFloat("放電アーク寿命 (Spark Life s)", &wingBreakVfxParams_.sparkLife, 0.04f, 0.35f, "%.3f s");

            ImGui::Separator();
            ImGui::SliderInt("デジタル火花数 (Prism Count)", &wingBreakVfxParams_.emitCount, 0, 16);
            ImGui::SliderFloat("火花 最小サイズ (Scale Min)", &wingBreakVfxParams_.scaleMin, 0.02f, 0.30f, "%.2f");
            ImGui::SliderFloat("火花 最大サイズ (Scale Max)", &wingBreakVfxParams_.scaleMax, 0.03f, 0.45f, "%.2f");
            if (wingBreakVfxParams_.scaleMax < wingBreakVfxParams_.scaleMin) {
                wingBreakVfxParams_.scaleMax = wingBreakVfxParams_.scaleMin;
            }
            ImGui::SliderFloat("火花 最小寿命 (Life Min s)", &wingBreakVfxParams_.lifeMin, 0.04f, 0.60f, "%.2f s");
            ImGui::SliderFloat("火花 最大寿命 (Life Max s)", &wingBreakVfxParams_.lifeMax, 0.06f, 0.80f, "%.2f s");
            if (wingBreakVfxParams_.lifeMax < wingBreakVfxParams_.lifeMin) {
                wingBreakVfxParams_.lifeMax = wingBreakVfxParams_.lifeMin;
            }
            ImGui::SliderFloat("後方流れ速度 (Back Speed)", &wingBreakVfxParams_.backSpeed, 0.0f, 8.0f, "%.2f");
            ImGui::SliderFloat("拡散速度 (Spread Speed)", &wingBreakVfxParams_.spreadSpeed, 0.0f, 8.0f, "%.2f");
            ImGui::SliderFloat("減速/抵抗 (Drag)", &wingBreakVfxParams_.drag, 0.0f, 8.0f, "%.2f");
            ImGui::SliderFloat("自機追従率 (Follow Rate)", &wingBreakVfxParams_.playerFollowRate, 0.0f, 1.0f, "%.2f");
            ImGui::SliderFloat("発生オフセットX (断面位置)", &wingBreakVfxParams_.spawnOffsetX, -1.5f, 2.0f, "%.2f");
            ImGui::SliderFloat("発生幅 (Area Width)", &wingBreakVfxParams_.spawnAreaWidth, 0.0f, 2.5f, "%.2f");
            ImGui::SliderFloat("発生奥行 (Area Depth)", &wingBreakVfxParams_.spawnAreaDepth, 0.0f, 3.0f, "%.2f");
            ImGui::SliderFloat("発生高さ (Area Height)", &wingBreakVfxParams_.spawnAreaHeight, 0.0f, 1.5f, "%.2f");

            if (ImGui::Button("今すぐショートテスト (Test Short)")) {
                for (int i = 0; i < 2; ++i) {
                    if (wings_[i].state == WingState::Broken) {
                        wings_[i].prismEmitTimer = 0.0f;
                    }
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("保存 (Save JSON)")) {
                SaveSettings("resources/json/player/player_settings.json");
            }
            ImGui::SameLine();
            if (ImGui::Button("初期値に戻す (Reset)")) {
                wingBreakVfxParams_ = WingBreakVfxParams{};
            }
            ImGui::TreePop();
        }

        ImGui::Separator();
        ImGui::Text("【メモリ武器システム (Memory System)】");
        const char* memNames[] = { "通常弾 (NONE)", "チャージ", "ボム", "拡散弾", "ファンネル", "サイバービット", "レーザー" };
        int currentTypeIdx = static_cast<int>(weaponManager_.GetCurrentType());
        if (currentTypeIdx >= 0 && currentTypeIdx < 7) {
            ImGui::Text("現在の形態: %s", memNames[currentTypeIdx]);
        }
        if (pendingMemoryType_ != MemoryType::NONE) {
            int pendingIdx = static_cast<int>(pendingMemoryType_);
            if (pendingIdx >= 0 && pendingIdx < 7) {
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "保持データ(翼修復で起動): %s", memNames[pendingIdx]);
            }
        }
        ImGui::Text("残弾 / 状態: %s", weaponManager_.GetAmmoText().c_str());

        if (ImGui::Button("通常弾に戻す (Purge)")) {
            PurgeMemory();
        }
        ImGui::SameLine();
        if (ImGui::Button("ボム (BOMB)")) {
            EquipMemory(MemoryType::BOMB);
        }
        ImGui::SameLine();
        if (ImGui::Button("拡散弾 (SPREAD)")) {
            EquipMemory(MemoryType::SPREAD);
        }
        ImGui::SameLine();
        if (ImGui::Button("サイバービット (CYBER_BIT)")) {
            EquipMemory(MemoryType::CYBER_BIT);
        }
    }

    // 移動・可動域設定
    if (ImGui::CollapsingHeader("Movement & Range Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("左右制限 X (Player Limit X)", &playerLimitX_, 5.0f, 50.0f, "%.1f");
        moveLimitX_ = playerLimitX_;
        targetLimitX_ = playerLimitX_;

        ImGui::SliderFloat("下限 Y (Player Limit Y Min)", &playerLimitYMin_, -20.0f, 0.0f, "%.1f");
        ImGui::SliderFloat("上限 Y (Player Limit Y Max)", &playerLimitYMax_, 0.0f, 30.0f, "%.1f");
        targetLimitYMin_ = playerLimitYMin_;
        targetLimitYMax_ = playerLimitYMax_;

        ImGui::Separator();
        ImGui::SliderFloat("移動速度 (Speed)", &speed_, 0.05f, 2.0f, "%.2f");
        ImGui::SliderFloat("照準速度 (Reticle Speed)", &reticleSpeed_, 0.1f, 3.0f, "%.2f");
        ImGui::SliderFloat("追従速度 (Follow Speed)", &followSpeed_, 0.01f, 0.5f, "%.3f");
        ImGui::SliderFloat("ロール時間 (Roll Max Time)", &rollMaxTime_, 5.0f, 60.0f, "%.0f frames");

        ImGui::Separator();
        ImGui::Text("ブーストゲージ設定 (Boost Settings)");
        char boostOverlay[64];
        if (isBoostOverheated_) snprintf(boostOverlay, sizeof(boostOverlay), "OVERHEAT! (%.0f%%)", GetBoostRatio() * 100.0f);
        else if (isBoosting_) snprintf(boostOverlay, sizeof(boostOverlay), "BOOSTING (%.0f%%)", GetBoostRatio() * 100.0f);
        else snprintf(boostOverlay, sizeof(boostOverlay), "%.0f / %.0f (%.0f%%)", boostEnergy_, maxBoostEnergy_, GetBoostRatio() * 100.0f);
        ImGui::ProgressBar(GetBoostRatio(), ImVec2(-1, 18), boostOverlay);
        ImGui::SliderFloat("最大ブースト量 (Max Boost)", &maxBoostEnergy_, 50.0f, 300.0f, "%.0f");
        ImGui::SliderFloat("消費速度 (Consume Rate)", &boostConsumeRate_, 0.1f, 2.0f, "%.2f /frame");
        ImGui::SliderFloat("回復速度 (Recover Rate)", &boostRecoverRate_, 0.05f, 1.5f, "%.2f /frame");
        if (ImGui::Button("ブースト全快 (Refill Boost)")) {
            ResetBoost();
        }

        ImGui::Separator();
        ImGui::Text("地形衝突パラメータ");
        ImGui::SliderFloat("ノックバック力", &terrainKnockbackPower_, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat("めり込み押し戻しマージン", &terrainPushMargin_, 0.01f, 0.5f, "%.2f");
        ImGui::SliderFloat("衝突判定半径", &terrainCollisionRadius_, 0.1f, 3.0f, "%.2f");
    }

    // 攻撃・戦闘設定
    if (ImGui::CollapsingHeader("Combat Settings")) {
        ImGui::SliderFloat("攻撃間隔 (Attack Interval)", &attackInterval_, 1.0f, 60.0f, "%.0f frames");
        ImGui::SliderFloat("弾速 (Bullet Speed)", &bulletSpeed_, 0.5f, 10.0f, "%.1f");
    }

    // ロックオン弾（ミサイル）設定
    if (ImGui::CollapsingHeader("ロックオン弾設定 (Lock-On / Missile Settings)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("ロックオン完了時間 (Lock Time)", &lockOnCompleteTime_, 1.0f, 120.0f, "%.0f frames");
        ImGui::TextDisabled("  ※約 %.2f 秒 (捕捉から照準完了までの時間)", lockOnCompleteTime_ / 60.0f);

        ImGui::SliderFloat("連続ロックオン間隔 (Lock Interval)", &lockOnInterval_, 5.0f, 180.0f, "%.0f frames");
        ImGui::TextDisabled("  ※約 %.2f 秒 (次の敵をロックするまでの間隔)", lockOnInterval_ / 60.0f);

        ImGui::SliderFloat("ミサイルリロード時間 (Reload Time)", &missileReloadTime_, 10.0f, 300.0f, "%.0f frames");
        ImGui::TextDisabled("  ※約 %.2f 秒 (全弾発射後の再装填時間)", missileReloadTime_ / 60.0f);

        ImGui::SliderFloat("ロックオン最大射程 (Max Distance)", &lockOnMaxDistance_, 50.0f, 800.0f, "%.0f m");

        ImGui::Spacing();
        if (ImGui::Button("ロックオン設定をJSONに保存 (Save Settings)", ImVec2(-1, 28))) {
            SaveSettings("resources/json/player/player_settings.json");
        }
    }

    // モデル・外観設定
    if (ImGui::CollapsingHeader("Model & Visual Settings")) {
        const char* models[] = { "cube.obj", "player.obj", "monsterBall.obj", "suzanne.obj" };
        int currentModel = 0;
        for (int i = 0; i < 4; ++i) {
            if (modelName_ == models[i]) {
                currentModel = i;
                break;
            }
        }
        if (ImGui::Combo("Model", &currentModel, models, 4)) {
            modelName_ = models[currentModel];
            if (object_) {
                object_->SetModel(modelName_);
                object_->SetColor(color_);
                object_->SetEnvironmentTextureIndex(skyboxTexIndex_);
                object_->SetEnvironmentCoefficient(reflection_ ? 1.0f : 0.0f);
                if (accessory_) {
                    accessory_->SetParent(object_.get());
                }
            }
        }
        
        float col[4] = { color_.x, color_.y, color_.z, color_.w };
        if (ImGui::ColorEdit4("Color", col)) {
            color_ = { col[0], col[1], col[2], col[3] };
            if (object_) {
                object_->SetColor(color_);
            }
        }
        
        if (ImGui::Checkbox("Reflection", &reflection_)) {
            if (object_) {
                object_->SetEnvironmentCoefficient(reflection_ ? 1.0f : 0.0f);
            }
        }
        
        ImGui::Separator();
        float posOffset[3] = { modelPosOffset_.x, modelPosOffset_.y, modelPosOffset_.z };
        if (ImGui::DragFloat3("Position Offset", posOffset, 0.1f)) {
            modelPosOffset_ = { posOffset[0], posOffset[1], posOffset[2] };
        }
        float rotOffset[3] = { modelRotOffset_.x, modelRotOffset_.y, modelRotOffset_.z };
        if (ImGui::DragFloat3("Rotation Offset", rotOffset, 0.05f)) {
            modelRotOffset_ = { rotOffset[0], rotOffset[1], rotOffset[2] };
        }
        if (ImGui::DragFloat3("Player Scale", &playerScale_.x, 0.01f)) {
            if (object_) object_->SetScale(playerScale_);
        }
        if (ImGui::DragFloat3("Collider Size", &colliderSize_.x, 0.1f)) {
            if (colliderObject_) colliderObject_->SetScale(colliderSize_);
        }
    }
    
    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button("設定をJSONに保存 (Save Settings)", ImVec2(200, 32))) {
        SaveSettings("resources/json/player/player_settings.json");
    }
    ImGui::SameLine();
    if (ImGui::Button("JSONから再読込 (Reload Settings)", ImVec2(200, 32))) {
        LoadSettings("resources/json/player/player_settings.json");
    }
#endif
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

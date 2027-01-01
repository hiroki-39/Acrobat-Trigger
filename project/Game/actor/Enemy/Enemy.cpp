#include "Enemy.h"
#include "EnemyBehaviors.h"
#include "KHEngine/Graphics/3d/Model/ModelManager.h"
#include "KHEngine/Graphics/Resource/Texture/TextureManager.h"
#include "Game/Actor/Player/Player.h"
#include "Game/Actor/Bullet/EnemyBullet.h"
#include "EnemyPresetManager.h"
#include <algorithm>
#include <cmath>

using namespace KHEngine;

void IEnemyBehavior::LookAtPlayer(Object3d* object, const Vector3& pos, const Vector3& target) {
    if (!object) return;
    Vector3 toPlayer = { target.x - pos.x, target.y - pos.y, target.z - pos.z };
    float yaw = std::atan2(toPlayer.x, toPlayer.z);
    float distXZ = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.z * toPlayer.z);
    float pitch = std::asin(std::clamp(-toPlayer.y / (std::max)(1.0f, std::sqrt(distXZ * distXZ + toPlayer.y * toPlayer.y)), -1.0f, 1.0f));
    object->SetRotation({ pitch, yaw, 0.0f });
}

namespace {

// 敵行動・演出の共通定数群
constexpr float kDefaultSpawnDistance = 800.0f;
constexpr float kDamageFlashFrames = 6.0f;
constexpr float kShootTelegraphFrames = 21.0f; // 発射約0.35秒前から赤オレンジに脈動発光
constexpr float kMinShootForwardDist = 8.0f;   // カメラ後方待機・追い抜き前は無効射撃しない
constexpr Vector4 kEnemyDamageFlashColor = { 2.0f, 2.0f, 2.0f, 1.0f };

} // namespace

Enemy::~Enemy() = default;

void Enemy::Initialize(Object3dCommon* object3dCommon, const LevelObjectData& nodeData, uint32_t skyboxTexIndex) {
    object3dCommon_ = object3dCommon;
    position_ = nodeData.translation;
    spawnPos_ = position_;
    typeName_ = nodeData.enemyType;
    if (typeName_.empty()) typeName_ = "RUSHER";

    targetPos_ = nodeData.enemyTargetPos;
    hasHeightLimit_ = nodeData.hasHeightLimit;
    maxY_ = nodeData.enemyMaxY;
    minY_ = nodeData.enemyMinY;
    formationId_ = nodeData.enemyFormationId;
    
    // 拡張AI用プロパティの初期値
    behavior_ = nodeData.enemyBehavior;
    moveSpeed_ = nodeData.enemySpeed;
    shootInterval_ = static_cast<float>(nodeData.enemyShootInterval);
    spawnDist_ = static_cast<float>(nodeData.enemySpawnDist);
    isHomingBullet_ = (typeName_ == "HOMING");
    bulletSpeed_ = 2.0f;
    
    isDead_ = false;
    isDissolving_ = false;
    deathRewardGiven_ = false;
    dissolveTimer_ = 0.0f;
    collider_ = nodeData.collider;

    // ゲーム側のエネミープリセットマネージャーから設定を取得（ゲーム側オーサリング優先）
    std::string modelName = "cube.obj";
    Vector3 modelScale = nodeData.scale;
    Vector4 modelColor = { 1.0f, 1.0f, 1.0f, 1.0f };

    const EnemyPresetData* preset = EnemyPresetManager::GetInstance()->GetPreset(typeName_);
    if (preset) {
        modelName = preset->modelName;
        modelScale = preset->scale;
        modelPosOffset_ = preset->modelPosOffset;
        modelColor = preset->color;
        hp_ = static_cast<float>(preset->hp);
        moveSpeed_ = preset->moveSpeed;
        moveAmplitude_ = preset->moveAmplitude;
        shootInterval_ = preset->shootInterval;
        behavior_ = preset->behavior;
        isHomingBullet_ = preset->isHomingBullet;
        bulletSpeed_ = preset->bulletSpeed;

        // ★ゲーム側エディタで設定したコライダー（当たり判定）を適用
        collider_.type = preset->colliderType;
        collider_.center = preset->colliderCenter;
        collider_.radius = preset->colliderRadius;
        collider_.size = preset->colliderSize;
    } else {
        // フォールバック（従来の初期値設定）
        hp_ = 2;
        if (typeName_ == "RUSHER") {
            modelName = "suzanne.obj";
        } else if (typeName_ == "SHOOTER" || typeName_ == "HOMING") {
            modelName = "suzanne.obj";
        } else if (typeName_ == "TURRET") {
            modelName = "cube.obj";
        } else {
            if (nodeData.fileName == "Asteroid") {
                modelName = "monsterBall.obj";
            } else {
                modelName = "cube.obj";
            }
        }
    }

    // モデルがロードされているか確認してロード
    ModelManager::GetInstance()->LoadModel(modelName);

    object_ = std::make_unique<Object3d>();
    object_->Initialize(object3dCommon);
    object_->SetModel(modelName);
    object_->SetTranslate(GetVisualPosition());
    object_->SetScale(modelScale);
    object_->SetEnvironmentTextureIndex(skyboxTexIndex);
    color_ = modelColor;
    object_->SetColor(color_);

    // 敵エディター（EnemyStudio）のプレビュー向きと統一し、画面手前のプレイヤーに向くようにY軸180度（PI）回転を基準とする
    rotation_ = { nodeData.rotation.x, nodeData.rotation.y + 3.14159265f, nodeData.rotation.z };
    object_->SetRotation(rotation_);

    // デバッグ用コライダーオブジェクトの初期化
    colliderObject_ = std::make_unique<Object3d>();
    colliderObject_->Initialize(object3dCommon);
    if (collider_.type == "SPHERE") {
        ModelManager::GetInstance()->LoadModel("collider_sphere_enemy.obj");
        colliderObject_->SetModel("collider_sphere_enemy.obj"); // 球の代用
        colliderObject_->SetScale({collider_.radius, collider_.radius, collider_.radius});
    } else {
        ModelManager::GetInstance()->LoadModel("collider_cube_enemy.obj");
        colliderObject_->SetModel("collider_cube_enemy.obj");
        colliderObject_->SetScale({collider_.size.x, collider_.size.y, collider_.size.z});
    }
    
    // コライダー専用のモデルなので、色を赤にしても他のモデルに影響しない
    colliderObject_->GetModel()->SetColor({ 1.0f, 0.0f, 0.0f, 1.0f });
    colliderObject_->SetEnvironmentCoefficient(0.0f);

    // 初期位置にコライダーオブジェクトを追従させる
    object_->Update();
    if (colliderObject_) {
        colliderObject_->SetTranslate(GetColliderCenter());
        colliderObject_->SetRotation(object_->GetRotation());
        colliderObject_->Update();
    }
}

void Enemy::SetMovePath(std::unique_ptr<Rail> path) {
    movePath_ = std::move(path);
    pathProgress_ = 0.0f;
    if (movePath_ && movePath_->IsValid()) {
        // プリセットで PATH_* 系（PATH_SPREAD_BREAK / PATH_ASSAULT / PATH_SPIRAL 等）が指定されていれば尊重し、
        // それ以外の行動パターンなら既定のレール飛行(PATH)へ自動切り替え
        if (behavior_ != "PATH" && behavior_.rfind("PATH_", 0) != 0) {
            behavior_ = "PATH";
        }
        behaviorStrategy_.reset();

        // 横・縦方向への広がりが無い直列編隊（NONE / TRAIN）のみ、1機あたり約0.3秒の時間差トレイン発進を自動適用
        const float lateralOffLenSq = formationOffset_.x * formationOffset_.x + formationOffset_.y * formationOffset_.y;
        const bool hasLateralFormation = (lateralOffLenSq > 0.01f);
        if (!hasLateralFormation && formationIndex_ > 0 && spawnDelay_ <= 0.0f) {
            constexpr float kAutoPathTrainDelayFrames = 18.0f;
            spawnDelay_ = static_cast<float>(formationIndex_) * kAutoPathTrainDelayFrames;
        }

        position_ = movePath_->GetPosition(0.0f);
        spawnPos_ = position_;
        if (object_) {
            object_->SetTranslate(position_);
        }
    }
}

void Enemy::Update(const Vector3& cameraPos, const Vector3& cameraForward, Player* player, std::list<std::unique_ptr<EnemyBullet>>& enemyBullets, float gameSpeed) {
    if (isDead_) {
        if (isDissolving_ && object_) {
            dissolveTimer_ += (1.0f / 60.0f) * gameSpeed;
            float progress = std::clamp(dissolveTimer_ / dissolveDuration_, 0.0f, 1.0f);
            Vector4 col = color_;
            col.w = 1.0f - progress;
            object_->SetSelectLightings(Object3d::LightingMode::kEnemyCyber);
            object_->SetShininess(GetVisualPosition().y);
            object_->SetColor(col);
            object_->Update();
            if (progress >= 1.0f) {
                isDissolving_ = false;
            }
        }
        return;
    }

    Vector3 playerWorldPos = cameraPos;
    if (player && player->GetObject3d()) {
        const Matrix4x4& mat = player->GetObject3d()->GetmatWorld();
        playerWorldPos = { mat.m[3][0], mat.m[3][1], mat.m[3][2] };
    }

    if (invincibilityTimer_ > 0.0f) {
        invincibilityTimer_ -= gameSpeed;
        // 被弾フラッシュ（白く発光してヒット感を強調）
        object_->SetColor(kEnemyDamageFlashColor);
    } else {
        object_->SetColor(color_);
    }

    if (!behaviorStrategy_) {
        behaviorStrategy_ = CreateEnemyBehavior(behavior_);
    }

    if (!isActive_) {
        // アクティブ化判定: プレイヤー（またはカメラ）との距離が一定以内になったら動き出す
        float distance = std::sqrt((position_.x - playerWorldPos.x)*(position_.x - playerWorldPos.x) + (position_.z - playerWorldPos.z)*(position_.z - playerWorldPos.z));
        float behaviorDist = behaviorStrategy_ ? behaviorStrategy_->GetActivationDistance() : -1.0f;
        float distThreshold = (behaviorDist > 0.0f) ? behaviorDist : ((spawnDist_ > 0.0f) ? spawnDist_ : kDefaultSpawnDistance);
        if (distance < distThreshold) {
            isActive_ = true;
        } else {
            return; // まだ出番ではない
        }
    }

    // スポナーによる遅延待機
    if (spawnDelay_ > 0.0f) {
        spawnDelay_ -= gameSpeed;
        // 遅延中は画面に映らないように奥に配置するか、更新をスキップする
        return; 
    }

    activeTimer_ += gameSpeed;

    // --- 行動パターンの実行（ポリモーフィズム） ---
    IEnemyBehavior::Context behaviorCtx{
        position_, spawnPos_, object_.get(), movePath_.get(), pathProgress_,
        moveSpeed_, moveAmplitude_, activeTimer_, isDead_,
        playerWorldPos, cameraPos, cameraForward, gameSpeed, formationIndex_, formationOffset_,
        justDamaged_, justFired_
    };
    behaviorStrategy_->Update(behaviorCtx);
    justDamaged_ = false;
    justFired_ = false;

    // 高さの制限（クランプ：明示的に制限が設定されている移動敵のみ適用）
    if (hasHeightLimit_ && behaviorStrategy_->ShouldClampHeight()) {
        if (position_.y > maxY_) position_.y = maxY_;
        if (position_.y < minY_) position_.y = minY_;
    }

    // 弾の発射処理および射撃予兆（発射0.35秒前から赤〜高輝度オレンジへ脈動発光）
    Vector3 relFromCam = { position_.x - cameraPos.x, position_.y - cameraPos.y, position_.z - cameraPos.z };
    float forwardDist = relFromCam.x * cameraForward.x + relFromCam.y * cameraForward.y + relFromCam.z * cameraForward.z;
    bool inFrontOfCamera = (forwardDist >= kMinShootForwardDist);

    if (shootInterval_ > 0.0f && isActive_ && !isDead_ && inFrontOfCamera) {
        attackTimer_ += gameSpeed;

        // 射撃予兆（テレグラフ）：被弾白フラッシュ中でなければ赤〜オレンジへ点滅発光
        float remainToFire = shootInterval_ - attackTimer_;
        if (invincibilityTimer_ <= 0.0f && remainToFire > 0.0f && remainToFire <= kShootTelegraphFrames) {
            float chargeRatio = 1.0f - (remainToFire / kShootTelegraphFrames);
            float pulse = 0.5f + 0.5f * std::sin(chargeRatio * 22.0f);
            Vector4 telegraphCol = {
                color_.x + (2.4f - color_.x) * (0.55f + 0.45f * pulse),
                color_.y * (1.0f - 0.65f * chargeRatio) + 0.35f * pulse,
                color_.z * (1.0f - 0.85f * chargeRatio),
                color_.w
            };
            object_->SetColor(telegraphCol);
        }

        auto fireBullet = [&]() {
            auto bullet = std::make_unique<EnemyBullet>();
            // リーダー機・らせん遊撃隊・誘導弾設定は「弧を描いて回り込むカーブ誘導弾」を発射
            const bool useArcHoming = isHomingBullet_ || isFormationLeader_ || (behavior_ == "PATH_SPIRAL");
            Vector3 toPlayer = { playerWorldPos.x - position_.x, playerWorldPos.y - position_.y, playerWorldPos.z - position_.z };
            float len = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y + toPlayer.z * toPlayer.z);
            if (len > 0.0001f) {
                toPlayer = { toPlayer.x / len, toPlayer.y / len, toPlayer.z / len };
            } else {
                toPlayer = { 0.0f, 0.0f, -1.0f };
            }

            Vector3 launchDir = toPlayer;
            if (useArcHoming) {
                // 後続機と重ならないよう左右交互＋斜め上へ膨らませてからプレイヤーへ弧を描いて向かう
                Vector3 worldUp = { 0.0f, 1.0f, 0.0f };
                Vector3 side = {
                    worldUp.y * toPlayer.z - worldUp.z * toPlayer.y,
                    worldUp.z * toPlayer.x - worldUp.x * toPlayer.z,
                    worldUp.x * toPlayer.y - worldUp.y * toPlayer.x
                };
                float sideLen = std::sqrt(side.x * side.x + side.y * side.y + side.z * side.z);
                if (sideLen > 0.0001f) {
                    side = { side.x / sideLen, side.y / sideLen, side.z / sideLen };
                } else {
                    side = { 1.0f, 0.0f, 0.0f };
                }
                float arcSign = ((shotSequenceCount_ + formationIndex_) % 2 == 0) ? 1.0f : -1.0f;
                constexpr float kArcSideBias = 0.68f;
                constexpr float kArcUpBias = 0.42f;
                launchDir = {
                    toPlayer.x + side.x * (arcSign * kArcSideBias),
                    toPlayer.y + kArcUpBias,
                    toPlayer.z + side.z * (arcSign * kArcSideBias)
                };
                float lLen = std::sqrt(launchDir.x * launchDir.x + launchDir.y * launchDir.y + launchDir.z * launchDir.z);
                if (lLen > 0.0001f) {
                    launchDir = { launchDir.x / lLen, launchDir.y / lLen, launchDir.z / lLen };
                }
            }

            Vector3 velocity = { launchDir.x * bulletSpeed_, launchDir.y * bulletSpeed_, launchDir.z * bulletSpeed_ };
            bullet->Initialize(object3dCommon_, position_, velocity, useArcHoming, player);
            enemyBullets.push_back(std::move(bullet));
            ++shotSequenceCount_;
        };

        // 強襲隊(PATH_ASSAULT)の2連バースト追撃処理
        if (pendingBurstShots_ > 0) {
            burstCooldown_ -= gameSpeed;
            if (burstCooldown_ <= 0.0f) {
                fireBullet();
                --pendingBurstShots_;
                burstCooldown_ = 10.0f;
            }
        }

        if (attackTimer_ >= shootInterval_) {
            attackTimer_ = 0.0f;
            fireBullet();
            justFired_ = true;
            if (behavior_ == "PATH_ASSAULT") {
                pendingBurstShots_ = 1;
                burstCooldown_ = 10.0f;
            }
        }
    }

    object_->SetTranslate(GetVisualPosition());
    object_->Update();

    // コライダーオブジェクトも追従させる
    if (colliderObject_) {
        colliderObject_->SetTranslate(GetColliderCenter());
        colliderObject_->SetRotation(object_->GetRotation());
        colliderObject_->Update();
    }
}

void Enemy::Draw() {
    if ((!isDead_ || isDissolving_) && isActive_ && spawnDelay_ <= 0.0f && object_) {
        object_->Draw();
    }
}

void Enemy::DrawCollider() {
    if (!isDead_ && colliderObject_) {
        colliderObject_->Draw();
    }
}

void Enemy::OnCollision(float damage) {
    if (isDead_) return;
    hp_ -= damage;
    invincibilityTimer_ = kDamageFlashFrames; // 被弾フラッシュ演出用タイマー（約0.1秒）
    justDamaged_ = true;
    
    if (hp_ <= 0.0f) {
        isDead_ = true;
        wasDefeatedByPlayer_ = true;
        isDissolving_ = true;
        dissolveTimer_ = 0.0f;
    }
}

void Enemy::Kill() {
    if (isDead_) return;
    hp_ = 0;
    isDead_ = true;
    wasDefeatedByPlayer_ = true;
    isDissolving_ = true;
    dissolveTimer_ = 0.0f;
}

void Enemy::SetFormationInfo(int formationId, bool isLeader, int formationIndex) {
    formationId_ = formationId;
    formationIndex_ = formationIndex;
    isFormationLeader_ = isLeader;
    if (isLeader) {
        // リーダー機は視覚的に判別しやすいようゴールド強調カラー＋1.25倍サイズへ
        constexpr float kLeaderScaleMul = 1.25f;
        color_ = { 1.0f, 0.85f, 0.25f, 1.0f };
        if (object_) {
            Vector3 s = object_->GetScale();
            object_->SetScale({ s.x * kLeaderScaleMul, s.y * kLeaderScaleMul, s.z * kLeaderScaleMul });
            object_->SetColor(color_);
            object_->Update();
        }
        collider_.radius *= kLeaderScaleMul;
        collider_.size = {
            collider_.size.x * kLeaderScaleMul,
            collider_.size.y * kLeaderScaleMul,
            collider_.size.z * kLeaderScaleMul
        };
    }
}

bool Enemy::CheckCollision(const Sphere& bulletSphere) const {
    if (isDead_) return false;

    Vector3 colCenter = GetColliderCenter();

    if (collider_.type == "SPHERE") {
        Sphere enemySphere = { colCenter, collider_.radius };
        return CollisionMath::IsCollision(bulletSphere, enemySphere);
    } else if (collider_.type == "OBB") {
        Matrix4x4 identity = {
            1,0,0,0,
            0,1,0,0,
            0,0,1,0,
            0,0,0,1
        };
        OBB enemyOBB = CollisionMath::CreateOBB(colCenter, collider_.size, identity);
        return CollisionMath::IsCollision(bulletSphere, enemyOBB);
    } else {
        // AABB
        AABB enemyAABB = {
            { colCenter.x - collider_.size.x * 0.5f, colCenter.y - collider_.size.y * 0.5f, colCenter.z - collider_.size.z * 0.5f },
            { colCenter.x + collider_.size.x * 0.5f, colCenter.y + collider_.size.y * 0.5f, colCenter.z + collider_.size.z * 0.5f }
        };
        return CollisionMath::IsCollision(bulletSphere, enemyAABB);
    }
}

bool Enemy::CheckRaycast(const Ray& ray, float* outDist) const {
    if (isDead_) return false;

    Vector3 colCenter = GetColliderCenter();

    if (collider_.type == "SPHERE") {
        Sphere enemySphere = { colCenter, collider_.radius };
        return CollisionMath::Raycast(ray, enemySphere, outDist);
    } else if (collider_.type == "OBB") {
        Matrix4x4 identity = {
            1,0,0,0,
            0,1,0,0,
            0,0,1,0,
            0,0,0,1
        };
        OBB enemyOBB = CollisionMath::CreateOBB(colCenter, collider_.size, identity);
        return CollisionMath::Raycast(ray, enemyOBB, outDist);
    } else {
        // AABB
        AABB enemyAABB = {
            { colCenter.x - collider_.size.x * 0.5f, colCenter.y - collider_.size.y * 0.5f, colCenter.z - collider_.size.z * 0.5f },
            { colCenter.x + collider_.size.x * 0.5f, colCenter.y + collider_.size.y * 0.5f, colCenter.z + collider_.size.z * 0.5f }
        };
        return CollisionMath::Raycast(ray, enemyAABB, outDist);
    }
}

void Enemy::SetTexturePath(const std::string& path) {
    texturePath_ = path;
    if (!texturePath_.empty() && object_ && object_->GetModel()) {
        TextureManager::GetInstance()->LoadTexture(texturePath_);
        uint32_t texIndex = TextureManager::GetInstance()->GetTextureIndexByFilePath(texturePath_);
        if (texIndex != TextureManager::GetInstance()->GetDefaultTextureIndex()) {
            object_->GetModel()->SetTextureIndex(texIndex);
        }
    }
}

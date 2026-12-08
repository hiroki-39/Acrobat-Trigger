#include "CyberBitWeapon.h"
#include "Game/System/CyberVfxSystem.h"
#include "Game/Actor/Player/Player.h"
#include "Game/Actor/Bullet/PlayerBullet.h"
#include "Game/Actor/Enemy/Enemy.h"
#include "Game/Actor/Enemy/ArmoredTrainBoss.h"
#include "KHEngine/Graphics/3d/Model/ModelManager.h"
#include "KHEngine/Input/Input.h"
#include <algorithm>
#include <cmath>

using namespace KHEngine;

/// <summary>
/// サイバービットが自機周囲で待機ホバリングする飛行ステート。
/// </summary>
class CyberBitWeapon::IdleHoverBitState final : public CyberBitWeapon::IBitFlightState {
public:
    void Update(CyberBitWeapon& weapon, BitUnit& b, int index,
                const Vector3& /*playerPos*/, const Vector3& homeStation,
                ArmoredTrainBoss* /*boss*/, float gameSpeed, Vector3& outLookDir) override {
        float lerpRate = 0.22f * gameSpeed;
        b.position.x += (homeStation.x - b.position.x) * lerpRate;
        b.position.y += (homeStation.y - b.position.y) * lerpRate;
        b.position.z += (homeStation.z - b.position.z) * lerpRate;
        b.prevPosition = b.position;

        if (index < static_cast<int>(weapon.multiLockedEnemies_.size())) {
            const auto& t = weapon.multiLockedEnemies_[index];
            Vector3 tPos = { 0.0f, 0.0f, 0.0f };
            bool hasTarget = false;
            if (t.boss && !t.boss->IsDefeated() && !t.boss->IsCarriageDestroyed(t.carriageIndex)) {
                tPos = t.boss->GetCarriagePosition(t.carriageIndex);
                hasTarget = true;
            } else if (t.enemy && !t.enemy->IsDead()) {
                tPos = t.enemy->GetColliderCenter();
                hasTarget = true;
            }
            if (hasTarget) {
                Vector3 toT = { tPos.x - b.position.x, tPos.y - b.position.y, tPos.z - b.position.z };
                float len = std::sqrtf(toT.x * toT.x + toT.y * toT.y + toT.z * toT.z);
                if (len > 0.001f) {
                    outLookDir = { toT.x / len, toT.y / len, toT.z / len };
                }
            }
        }
    }
    BitFlightState GetType() const override { return BitFlightState::kIdleHover; }
};

/// <summary>
/// サイバービットが攻撃後に自機へ帰還する飛行ステート。
/// </summary>
class CyberBitWeapon::ReturningBitState final : public CyberBitWeapon::IBitFlightState {
public:
    void Update(CyberBitWeapon& /*weapon*/, BitUnit& b, int /*index*/,
                const Vector3& /*playerPos*/, const Vector3& homeStation,
                ArmoredTrainBoss* /*boss*/, float gameSpeed, Vector3& outLookDir) override {
        b.flightTimer += gameSpeed;
        b.prevPosition = b.position;

        Vector3 toHome = { homeStation.x - b.position.x, homeStation.y - b.position.y, homeStation.z - b.position.z };
        float hDist = std::sqrtf(toHome.x * toHome.x + toHome.y * toHome.y + toHome.z * toHome.z);

        if (hDist < 3.5f || b.flightTimer >= 45.0f) {
            b.velocity = { 0.0f, 0.0f, 0.0f };
            b.targetEnemy = nullptr;
            b.targetBoss = nullptr;
            b.targetCarriageIndex = -1;
            b.flightTimer = 0.0f;
            b.hasHitTarget = false;
            b.flightState = std::make_unique<IdleHoverBitState>();
            return;
        }

        if (hDist < 9.0f) {
            float dockLerp = (std::min)(1.0f, 0.36f * gameSpeed);
            b.position.x += (homeStation.x - b.position.x) * dockLerp;
            b.position.y += (homeStation.y - b.position.y) * dockLerp;
            b.position.z += (homeStation.z - b.position.z) * dockLerp;
            b.velocity = { 0.0f, 0.0f, 0.0f };
            return;
        }

        float returnSpeed = (std::min)(6.5f, (std::max)(2.4f, hDist * 0.45f));
        Vector3 desiredVel = {
            (toHome.x / hDist) * returnSpeed,
            (toHome.y / hDist) * returnSpeed,
            (toHome.z / hDist) * returnSpeed
        };

        float steerRate = 0.28f * gameSpeed;
        b.velocity.x += (desiredVel.x - b.velocity.x) * steerRate;
        b.velocity.y += (desiredVel.y - b.velocity.y) * steerRate;
        b.velocity.z += (desiredVel.z - b.velocity.z) * steerRate;

        float curSpeed = std::sqrtf(b.velocity.x * b.velocity.x + b.velocity.y * b.velocity.y + b.velocity.z * b.velocity.z);
        if (curSpeed > 0.001f) {
            b.velocity.x = (b.velocity.x / curSpeed) * returnSpeed;
            b.velocity.y = (b.velocity.y / curSpeed) * returnSpeed;
            b.velocity.z = (b.velocity.z / curSpeed) * returnSpeed;
        }

        b.position.x += b.velocity.x * gameSpeed;
        b.position.y += b.velocity.y * gameSpeed;
        b.position.z += b.velocity.z * gameSpeed;

        float vLen = std::sqrtf(b.velocity.x * b.velocity.x + b.velocity.y * b.velocity.y + b.velocity.z * b.velocity.z);
        if (vLen > 0.001f) {
            outLookDir = { b.velocity.x / vLen, b.velocity.y / vLen, b.velocity.z / vLen };
        }
    }
    BitFlightState GetType() const override { return BitFlightState::kReturning; }
};

/// <summary>
/// サイバービットがロックオン対象へ追尾攻撃を行う飛行ステート。
/// </summary>
class CyberBitWeapon::HomingAttackBitState final : public CyberBitWeapon::IBitFlightState {
public:
    void Update(CyberBitWeapon& weapon, BitUnit& b, int /*index*/,
                const Vector3& playerPos, const Vector3& /*homeStation*/,
                ArmoredTrainBoss* boss, float gameSpeed, Vector3& outLookDir) override {
        b.flightTimer += gameSpeed;
        b.prevPosition = b.position;

        Vector3 targetPos = playerPos;
        bool targetAlive = false;

        if (b.targetBoss && boss && boss->IsActive()) {
            if (!boss->IsDefeated() && !boss->IsCarriageDestroyed(b.targetCarriageIndex)) {
                targetPos = boss->GetCarriagePosition(b.targetCarriageIndex);
                targetAlive = true;
            }
        } else if (b.targetEnemy) {
            if (!b.targetEnemy->IsDead()) {
                targetPos = b.targetEnemy->GetColliderCenter();
                targetAlive = true;
            }
        }

        if (targetAlive) {
            Vector3 toTarget = { targetPos.x - b.position.x, targetPos.y - b.position.y, targetPos.z - b.position.z };
            float dist = std::sqrtf(toTarget.x * toTarget.x + toTarget.y * toTarget.y + toTarget.z * toTarget.z);

            if (dist > 0.001f) {
                float targetSpeed = (std::min)(3.6f, 2.2f + b.flightTimer * 0.04f);
                Vector3 desiredVel = {
                    (toTarget.x / dist) * targetSpeed,
                    (toTarget.y / dist) * targetSpeed,
                    (toTarget.z / dist) * targetSpeed
                };

                float steerRate = 0.22f * gameSpeed;
                b.velocity.x += (desiredVel.x - b.velocity.x) * steerRate;
                b.velocity.y += (desiredVel.y - b.velocity.y) * steerRate;
                b.velocity.z += (desiredVel.z - b.velocity.z) * steerRate;

                float curSpeed = std::sqrtf(b.velocity.x * b.velocity.x + b.velocity.y * b.velocity.y + b.velocity.z * b.velocity.z);
                if (curSpeed > 0.001f) {
                    b.velocity.x = (b.velocity.x / curSpeed) * targetSpeed;
                    b.velocity.y = (b.velocity.y / curSpeed) * targetSpeed;
                    b.velocity.z = (b.velocity.z / curSpeed) * targetSpeed;
                }
            }

            b.position.x += b.velocity.x * gameSpeed;
            b.position.y += b.velocity.y * gameSpeed;
            b.position.z += b.velocity.z * gameSpeed;

            Vector3 moveDelta = { b.position.x - b.prevPosition.x, b.position.y - b.prevPosition.y, b.position.z - b.prevPosition.z };
            Vector3 toPrev = { targetPos.x - b.prevPosition.x, targetPos.y - b.prevPosition.y, targetPos.z - b.prevPosition.z };
            float moveLenSq = moveDelta.x * moveDelta.x + moveDelta.y * moveDelta.y + moveDelta.z * moveDelta.z;
            float t = (moveLenSq > 0.0001f) ? (toPrev.x * moveDelta.x + toPrev.y * moveDelta.y + toPrev.z * moveDelta.z) / moveLenSq : 0.0f;
            t = std::clamp(t, 0.0f, 1.0f);
            Vector3 closestPt = { b.prevPosition.x + moveDelta.x * t, b.prevPosition.y + moveDelta.y * t, b.prevPosition.z + moveDelta.z * t };
            Vector3 diff = { targetPos.x - closestPt.x, targetPos.y - closestPt.y, targetPos.z - closestPt.z };
            float closestDistSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;

            float hitRadius = 3.5f;
            if ((dist < hitRadius || closestDistSq <= hitRadius * hitRadius) && !b.hasHitTarget) {
                b.hasHitTarget = true;
                if (weapon.GetVfxSystem()) {
                    weapon.GetVfxSystem()->TriggerBulletHit(closestPt, b.velocity);
                }
                if (b.targetBoss && boss) {
                    boss->OnDamaged(b.targetCarriageIndex, 7);
                } else if (b.targetEnemy) {
                    b.targetEnemy->Kill();
                }
                b.flightTimer = 0.0f;
                b.flightState = std::make_unique<ReturningBitState>();
                return;
            }
        } else {
            b.position.x += b.velocity.x * gameSpeed;
            b.position.y += b.velocity.y * gameSpeed;
            b.position.z += b.velocity.z * gameSpeed;
            b.flightTimer = 0.0f;
            b.flightState = std::make_unique<ReturningBitState>();
            return;
        }

        float vLen = std::sqrtf(b.velocity.x * b.velocity.x + b.velocity.y * b.velocity.y + b.velocity.z * b.velocity.z);
        if (vLen > 0.001f) {
            outLookDir = { b.velocity.x / vLen, b.velocity.y / vLen, b.velocity.z / vLen };
        }

        if (b.flightTimer > 180.0f) {
            b.flightTimer = 0.0f;
            b.flightState = std::make_unique<ReturningBitState>();
        }
    }
    BitFlightState GetType() const override { return BitFlightState::kHomingAttack; }
    bool IsAttackFlight() const override { return true; }
};

/// <summary>
/// サイバービットが射出直後に弧を描いて展開する飛行ステート。
/// </summary>
class CyberBitWeapon::ArcOutwardBitState final : public CyberBitWeapon::IBitFlightState {
public:
    void Update(CyberBitWeapon& /*weapon*/, BitUnit& b, int /*index*/,
                const Vector3& /*playerPos*/, const Vector3& /*homeStation*/,
                ArmoredTrainBoss* /*boss*/, float gameSpeed, Vector3& outLookDir) override {
        b.flightTimer += gameSpeed;
        b.prevPosition = b.position;
        b.position.x += b.velocity.x * gameSpeed;
        b.position.y += b.velocity.y * gameSpeed;
        b.position.z += b.velocity.z * gameSpeed;

        float vLen = std::sqrtf(b.velocity.x * b.velocity.x + b.velocity.y * b.velocity.y + b.velocity.z * b.velocity.z);
        if (vLen > 0.001f) {
            outLookDir = { b.velocity.x / vLen, b.velocity.y / vLen, b.velocity.z / vLen };
        }

        if (b.flightTimer >= 10.0f) {
            b.flightState = std::make_unique<HomingAttackBitState>();
        }
    }
    BitFlightState GetType() const override { return BitFlightState::kArcOutward; }
    bool IsAttackFlight() const override { return true; }
};

void CyberBitWeapon::Initialize(Player* owner, Object3dCommon* object3dCommon) {
    owner_ = owner;
    object3dCommon_ = object3dCommon;
    ammo_ = 12;
    maxAmmo_ = 12;
    maxSimultaneous_ = 4;
    reloadTimer_ = 0.0f;
    lockOnAnimTimer_ = 0.0f;
    lockOnDelayTimer_ = 0.0f;
    hoverAnimTimer_ = 0.0f;
    normalShotTimer_ = 0.0f;
    spaceKeyWasPressed_ = false;

    // 1. 4つのファンネルモデルパーツをロード
    auto modelMgr = ModelManager::GetInstance();
    modelMgr->LoadModel("resources/3dModels/funnel/funnel_body/funnel_body.obj");
    modelMgr->LoadModel("resources/3dModels/funnel/funnel_core/funnel_core.obj");
    modelMgr->LoadModel("resources/3dModels/funnel/funnel_ring1/funnel_ring1.obj");
    modelMgr->LoadModel("resources/3dModels/funnel/funnel_ring2/funnel_ring2.obj");
    modelMgr->LoadModel("RockOn.obj");

    // 2. 4基のファンネル（サイバービット）端末を生成・セットアップ
    for (int i = 0; i < kBitCount; ++i) {
        auto& b = bits_[i];
        b.flightState = std::make_unique<IdleHoverBitState>();
        b.flightTimer = 0.0f;
        b.hasHitTarget = false;
        b.targetEnemy = nullptr;
        b.targetBoss = nullptr;
        b.targetCarriageIndex = -1;

        // 各端末ごとの独立した自転速度・角度
        b.coreRotY = static_cast<float>(i) * 1.57f;
        b.coreRotSpeed = 0.06f + static_cast<float>(i) * 0.015f;
        b.ring1RotZ = static_cast<float>(i) * 0.8f;
        b.ring1RotSpeed = 0.09f + static_cast<float>(i) * 0.02f;
        b.ring2RotZ = static_cast<float>(i) * 2.1f;
        b.ring2RotSpeed = -0.07f - static_cast<float>(i) * 0.015f;

        // 本体（外枠フレーム：ボム外枠と同じホログラムワイヤー/スキャンライン）
        b.bodyObject = std::make_unique<Object3d>();
        b.bodyObject->Initialize(object3dCommon_);
        b.bodyObject->SetModel("resources/3dModels/funnel/funnel_body/funnel_body.obj");
        b.bodyObject->SetEnableLighting(false);
        b.bodyObject->SetSelectLightings(Object3d::LightingMode::kHologramFrame);
        b.bodyObject->SetColor({ 0.20f, 0.75f, 1.0f, 0.92f }); // サイバーブルーエッジ＋暗金属
        b.bodyObject->SetScale({ 0.45f, 0.45f, 0.45f }); // 洗練されたビットサイズ
        b.currentScale = 0.45f;

        // コア（内部ピラミッド結晶：ボムコアと同じ高密度ホログラム）
        b.coreObject = std::make_unique<Object3d>();
        b.coreObject->Initialize(object3dCommon_);
        b.coreObject->SetModel("resources/3dModels/funnel/funnel_core/funnel_core.obj");
        b.coreObject->SetEnableLighting(false);
        b.coreObject->SetSelectLightings(Object3d::LightingMode::kHologramCore);
        b.coreObject->SetColor({ 0.72f, 0.16f, 1.0f, 0.85f }); // サイバーバイオレットコア
        b.coreObject->SetScale({ 1.0f, 1.0f, 1.0f });
        b.coreObject->SetParent(b.bodyObject.get());

        // リング1（第1回転リング：純発光ネオンマゼンタ）
        b.ring1Object = std::make_unique<Object3d>();
        b.ring1Object->Initialize(object3dCommon_);
        b.ring1Object->SetModel("resources/3dModels/funnel/funnel_ring1/funnel_ring1.obj");
        b.ring1Object->SetEnableLighting(false);
        b.ring1Object->SetSelectLightings(Object3d::LightingMode::kNeonEmissive);
        b.ring1Object->SetColor({ 0.95f, 0.20f, 0.92f, 1.0f }); // ネオンマゼンタ
        b.ring1Object->SetScale({ 1.0f, 1.0f, 1.0f });
        b.ring1Object->SetParent(b.bodyObject.get());

        // リング2（第2逆回転リング：純発光ネオンシアン）
        b.ring2Object = std::make_unique<Object3d>();
        b.ring2Object->Initialize(object3dCommon_);
        b.ring2Object->SetModel("resources/3dModels/funnel/funnel_ring2/funnel_ring2.obj");
        b.ring2Object->SetEnableLighting(false);
        b.ring2Object->SetSelectLightings(Object3d::LightingMode::kNeonEmissive);
        b.ring2Object->SetColor({ 0.15f, 0.88f, 1.0f, 1.0f }); // ネオンサイバーシアン
        b.ring2Object->SetScale({ 1.0f, 1.0f, 1.0f });
        b.ring2Object->SetParent(b.bodyObject.get());
    }

    // 3. マルチロックオン用3Dレティクルの初期化
    for (int i = 0; i < kMaxTargets; ++i) {
        lockOnReticles_[i] = std::make_unique<Object3d>();
        lockOnReticles_[i]->Initialize(object3dCommon_);
        lockOnReticles_[i]->SetModel("RockOn.obj");
        if (lockOnReticles_[i]->GetModel()) {
            lockOnReticles_[i]->GetModel()->SetColor({ 0.15f, 0.90f, 1.0f, 1.0f }); // 鮮烈なサイバーシアン
        }
        lockOnReticles_[i]->SetScale({ 0.001f, 0.001f, 0.001f });
        lockOnReticles_[i]->SetEnableLighting(false);
    }

    Reset();
}

void CyberBitWeapon::Reset() {
    ammo_ = maxAmmo_;
    reloadTimer_ = 0.0f;
    lockOnAnimTimer_ = 0.0f;
    lockOnDelayTimer_ = 0.0f;
    hoverAnimTimer_ = 0.0f;
    normalShotTimer_ = 0.0f;
    spaceKeyWasPressed_ = false;
    multiLockedEnemies_.clear();

    for (int i = 0; i < kMaxTargets; ++i) {
        if (lockOnReticles_[i]) {
            lockOnReticles_[i]->SetScale({ 0.001f, 0.001f, 0.001f });
        }
    }

    if (owner_ && owner_->GetObject3d()) {
        const Matrix4x4& mat = owner_->GetObject3d()->GetmatWorld();
        Vector3 playerPos = { mat.m[3][0], mat.m[3][1], mat.m[3][2] };
        for (auto& b : bits_) {
            b.flightState = std::make_unique<IdleHoverBitState>();
            b.position = playerPos;
            b.prevPosition = playerPos;
            b.velocity = { 0.0f, 0.0f, 0.0f };
            b.flightTimer = 0.0f;
            b.hasHitTarget = false;
            b.targetEnemy = nullptr;
            b.targetBoss = nullptr;
            b.targetCarriageIndex = -1;
            b.currentScale = 0.45f;
            if (b.bodyObject) {
                b.bodyObject->SetScale({ 0.45f, 0.45f, 0.45f });
            }
        }
    }
}

void CyberBitWeapon::Update(float gameSpeed, const std::list<std::unique_ptr<Enemy>>& /*enemies*/, ArmoredTrainBoss* boss, Object3d* /*parentCamera*/) {
    if (reloadTimer_ > 0.0f) reloadTimer_ -= gameSpeed;
    if (lockOnDelayTimer_ > 0.0f) lockOnDelayTimer_ -= gameSpeed;
    if (normalShotTimer_ > 0.0f) normalShotTimer_ -= gameSpeed;

    lockOnAnimTimer_ += 0.1f * gameSpeed;
    hoverAnimTimer_ += 0.05f * gameSpeed;

    if (!owner_ || !owner_->GetObject3d()) return;
    const Matrix4x4& pMat = owner_->GetObject3d()->GetmatWorld();
    Vector3 playerPos = { pMat.m[3][0], pMat.m[3][1], pMat.m[3][2] };
    Vector3 pForward = { pMat.m[2][0], pMat.m[2][1], pMat.m[2][2] };
    Vector3 pUp = { pMat.m[1][0], pMat.m[1][1], pMat.m[1][2] };
    Vector3 pRight = { pMat.m[0][0], pMat.m[0][1], pMat.m[0][2] };

    // 自機周囲での待機オフセット（4基のフォーメーション）
    const Vector3 kIdleOffsets[kBitCount] = {
        { -2.4f,  1.2f, -1.0f }, // 0: 左上翼端
        {  2.4f,  1.2f, -1.0f }, // 1: 右上翼端
        { -2.8f, -0.6f, -1.8f }, // 2: 左下後方
        {  2.8f, -0.6f, -1.8f }  // 3: 右下後方
    };

    // 4基のファンネル端末の飛翔・弧の更新
    for (int i = 0; i < kBitCount; ++i) {
        auto& b = bits_[i];

        // 各パーツの独立自転アニメーション
        b.coreRotY += b.coreRotSpeed * gameSpeed;
        b.ring1RotZ += b.ring1RotSpeed * gameSpeed;
        b.ring2RotZ += b.ring2RotSpeed * gameSpeed;

        // 待機目標位置（自機追従）
        float bob = std::sinf(hoverAnimTimer_ * 2.2f + static_cast<float>(i) * 1.57f) * 0.35f;
        Vector3 homeStation = {
            playerPos.x + pRight.x * kIdleOffsets[i].x + pUp.x * (kIdleOffsets[i].y + bob) + pForward.x * kIdleOffsets[i].z,
            playerPos.y + pRight.y * kIdleOffsets[i].x + pUp.y * (kIdleOffsets[i].y + bob) + pForward.y * kIdleOffsets[i].z,
            playerPos.z + pRight.z * kIdleOffsets[i].x + pUp.z * (kIdleOffsets[i].y + bob) + pForward.z * kIdleOffsets[i].z
        };

        Vector3 lookDir = pForward;

        if (b.flightState) {
            b.flightState->Update(*this, b, i, playerPos, homeStation, boss, gameSpeed, lookDir);
        }

        b.lastLookDir = lookDir;

        // 姿勢の計算（OBJ先端が-Zなので180度反転して先端を進行方向に向ける）
        float dirLen = std::sqrtf(lookDir.x * lookDir.x + lookDir.y * lookDir.y + lookDir.z * lookDir.z);
        if (dirLen > 0.0001f) {
            lookDir.x /= dirLen; lookDir.y /= dirLen; lookDir.z /= dirLen;
        }

        float yaw = std::atan2f(lookDir.x, lookDir.z) + 3.14159265f;
        float xzLen = std::sqrtf(lookDir.x * lookDir.x + lookDir.z * lookDir.z);
        float pitch = std::atan2f(lookDir.y, xzLen);

        // 飛翔時・待機時の動的スケーリング（攻撃飛翔中は大型化し、帰還開始と同時に定位置サイズ 0.45f へ戻す）
        float targetScaleVal = 0.45f;
        if (b.IsAttackFlight()) {
            // 攻撃飛翔時は基本 1.1f、さらに奥へ進むほど遠近感の縮小を補正してしっかり見えるサイズに
            float dz = (std::max)(0.0f, b.position.z - playerPos.z);
            targetScaleVal = 1.10f + std::clamp(dz * 0.012f, 0.0f, 0.90f);
        }
        b.currentScale += (targetScaleVal - b.currentScale) * 0.25f * gameSpeed;

        // 1. 本体のトランスフォーム更新（クォータニオン回転）
        if (b.bodyObject) {
            b.bodyObject->SetScale({ b.currentScale, b.currentScale, b.currentScale });
            b.bodyObject->SetTranslate(b.position);
            Quaternion qRot = Quaternion::Multiply(
                Quaternion::FromAxisAngle({ 0.0f, 1.0f, 0.0f }, yaw),
                Quaternion::FromAxisAngle({ 1.0f, 0.0f, 0.0f }, pitch)
            );
            b.bodyObject->SetRotationQuaternion(qRot);
            b.bodyObject->Update();
        }

        // 2. コアのトランスフォーム更新（ローカルY軸自転）
        if (b.coreObject) {
            b.coreObject->SetRotationQuaternion(Quaternion::FromAxisAngle({ 0.0f, 1.0f, 0.0f }, b.coreRotY));
            b.coreObject->Update();
        }

        // 3. リング1のトランスフォーム更新（ローカルZ軸自転）
        if (b.ring1Object) {
            b.ring1Object->SetRotationQuaternion(Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, b.ring1RotZ));
            b.ring1Object->Update();
        }

        // 4. リング2のトランスフォーム更新（ローカルZ軸逆回転）
        if (b.ring2Object) {
            b.ring2Object->SetRotationQuaternion(Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, b.ring2RotZ));
            b.ring2Object->Update();
        }
    }

    for (int i = 0; i < kMaxTargets; ++i) {
        if (lockOnReticles_[i]) lockOnReticles_[i]->Update();
    }
}

void CyberBitWeapon::Attack(Input* input,
                            std::list<std::unique_ptr<PlayerBullet>>& bullets,
                            std::list<std::unique_ptr<PlayerMissile>>& /*missiles*/,
                            const std::list<std::unique_ptr<Enemy>>& enemies,
                            ArmoredTrainBoss* boss,
                            Object3d* parentCamera,
                            float gameSpeed) {
    if (!input || !owner_) return;

    Object3d* playerObj = owner_->GetObject3d();
    if (!playerObj) return;

    const Matrix4x4& mat = playerObj->GetmatWorld();
    Vector3 playerPos = { mat.m[3][0], mat.m[3][1], mat.m[3][2] };
    Vector3 forwardVec = { mat.m[2][0], mat.m[2][1], mat.m[2][2] };
    float fLen = std::sqrt(forwardVec.x * forwardVec.x + forwardVec.y * forwardVec.y + forwardVec.z * forwardVec.z);
    if (fLen > 0.0001f) {
        forwardVec.x /= fLen; forwardVec.y /= fLen; forwardVec.z /= fLen;
    }
    Vector3 rightVec = { mat.m[0][0], mat.m[0][1], mat.m[0][2] };
    Vector3 upVec = { mat.m[1][0], mat.m[1][1], mat.m[1][2] };

    bool isSpaceHolding = input->PushKey(DIK_SPACE) || input->PushPadButton(XINPUT_GAMEPAD_B);
    int allowedLocks = (std::min)(maxSimultaneous_, ammo_);

    // -------------------------------------------------------------
    // 1. スペース押し込み中：マルチロックオン探索・追跡
    // -------------------------------------------------------------
    if (isSpaceHolding && reloadTimer_ <= 0.0f && ammo_ > 0) {
        // 通常敵スキャン
        for (const auto& enemy : enemies) {
            if (!enemy || enemy->IsDead() || !enemy->IsActive()) continue;
            if (static_cast<int>(multiLockedEnemies_.size()) >= allowedLocks) break;

            Vector3 ePos = enemy->GetColliderCenter();
            float dz = ePos.z - playerPos.z;
            if (dz > 0.0f && dz < lockOnMaxDistance_) {
                float dx = ePos.x - playerPos.x;
                float dy = ePos.y - playerPos.y;
                float distSq = dx * dx + dy * dy + dz * dz;

                // 視野角チェック（正面60度以内）
                float dot = (dx * forwardVec.x + dy * forwardVec.y + dz * forwardVec.z) / std::sqrt(distSq);
                if (dot > 0.65f) {
                    bool alreadyLocked = false;
                    for (const auto& t : multiLockedEnemies_) {
                        if (t.enemy == enemy.get()) {
                            alreadyLocked = true;
                            break;
                        }
                    }

                    if (!alreadyLocked && lockOnDelayTimer_ <= 0.0f) {
                        multiLockedEnemies_.push_back({ enemy.get(), nullptr, -1, 0.0f });
                        lockOnDelayTimer_ = lockOnInterval_;
                        // SEは鳴らさない
                    }
                }
            }
        }

        // 装甲列車ボス部位スキャン
        if (boss && boss->IsActive() && static_cast<int>(multiLockedEnemies_.size()) < allowedLocks) {
            const auto& carriages = boss->GetCarriages();
            for (size_t c = 0; c < carriages.size(); ++c) {
                if (carriages[c].isDestroyed) continue;
                if (static_cast<int>(multiLockedEnemies_.size()) >= allowedLocks) break;

                Vector3 cPos = carriages[c].position;
                float dz = cPos.z - playerPos.z;
                if (dz > -10.0f && dz < lockOnMaxDistance_) {
                    float dx = cPos.x - playerPos.x;
                    float dy = cPos.y - playerPos.y;
                    float distSq = dx * dx + dy * dy + dz * dz;

                    float dot = (dx * forwardVec.x + dy * forwardVec.y + dz * forwardVec.z) / std::sqrt(distSq);
                    if (dot > 0.50f) {
                        bool alreadyLocked = false;
                        for (const auto& t : multiLockedEnemies_) {
                            if (t.boss == boss && t.carriageIndex == static_cast<int>(c)) {
                                alreadyLocked = true;
                                break;
                            }
                        }

                        if (!alreadyLocked && lockOnDelayTimer_ <= 0.0f) {
                            multiLockedEnemies_.push_back({ nullptr, boss, static_cast<int>(c), 0.0f });
                            lockOnDelayTimer_ = lockOnInterval_;
                            // SEは鳴らさない
                        }
                    }
                }
            }
        }
    }

    // -------------------------------------------------------------
    // 2. ロックオンレティクル描画トランスフォーム更新
    // -------------------------------------------------------------
    for (int i = 0; i < kMaxTargets; ++i) {
        if (!lockOnReticles_[i]) continue;

        bool isValidTarget = false;
        Vector3 targetPos = { 0.0f, 0.0f, 0.0f };

        if (i < static_cast<int>(multiLockedEnemies_.size())) {
            const auto& t = multiLockedEnemies_[i];
            if (t.boss) {
                if (!t.boss->IsDefeated() && !t.boss->IsCarriageDestroyed(t.carriageIndex)) {
                    isValidTarget = true;
                    targetPos = t.boss->GetCarriagePosition(t.carriageIndex);
                }
            } else if (t.enemy) {
                if (!t.enemy->IsDead()) {
                    isValidTarget = true;
                    targetPos = t.enemy->GetColliderCenter();
                }
            }
        }

        if (isValidTarget) {
            multiLockedEnemies_[i].lockedTime += gameSpeed;
            float lockTime = multiLockedEnemies_[i].lockedTime;
            bool isLockCompleted = lockTime >= lockOnCompleteTime_;

            float dz = targetPos.z - playerPos.z;
            float baseScale = 2.0f + (std::max)(0.0f, dz) * 0.02f;
            float scale = baseScale + (baseScale * 0.15f) * std::sinf(lockOnAnimTimer_ * 2.0f);
            lockOnReticles_[i]->SetScale({ scale, scale, scale });
            lockOnReticles_[i]->SetTranslate(targetPos);

            if (!isLockCompleted) {
                float duration = (std::max)(1.0f, lockOnCompleteTime_);
                float rotationAngle = (lockTime / duration) * 6.2831853f;
                lockOnReticles_[i]->SetRotationQuaternion(Quaternion::FromAxisAngle({ 0.0f, 0.0f, 1.0f }, rotationAngle));
            } else {
                lockOnReticles_[i]->SetRotationQuaternion(Quaternion::Identity());
            }
        } else {
            lockOnReticles_[i]->SetScale({ 0.001f, 0.001f, 0.001f });
        }
    }

    // -------------------------------------------------------------
    // 3. スペースキー解放時：ファンネル端末自体が弧を描いて一斉突翔！
    // -------------------------------------------------------------
    if (!isSpaceHolding && spaceKeyWasPressed_ && !multiLockedEnemies_.empty() && reloadTimer_ <= 0.0f) {
        int launchedCount = 0;

        // 各端末の初期外向き初速パラメータ（自機から外側へ美しく弧を描いて広がる）
        const struct ArcDir { float r; float u; float f; } kArcDirs[kBitCount] = {
            { -1.5f,  1.0f, 1.4f }, // 0: 左上へ美しく広がる
            {  1.5f,  1.0f, 1.4f }, // 1: 右上へ美しく広がる
            { -1.8f, -0.6f, 1.2f }, // 2: 左下へ美しく広がる
            {  1.8f, -0.6f, 1.2f }  // 3: 右下へ美しく広がる
        };

        for (size_t i = 0; i < multiLockedEnemies_.size() && i < kBitCount; ++i) {
            const auto& t = multiLockedEnemies_[i];
            bool isDead = false;
            if (t.boss) {
                isDead = t.boss->IsDefeated() || t.boss->IsCarriageDestroyed(t.carriageIndex);
            } else if (t.enemy) {
                isDead = t.enemy->IsDead();
            } else {
                isDead = true;
            }
            if (isDead) continue;

            auto& b = bits_[i];
            b.flightState = std::make_unique<ArcOutwardBitState>();
            b.flightTimer = 0.0f;
            b.hasHitTarget = false;
            b.targetEnemy = t.enemy;
            b.targetBoss = t.boss;
            b.targetCarriageIndex = t.carriageIndex;

            // 外側へ大きく弧を描く初期速度を付与
            b.velocity = {
                forwardVec.x * kArcDirs[i].f + rightVec.x * kArcDirs[i].r + upVec.x * kArcDirs[i].u,
                forwardVec.y * kArcDirs[i].f + rightVec.y * kArcDirs[i].r + upVec.y * kArcDirs[i].u,
                forwardVec.z * kArcDirs[i].f + rightVec.z * kArcDirs[i].r + upVec.z * kArcDirs[i].u
            };

            launchedCount++;
            if (GetVfxSystem()) {
                GetVfxSystem()->TriggerMuzzleFlash(b.position, 0.75f);
            }
            if (i < lockOnReticles_.size() && lockOnReticles_[i]) {
                lockOnReticles_[i]->SetScale({ 0.001f, 0.001f, 0.001f });
            }
        }

        if (launchedCount > 0) {
            ammo_ -= launchedCount;
            if (ammo_ < 0) ammo_ = 0;
            // SEは鳴らさない
        }

        multiLockedEnemies_.clear();
        reloadTimer_ = reloadTime_;
    }
    // ロックオンなしでタップ（短押し）された場合は自機主砲（通常弾）を発射（SEなし）
    else if (!isSpaceHolding && spaceKeyWasPressed_ && multiLockedEnemies_.empty()) {
        if (normalShotTimer_ <= 0.0f) {
            normalShotTimer_ = 14.0f;
            Vector3 targetPos = owner_->GetReticleWorldPosition();
            float bSpeed = owner_->GetBulletSpeed();
            Enemy* hoverEnemy = owner_->GetReticleHoverEnemy();

            Vector3 muzzlePos = { playerPos.x + forwardVec.x * 2.2f, playerPos.y + forwardVec.y * 2.2f, playerPos.z + forwardVec.z * 2.2f };
            Vector3 dir = { targetPos.x - muzzlePos.x, targetPos.y - muzzlePos.y, targetPos.z - muzzlePos.z };
            float len = std::sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            if (len > 0.0001f) {
                dir.x /= len; dir.y /= len; dir.z /= len;
            }
            Vector3 velocity = { dir.x * bSpeed, dir.y * bSpeed, dir.z * bSpeed };

            auto newBullet = std::make_unique<PlayerBullet>();
            newBullet->Initialize(object3dCommon_, muzzlePos, velocity, parentCamera, hoverEnemy);
            bullets.push_back(std::move(newBullet));

            if (GetVfxSystem()) {
                GetVfxSystem()->TriggerMuzzleFlash(muzzlePos, 0.9f);
            }
            // SEは鳴らさない
        }
    }

    spaceKeyWasPressed_ = isSpaceHolding;

    // 死亡ターゲットの除去
    multiLockedEnemies_.erase(
        std::remove_if(multiLockedEnemies_.begin(), multiLockedEnemies_.end(),
            [](const LockOnTarget& t) {
                if (t.boss) {
                    return t.boss->IsDefeated() || t.boss->IsCarriageDestroyed(t.carriageIndex);
                }
                return t.enemy ? t.enemy->IsDead() : true;
            }),
        multiLockedEnemies_.end()
    );
}

void CyberBitWeapon::Draw() {
    // 4基のファンネル端末を描画（待機中・弧を描いて飛翔中・帰還中すべて描画）
    for (const auto& b : bits_) {
        if (b.bodyObject) b.bodyObject->Draw();
        if (b.coreObject) b.coreObject->Draw();
        if (b.ring1Object) b.ring1Object->Draw();
        if (b.ring2Object) b.ring2Object->Draw();
    }

    // 3Dマルチロックオン照準枠は2D HUD描画に完全移行したためDrawは行わない
    // for (int i = 0; i < kMaxTargets; ++i) {
    //     if (lockOnReticles_[i]) {
    //         lockOnReticles_[i]->Draw();
    //     }
    // }
}

std::vector<LockOnTargetHUD> CyberBitWeapon::GetLockOnTargets() const {
    std::vector<LockOnTargetHUD> list;
    for (size_t i = 0; i < multiLockedEnemies_.size(); ++i) {
        const auto& lt = multiLockedEnemies_[i];
        bool isValid = false;
        Vector3 pos = { 0.0f, 0.0f, 0.0f };

        if (lt.boss) {
            if (!lt.boss->IsDefeated() && !lt.boss->IsCarriageDestroyed(lt.carriageIndex)) {
                isValid = true;
                pos = lt.boss->GetCarriagePosition(lt.carriageIndex);
            }
        } else if (lt.enemy) {
            if (!lt.enemy->IsDead()) {
                isValid = true;
                pos = lt.enemy->GetColliderCenter();
            }
        }

        if (isValid) {
            LockOnTargetHUD info;
            info.targetPos = pos;
            info.lockedTime = lt.lockedTime;
            info.completeTime = lockOnCompleteTime_;
            info.isCompleted = (lt.lockedTime >= lockOnCompleteTime_);
            info.lockIndex = static_cast<int>(i) + 1;
            list.push_back(info);
        }
    }
    return list;
}

void CyberBitWeapon::DrawUI() {
}

bool CyberBitWeapon::IsDepleted() const {
    if (ammo_ > 0 || !multiLockedEnemies_.empty()) return false;
    for (const auto& b : bits_) {
        if (b.GetStateType() != BitFlightState::kIdleHover) return false;
    }
    return true;
}

std::string CyberBitWeapon::GetAmmoText() const {
    return "CYBER BIT " + std::to_string(ammo_) + " / " + std::to_string(maxAmmo_);
}

std::vector<Vector3> CyberBitWeapon::GetBitPositions() const {
    std::vector<Vector3> positions;
    positions.reserve(bits_.size());
    for (const auto& b : bits_) {
        positions.push_back(b.position);
    }
    return positions;
}

void CyberBitWeapon::GetBitTrailStates(std::vector<Vector3>& outPositions, std::vector<uint8_t>& outIsAttacking) const {
    outPositions.clear();
    outIsAttacking.clear();
    outPositions.reserve(bits_.size());
    outIsAttacking.reserve(bits_.size());
    for (const auto& b : bits_) {
        outPositions.push_back(b.position);
        bool isAttackFlight = b.IsAttackFlight();
        outIsAttacking.push_back(isAttackFlight ? 1 : 0);
    }
}

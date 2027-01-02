#include "Game/System/CollisionManager.h"
#include "Game/Actor/Player/PlayerTerrainResponder.h"
#include "Game/System/TerrainCollisionDebugger.h"
#include "KHEngine/Sound/Core/SoundManager.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include "KHEngine/Graphics/PostProcess/PostProcess.h"
#include <cmath>
#include <algorithm>

using namespace KHEngine;

namespace {
// 当たり判定用定数群
constexpr float kPlayerBulletHitRadius = 1.0f;
constexpr float kPlayerBulletBossHitRadius = 1.5f;
constexpr float kPlayerMissileHitRadius = 1.0f;
constexpr float kRaycastMargin = 1.0f;
constexpr float kSmallExplosionSeVolume = 0.35f;
constexpr float kBulletTerrainRadius = 1.0f;
constexpr float kBulletTerrainStepScale = 2.0f;
constexpr int kBulletTerrainMaxSteps = 8;

// 前フレーム位置から現在位置への線分レイを構築して高速弾のすり抜けを判定する共通ヘルパー
template <typename RaycastFunc>
bool CheckMovementSegmentRaycast(
    const Vector3& prev,
    const Vector3& curr,
    float margin,
    RaycastFunc&& raycastFunc,
    Vector3* outHitPos = nullptr)
{
    Vector3 diff = { curr.x - prev.x, curr.y - prev.y, curr.z - prev.z };
    float moveLen = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
    if (moveLen <= 0.0001f) {
        return false;
    }

    Ray moveRay = { prev, { diff.x / moveLen, diff.y / moveLen, diff.z / moveLen } };
    float hitDist = 0.0f;
    if (raycastFunc(moveRay, &hitDist) && hitDist <= moveLen + margin) {
        if (outHitPos) {
            *outHitPos = {
                prev.x + moveRay.direction.x * hitDist,
                prev.y + moveRay.direction.y * hitDist,
                prev.z + moveRay.direction.z * hitDist
            };
        }
        return true;
    }
    return false;
}
} // namespace

// 毎フレーム呼ばれる当たり判定の統括エントリーポイント
// 攻撃・被弾・アイテム・地形接触の7つのフェーズを順序立てて処理する
void CollisionManager::ProcessAllCollisions(CollisionContext& ctx)
{
    // 1. プレイヤー攻撃 vs ザコ敵
    CheckPlayerAttacksVsEnemies(ctx);

    // 2. プレイヤー攻撃 vs ボス
    CheckPlayerAttacksVsBoss(ctx);

    // 3. 敵弾 vs 障害物・地形・プレイヤー
    CheckEnemyBullets(ctx);

    // 4. 強化リング vs プレイヤー
    CheckEnhanceRingsVsPlayer(ctx);

    // 5. プレイヤー攻撃 vs 障害物
    CheckPlayerAttacksVsObstacles(ctx);

    // 6. プレイヤー vs 障害物・地形メッシュ
    CheckPlayerVsObstaclesAndTerrain(ctx);

    // 7. プレイヤー弾 vs 地形メッシュ
    CheckPlayerBulletsVsTerrain(ctx);
}

// プレイヤー攻撃（通常弾・ミサイル） vs ザコ敵
// 球判定に加え、前フレーム位置からの線分レイキャストで高速弾のすり抜けを防止する
void CollisionManager::CheckPlayerAttacksVsEnemies(CollisionContext& ctx)
{
    if (!ctx.enemies || !ctx.playerBullets || !ctx.playerMissiles) return;

    for (auto it = ctx.enemies->begin(); it != ctx.enemies->end();)
    {
        // プレイヤー通常弾との判定
        for (auto& bullet : *ctx.playerBullets)
        {
            if (bullet->IsDead()) continue;

            Sphere bulletSphere = { bullet->GetPosition(), kPlayerBulletHitRadius };
            bool isHit = (*it)->CheckCollision(bulletSphere);

            if (!isHit)
            {
                isHit = CheckMovementSegmentRaycast(
                    bullet->GetPreviousPosition(),
                    bullet->GetPosition(),
                    kRaycastMargin,
                    [&](const Ray& ray, float* hitDist) { return (*it)->CheckRaycast(ray, hitDist); });
            }

            if (isHit)
            {
                bullet->OnCollision();
                (*it)->OnCollision(bullet->GetDamage());

                if (ctx.onSpawnBulletHit)
                {
                    ctx.onSpawnBulletHit(bulletSphere.center, bullet->GetVelocity());
                }
                SoundManager::GetInstance()->PlaySE("small_explosion.mp3", kSmallExplosionSeVolume);
            }
        }

        // プレイヤーミサイルとの判定
        for (auto& missile : *ctx.playerMissiles)
        {
            if (missile->IsDead()) continue;

            Sphere missileSphere = { missile->GetPosition(), kPlayerMissileHitRadius };
            bool isHit = (*it)->CheckCollision(missileSphere);

            if (!isHit)
            {
                isHit = CheckMovementSegmentRaycast(
                    missile->GetPreviousPosition(),
                    missile->GetPosition(),
                    kRaycastMargin,
                    [&](const Ray& ray, float* hitDist) { return (*it)->CheckRaycast(ray, hitDist); });
            }

            if (isHit)
            {
                missile->OnCollision();
                (*it)->Kill();

                if (ctx.onSpawnVoxelHit)
                {
                    ctx.onSpawnVoxelHit(missileSphere.center, 16, 0.6f, 1.3f);
                }
                else if (ctx.explosionEffect)
                {
                    ctx.explosionEffect->SetPosition(missileSphere.center);
                    ctx.explosionEffect->Play();
                }
            }
        }

        // 敵の死亡判定（撃破時はボスと同じデジタル・グリッド・ディゾルブを実行してから消去）
        if ((*it)->IsDead())
        {
            if (!(*it)->IsDeathRewardGiven())
            {
                (*it)->MarkDeathRewardGiven();
                // プレイヤーに撃破された敵のみスコア・撃破数・ディゾルブ演出を付与する
                // （画面外やレール終端で自然消滅した敵は演出・SEなしで即座に消去する）
                if ((*it)->WasDefeatedByPlayer())
                {
                    Vector3 deadPos = (*it)->GetVisualPosition();
                    if (ctx.score) *ctx.score += 100;
                    if (ctx.onEnemyKilled) ctx.onEnemyKilled(deadPos, 100);
                    if (ctx.onSpawnEnemyDissolve) ctx.onSpawnEnemyDissolve(deadPos);
                }
            }
            if ((*it)->IsReadyToErase())
            {
                static std::vector<int> sEscapedFormationIds;
                const int fId = (*it)->GetFormationId();
                const bool defeated = (*it)->WasDefeatedByPlayer();

                if (!defeated)
                {
                    // 画面外へ逃亡して消滅した敵がいる艦隊は全滅ボーナス対象外にする
                    if (fId > 0 && std::find(sEscapedFormationIds.begin(), sEscapedFormationIds.end(), fId) == sEscapedFormationIds.end())
                    {
                        if (sEscapedFormationIds.size() > 256)
                        {
                            sEscapedFormationIds.erase(sEscapedFormationIds.begin());
                        }
                        sEscapedFormationIds.push_back(fId);
                    }
                }
                else if (ctx.onEnemyDissolveFinished)
                {
                    const bool isLeader = (*it)->IsFormationLeader();
                    bool isFormationWipedOut = false;

                    if (fId > 0)
                    {
                        bool hasEscaped = (std::find(sEscapedFormationIds.begin(), sEscapedFormationIds.end(), fId) != sEscapedFormationIds.end());
                        if (!hasEscaped)
                        {
                            bool hasRemainingAlly = false;
                            for (const auto& other : (*ctx.enemies))
                            {
                                if (other.get() != (*it).get() && other->GetFormationId() == fId)
                                {
                                    hasRemainingAlly = true;
                                    break;
                                }
                            }
                            isFormationWipedOut = !hasRemainingAlly;
                        }
                    }

                    ctx.onEnemyDissolveFinished((*it)->GetVisualPosition(), isLeader, isFormationWipedOut);
                }
                it = ctx.enemies->erase(it);
            }
            else
            {
                ++it;
            }
        }
        else
        {
            ++it;
        }
    }
}

// プレイヤー攻撃（通常弾・ミサイル） vs ボス（各車両・破壊可能部位ごとの精密判定）
void CollisionManager::CheckPlayerAttacksVsBoss(CollisionContext& ctx)
{
    if (!ctx.boss || !ctx.isBossSpawned || !ctx.playerBullets || !ctx.playerMissiles) return;

    // プレイヤー通常弾との判定
    for (auto& bullet : *ctx.playerBullets)
    {
        if (bullet->IsDead()) continue;
        Sphere bulletSphere = { bullet->GetPosition(), kPlayerBulletBossHitRadius };
        int hitCarIdx = -1;
        BossPartType hitPartType = BossPartType::kCarriage;
        int hitPartIdx = -1;
        Vector3 hitPos = bulletSphere.center;

        bool isHit = ctx.boss->CheckCollision(bulletSphere, &hitCarIdx, &hitPartType, &hitPartIdx, &hitPos);

        // 通常弾のすり抜け（トンネリング）防止レイキャスト判定
        if (!isHit)
        {
            isHit = CheckMovementSegmentRaycast(
                bullet->GetPreviousPosition(),
                bullet->GetPosition(),
                bulletSphere.radius,
                [&](const Ray& ray, float* hitDist) {
                    return ctx.boss->CheckRaycast(ray, hitDist, &hitCarIdx, &hitPartType, &hitPartIdx);
                },
                &hitPos);
        }

        if (isHit)
        {
            bullet->OnCollision();
            if (ctx.isDemoMode && !ctx.boss->IsDefeated())
            {
                // デモプレイ中：通常弾が1発当たったら即座に処刑条件（HP1）へ移行
                ctx.boss->SetHpToOneForExecution();
            }
            else
            {
                // 各武器（通常弾・チャージショット・スプレッド等）のダメージ値を反映
                int bulletDamage = (std::max)(1, static_cast<int>(std::round(bullet->GetDamage())));
                ctx.boss->OnDamaged(hitCarIdx, bulletDamage, hitPartType, hitPartIdx);
            }
            if (ctx.onSpawnBulletHit)
            {
                ctx.onSpawnBulletHit(hitPos, bullet->GetVelocity());
            }
            SoundManager::GetInstance()->PlaySE("small_explosion.mp3", 0.35f);
            if (hitPartType != BossPartType::kCarriage)
            {
                if (ctx.score) *ctx.score += 150; // 部位攻撃ボーナス
            }
            else
            {
                if (ctx.score) *ctx.score += 50;
            }
        }
    }

    // プレイヤーミサイルとの判定
    for (auto& missile : *ctx.playerMissiles)
    {
        if (missile->IsDead()) continue;
        Sphere missileSphere = { missile->GetPosition(), 2.2f };
        int hitCarIdx = -1;
        BossPartType hitPartType = BossPartType::kCarriage;
        int hitPartIdx = -1;
        Vector3 hitPos = missileSphere.center;

        bool isHit = ctx.boss->CheckCollision(missileSphere, &hitCarIdx, &hitPartType, &hitPartIdx, &hitPos);

        // ミサイルのすり抜け防止レイキャスト判定
        if (!isHit)
        {
            Vector3 prev = missile->GetPreviousPosition();
            Vector3 curr = missile->GetPosition();
            Vector3 diff = { curr.x - prev.x, curr.y - prev.y, curr.z - prev.z };
            float moveLen = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
            if (moveLen > 0.0001f)
            {
                Ray moveRay = { prev, { diff.x / moveLen, diff.y / moveLen, diff.z / moveLen } };
                float hitDist = 0.0f;
                if (ctx.boss->CheckRaycast(moveRay, &hitDist, &hitCarIdx, &hitPartType, &hitPartIdx))
                {
                    if (hitDist <= moveLen + 2.2f)
                    {
                        isHit = true;
                        hitPos = { prev.x + moveRay.direction.x * hitDist, prev.y + moveRay.direction.y * hitDist, prev.z + moveRay.direction.z * hitDist };
                    }
                }
            }
        }

        if (isHit)
        {
            missile->OnCollision();
            ctx.boss->OnDamaged(hitCarIdx, 6, hitPartType, hitPartIdx);
            // 巨大ボス車体に埋もれて見えないのを防ぐため、着弾時のミサイル位置からカメラ方向・上方向へ引き出す
            Vector3 fxPos = (hitPartType == BossPartType::kCarriage) ? missile->GetPreviousPosition() : hitPos;
            if (ctx.cameraObject)
            {
                const Matrix4x4& cMat = ctx.cameraObject->GetmatWorld();
                Vector3 toCam = { cMat.m[3][0] - fxPos.x, cMat.m[3][1] - fxPos.y, cMat.m[3][2] - fxPos.z };
                float len = std::sqrt(toCam.x * toCam.x + toCam.y * toCam.y + toCam.z * toCam.z);
                if (len > 0.001f)
                {
                    float pull = (hitPartType == BossPartType::kCarriage) ? 9.0f : 3.5f;
                    fxPos.x += (toCam.x / len) * pull;
                    fxPos.y += (toCam.y / len) * pull + 2.5f;
                    fxPos.z += (toCam.z / len) * pull;
                }
            }
            if (ctx.onSpawnVoxelHit)
            {
                ctx.onSpawnVoxelHit(fxPos, 30, 1.2f, 2.5f);
            }
            else if (ctx.explosionEffect)
            {
                ctx.explosionEffect->SetPosition(fxPos);
                ctx.explosionEffect->Play();
            }
            if (hitPartType != BossPartType::kCarriage)
            {
                if (ctx.score) *ctx.score += 300; // 部位破壊ボーナス
            }
            else
            {
                if (ctx.score) *ctx.score += 200;
            }
        }
    }

    // ボス撃破コールバック実行判定
    if (ctx.boss->IsDefeated() && ctx.onBossDefeated)
    {
        ctx.onBossDefeated();
    }
}

// 敵弾 vs 障害物・地形メッシュ・迎撃（プレイヤー攻撃）・自機（OBB判定＆ジャスト回避）
void CollisionManager::CheckEnemyBullets(CollisionContext& ctx)
{
    if (!ctx.enemyBullets) return;

    for (auto it = ctx.enemyBullets->begin(); it != ctx.enemyBullets->end();)
    {
        if (!(*it)->IsDead())
        {
            Vector3 curr = (*it)->GetPosition();
            Vector3 prev = (*it)->GetPreviousPosition();
            Sphere bulletSphere = { curr, 1.2f };
            bool isHit = false;

            // 1. 障害物（obstacles）との衝突判定
            if (ctx.obstacles)
            {
                for (const auto& obstacle : *ctx.obstacles)
                {
                    if (!obstacle || obstacle->IsDead()) continue;

                    if (obstacle->CheckCollision(bulletSphere))
                    {
                        isHit = true;
                        break;
                    }

                    // レイキャスト判定（すり抜け防止）
                    Vector3 diff = { curr.x - prev.x, curr.y - prev.y, curr.z - prev.z };
                    float moveLen = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);
                    if (moveLen > 0.0001f)
                    {
                        Ray moveRay = { prev, { diff.x / moveLen, diff.y / moveLen, diff.z / moveLen } };
                        float hitDist = 0.0f;
                        if (obstacle->CheckRaycast(moveRay, &hitDist))
                        {
                            if (hitDist <= moveLen + 1.2f)
                            {
                                isHit = true;
                                break;
                            }
                        }
                    }
                }
            }

            // 2. 地形・建物メッシュ（terrainModels）との衝突判定
            if (!isHit && ctx.terrainModels)
            {
                // ボス戦中の超高速カリング：
                // ボス戦では30〜50発の敵弾・ミサイルが空中で交錯するため、
                // 全弾に対して毎フレーム全地形メッシュ（数十万ポリゴン）の総当たり判定を行うとFPSが壊滅する。
                // ボス戦中は空中戦のため、地面下（Y <= 0.0f）に突入した場合のみ地面衝突として処理する。
                if (ctx.isBossSpawned)
                {
                    if (curr.y <= 0.0f)
                    {
                        isHit = true;
                    }
                }
                else
                {
                    for (const auto& modelObj : *ctx.terrainModels)
                    {
                        if (!modelObj || !modelObj->IsCollisionEnabled()) continue;

                        if (modelObj->CheckCollisionWithSphere(bulletSphere, nullptr))
                        {
                            isHit = true;
                            break;
                        }
                    }
                }
            }

            if (isHit)
            {
                (*it)->OnCollision();
                if (ctx.onSpawnEnemyBulletTerrainHit)
                {
                    ctx.onSpawnEnemyBulletTerrainHit(curr);
                }
            }
        }

        // 3. 撃墜可能ミサイル（インターセプト）判定：プレイヤーの通常弾やミサイルで撃ち落とせる
        if (!(*it)->IsDead() && (*it)->IsDestructible())
        {
            Vector3 mPos = (*it)->GetPosition();
            Sphere missileSphere = { mPos, (*it)->GetRadius() };

            if (ctx.playerBullets)
            {
                for (auto& pb : *ctx.playerBullets)
                {
                    if (pb->IsDead()) continue;
                    // 前フレーム〜現在位置の線分上の最近接点で判定し、高速移動時のすり抜けを防止
                    Vector3 prevPos = pb->GetPreviousPosition();
                    Vector3 currPos = pb->GetPosition();
                    Vector3 seg = { currPos.x - prevPos.x, currPos.y - prevPos.y, currPos.z - prevPos.z };
                    float segLenSq = seg.x * seg.x + seg.y * seg.y + seg.z * seg.z;
                    float t = 1.0f;
                    if (segLenSq > 0.0001f)
                    {
                        Vector3 toMissile = { mPos.x - prevPos.x, mPos.y - prevPos.y, mPos.z - prevPos.z };
                        t = std::clamp((toMissile.x * seg.x + toMissile.y * seg.y + toMissile.z * seg.z) / segLenSq, 0.0f, 1.0f);
                    }
                    Vector3 closestPt = {
                        prevPos.x + seg.x * t,
                        prevPos.y + seg.y * t,
                        prevPos.z + seg.z * t
                    };
                    Sphere pbSphere = { closestPt, 1.2f };
                    if (CollisionMath::IsCollision(missileSphere, pbSphere))
                    {
                        pb->OnCollision();
                        (*it)->OnDamaged(1);
                        if ((*it)->IsDead())
                        {
                            if (ctx.explosionEffect)
                            {
                                ctx.explosionEffect->SetPosition(mPos);
                                ctx.explosionEffect->Play();
                            }
                            SoundManager::GetInstance()->PlaySE("explosion.mp3", 0.75f);
                            break;
                        }
                    }
                }
            }

            if (!(*it)->IsDead() && ctx.playerMissiles)
            {
                for (auto& pm : *ctx.playerMissiles)
                {
                    if (pm->IsDead()) continue;
                    Sphere pmSphere = { pm->GetPosition(), 1.6f };
                    if (CollisionMath::IsCollision(missileSphere, pmSphere))
                    {
                        pm->OnCollision();
                        (*it)->OnDamaged(3);
                        if ((*it)->IsDead())
                        {
                            if (ctx.explosionEffect)
                            {
                                ctx.explosionEffect->SetPosition(mPos);
                                ctx.explosionEffect->Play();
                            }
                            SoundManager::GetInstance()->PlaySE("explosion.mp3", 0.85f);
                            break;
                        }
                    }
                }
            }
        }

        // 自機との衝突判定（胴体＋破損していない翼の部位別OBBで判定）
        if (!(*it)->IsDead() && ctx.player && !ctx.player->IsDead())
        {
            Vector3 currPos = (*it)->GetPosition();
            Vector3 prevPos = (*it)->GetPreviousPosition();
            float hitRadius = (*it)->GetRadius();
            Sphere bulletSphere = { currPos, hitRadius };
            Vector3 midPos = {
                (currPos.x + prevPos.x) * 0.5f,
                (currPos.y + prevPos.y) * 0.5f,
                (currPos.z + prevPos.z) * 0.5f
            };
            Sphere midSphere = { midPos, hitRadius };

            auto activeParts = ctx.player->GetActivePartOBBs();
            bool hitPlayer = false;
            for (const auto& partInfo : activeParts)
            {
                // 現在位置、または前フレームとの中間位置での判定（高速移動時のすり抜け防止）
                if (CollisionMath::IsCollision(bulletSphere, partInfo.obb) ||
                    CollisionMath::IsCollision(midSphere, partInfo.obb))
                {
                    hitPlayer = true;
                    break;
                }
            }

            if (hitPlayer)
            {
                if (ctx.player->IsRolling() && ctx.player->GetRollTimer() < 15.0f)
                {
                    // ジャスト回避成功
                    if (ctx.isJustDodgeActive) *ctx.isJustDodgeActive = true;
                    if (ctx.justDodgeTimer) *ctx.justDodgeTimer = ctx.justDodgeMaxTime;

                    auto pp = EngineServices::GetInstance()->GetPostProcess();
                    if (pp)
                    {
                        pp->SetEffectActive("Grayscale", true);
                        pp->SetEffectActive("Vignetting", true);
                    }

                    if (ctx.dodgeEffect)
                    {
                        ctx.dodgeEffect->SetPosition((*it)->GetPosition());
                        ctx.dodgeEffect->Play();
                    }

                    (*it)->OnCollision();
                }
                else
                {
                    // 被弾
                    Vector3 hitPos = (*it)->GetPosition();
                    (*it)->OnCollision();
                    ctx.player->OnCollision(&hitPos);
                    if (ctx.cameraShakeTimer) *ctx.cameraShakeTimer = 20.0f;
                }
            }
        }

        if ((*it)->IsDead())
        {
            it = ctx.enemyBullets->erase(it);
        }
        else
        {
            ++it;
        }
    }
}

// 強化リング・回復リング vs 自機（通過時にパワーアップまたはHP回復を発火）
void CollisionManager::CheckEnhanceRingsVsPlayer(CollisionContext& ctx)
{
    if (!ctx.enhanceRings) return;

    for (auto it = ctx.enhanceRings->begin(); it != ctx.enhanceRings->end();)
    {
        if (!(*it)->IsDead() && ctx.player && !ctx.player->IsDead())
        {
            if ((*it)->CheckCollision(ctx.player))
            {
                if ((*it)->GetType() == RingType::kPowerUp)
                {
                    if (ctx.onPowerUpRingCollected)
                    {
                        int newPowerUpLevel = ctx.onPowerUpRingCollected();
                        if (ctx.player)
                        {
                            ctx.player->SetPowerUpLevel(newPowerUpLevel);
                        }
                    }
                    SoundManager::GetInstance()->PlaySE("ring_PowerUp.mp3", 0.9f);

                    if (ctx.onSpawnRingPass)
                    {
                        ctx.onSpawnRingPass((*it)->GetPosition(), false);
                    }
                }
                else if ((*it)->GetType() == RingType::kHeal)
                {
                    ctx.player->Heal(3000);
                    SoundManager::GetInstance()->PlaySE("ring_Heal.mp3", 0.8f);

                    if (ctx.onSpawnRingPass)
                    {
                        ctx.onSpawnRingPass((*it)->GetPosition(), true);
                    }
                }

                (*it)->StartShrink(ctx.player);
            }
        }

        if ((*it)->IsDead())
        {
            it = ctx.enhanceRings->erase(it);
        }
        else
        {
            ++it;
        }
    }
}

// プレイヤー攻撃（通常弾・ミサイル） vs 障害物（球判定＋すり抜け防止レイキャスト）
void CollisionManager::CheckPlayerAttacksVsObstacles(CollisionContext& ctx)
{
    if (!ctx.obstacles || !ctx.playerBullets || !ctx.playerMissiles) return;

    for (auto it = ctx.obstacles->begin(); it != ctx.obstacles->end();)
    {
        // プレイヤー通常弾との判定
        for (auto& bullet : *ctx.playerBullets)
        {
            if (bullet->IsDead()) continue;

            Sphere bulletSphere = { bullet->GetPosition(), kPlayerBulletHitRadius };
            bool isHit = (*it)->CheckCollision(bulletSphere);

            if (!isHit)
            {
                isHit = CheckMovementSegmentRaycast(
                    bullet->GetPreviousPosition(),
                    bullet->GetPosition(),
                    kRaycastMargin,
                    [&](const Ray& ray, float* hitDist) { return (*it)->CheckRaycast(ray, hitDist); });
            }

            if (isHit)
            {
                bullet->OnCollision();
                (*it)->OnCollision(bullet->GetDamage());

                if (ctx.onSpawnBulletHit)
                {
                    ctx.onSpawnBulletHit(bulletSphere.center, bullet->GetVelocity());
                }
                SoundManager::GetInstance()->PlaySE("small_explosion.mp3", kSmallExplosionSeVolume);
            }
        }

        // プレイヤーミサイルとの判定
        for (auto& missile : *ctx.playerMissiles)
        {
            if (missile->IsDead()) continue;

            Sphere missileSphere = { missile->GetPosition(), kPlayerMissileHitRadius };
            bool isHit = (*it)->CheckCollision(missileSphere);

            if (!isHit)
            {
                isHit = CheckMovementSegmentRaycast(
                    missile->GetPreviousPosition(),
                    missile->GetPosition(),
                    kRaycastMargin,
                    [&](const Ray& ray, float* hitDist) { return (*it)->CheckRaycast(ray, hitDist); });
            }

            if (isHit)
            {
                missile->OnCollision();
                (*it)->Kill();

                if (ctx.onSpawnVoxelHit)
                {
                    ctx.onSpawnVoxelHit(missileSphere.center, 14, 0.6f, 1.2f);
                }
                else if (ctx.hitEffect)
                {
                    ctx.hitEffect->SetPosition(missileSphere.center);
                    ctx.hitEffect->Play();
                }
            }
        }

        if ((*it)->IsDead())
        {
            if (ctx.explosionEffect)
            {
                ctx.explosionEffect->SetPosition((*it)->GetPosition());
                ctx.explosionEffect->Play();
            }
            SoundManager::GetInstance()->PlaySE("explosion.mp3", 0.8f);
            it = ctx.obstacles->erase(it);
        }
        else
        {
            ++it;
        }
    }
}

// 自機（OBB） vs 障害物・地形メッシュの衝突判定と押し戻し応答
// 同時に TerrainCollisionDebugger へ判定対象・衝突ポリゴン数を記録し、コライダーの色を更新する
void CollisionManager::CheckPlayerVsObstaclesAndTerrain(CollisionContext& ctx)
{
    if (!ctx.player || ctx.player->IsDead() || ctx.player->IsExecutionMode() || ctx.player->IsCutsceneActive()) return;

    // 自機の現在有効な部位別OBB（胴体・左翼・右翼 ※破壊済みの翼は除外される）を取得
    auto activeParts = ctx.player->GetActivePartOBBs();

    // 1. 障害物（obstacles）とのメッシュコリジョン（部位別OBB判定）
    if (ctx.obstacles)
    {
        for (auto& obs : *ctx.obstacles)
        {
            if (!obs || obs->IsDead()) continue;

            // 1つの障害物に対して複数部位が同時に当たる場合があるため、
            // 押し戻しに使う代表結果(bestRes)と、左右翼の個別被弾フラグを分けて記録する
            CollisionResult bestRes;
            Player::PlayerPart bestPart = Player::PlayerPart::kBody;
            bool hitAny = false;
            bool hitLeftWing = false;
            bool hitRightWing = false;
            Vector3 leftWingHitPos{};
            Vector3 rightWingHitPos{};
            std::vector<Triangle> totalTestedTris;
            std::vector<Triangle> totalHitTris;

            // 自機の各部位OBBごとに障害物メッシュと判定（Broad -> Mid -> Narrow）
            for (const auto& partInfo : activeParts)
            {
                CollisionResult partRes;
                std::vector<Triangle> testedTris;
                std::vector<Triangle> hitTris;
                if (obs->CheckCollisionWithOBB(partInfo.obb, &partRes, &testedTris, &hitTris))
                {
                    // 左右の翼が接触していた場合は、後で個別ダメージを与えるため接触座標を記録
                    if (partInfo.part == Player::PlayerPart::kLeftWing)
                    {
                        hitLeftWing = true;
                        leftWingHitPos = partRes.hitPoint;
                    }
                    else if (partInfo.part == Player::PlayerPart::kRightWing)
                    {
                        hitRightWing = true;
                        rightWingHitPos = partRes.hitPoint;
                    }

                    // 押し戻し用の代表衝突を選択：
                    // 胴体(Body)への衝突を最優先し、同条件なら最もめり込みが深い結果を採用する
                    if (!hitAny ||
                        (partInfo.part == Player::PlayerPart::kBody && bestPart != Player::PlayerPart::kBody) ||
                        (partInfo.part == bestPart && partRes.penetrationDepth > bestRes.penetrationDepth))
                    {
                        bestRes = partRes;
                        bestPart = partInfo.part;
                        hitAny = true;
                    }
                }
                // デバッグ表示用に検査済み・衝突済み三角形を集約
                totalTestedTris.insert(totalTestedTris.end(), testedTris.begin(), testedTris.end());
                totalHitTris.insert(totalHitTris.end(), hitTris.begin(), hitTris.end());
            }

            // いずれかの部位が衝突していた場合：正面激突と平面擦りを判別して応答
            if (hitAny)
            {
                auto outcome = PlayerTerrainResponder::HandleCollision(
                    *ctx.player, bestRes.normal, bestRes.penetrationDepth, ctx.cameraObject, &bestRes.hitPoint, bestPart,
                    hitLeftWing, hitRightWing,
                    hitLeftWing ? &leftWingHitPos : nullptr,
                    hitRightWing ? &rightWingHitPos : nullptr);

                if (outcome.shouldSpawnSpark && ctx.onSpawnTerrainScrapeSpark)
                {
                    Vector3 fwd = { 0.0f, 0.0f, 1.0f };
                    if (ctx.cameraObject)
                    {
                        const Matrix4x4& cMat = ctx.cameraObject->GetmatWorld();
                        fwd = { cMat.m[2][0], cMat.m[2][1], cMat.m[2][2] };
                    }
                    ctx.onSpawnTerrainScrapeSpark(outcome.sparkPos, outcome.sparkNormal, fwd);
                }

                if (ctx.cameraShakeTimer)
                {
                    if (outcome.kind == PlayerTerrainResponder::ContactKind::kCrash || outcome.wingBroken)
                    {
                        *ctx.cameraShakeTimer = 20.0f;
                    }
                    else if (outcome.causedDamage)
                    {
                        *ctx.cameraShakeTimer = 12.0f;
                    }
                    else if (outcome.kind == PlayerTerrainResponder::ContactKind::kScrape)
                    {
                        // 擦り中はガリガリ削れる細かい微振動のみ
                        *ctx.cameraShakeTimer = (std::max)(*ctx.cameraShakeTimer, 2.0f);
                    }
                }
                // 押し戻しによる位置変化や翼破壊を反映させるため、次の判定前に部位OBBを最新化
                activeParts = ctx.player->GetActivePartOBBs();
            }

            // デバッガへこの障害物での判定統計（総ポリゴン数・検査数・衝突数・最深結果）を記録
            TerrainCollisionDebugger::GetInstance()->RecordCollisionCheck(
                static_cast<int>(obs->GetMeshTriangleCount()),
                totalTestedTris,
                totalHitTris,
                hitAny ? &bestRes : nullptr
            );
        }
    }

    // 2. 地形・背景メッシュ（terrainModels）とのメッシュコリジョン（障害物と同様の部位別OBB判定）
    if (ctx.terrainModels)
    {
        for (auto& modelObj : *ctx.terrainModels)
        {
            if (!modelObj) continue;

            CollisionResult bestRes;
            Player::PlayerPart bestPart = Player::PlayerPart::kBody;
            bool hitAny = false;
            bool hitLeftWing = false;
            bool hitRightWing = false;
            Vector3 leftWingHitPos{};
            Vector3 rightWingHitPos{};
            std::vector<Triangle> totalTestedTris;
            std::vector<Triangle> totalHitTris;

            // 自機の各部位OBBごとに地形メッシュと判定（Broad -> Mid -> Narrow）
            for (const auto& partInfo : activeParts)
            {
                CollisionResult partRes;
                std::vector<Triangle> testedTris;
                std::vector<Triangle> hitTris;
                if (modelObj->CheckCollisionWithOBB(partInfo.obb, &partRes, &testedTris, &hitTris))
                {
                    if (partInfo.part == Player::PlayerPart::kLeftWing)
                    {
                        hitLeftWing = true;
                        leftWingHitPos = partRes.hitPoint;
                    }
                    else if (partInfo.part == Player::PlayerPart::kRightWing)
                    {
                        hitRightWing = true;
                        rightWingHitPos = partRes.hitPoint;
                    }

                    // 胴体優先・最大めり込み深さで代表衝突を決定
                    if (!hitAny ||
                        (partInfo.part == Player::PlayerPart::kBody && bestPart != Player::PlayerPart::kBody) ||
                        (partInfo.part == bestPart && partRes.penetrationDepth > bestRes.penetrationDepth))
                    {
                        bestRes = partRes;
                        bestPart = partInfo.part;
                        hitAny = true;
                    }
                }
                totalTestedTris.insert(totalTestedTris.end(), testedTris.begin(), testedTris.end());
                totalHitTris.insert(totalHitTris.end(), hitTris.begin(), hitTris.end());
            }

            // 衝突時は正面激突と平面擦りを判別して応答
            if (hitAny)
            {
                auto outcome = PlayerTerrainResponder::HandleCollision(
                    *ctx.player, bestRes.normal, bestRes.penetrationDepth, ctx.cameraObject, &bestRes.hitPoint, bestPart,
                    hitLeftWing, hitRightWing,
                    hitLeftWing ? &leftWingHitPos : nullptr,
                    hitRightWing ? &rightWingHitPos : nullptr);

                if (outcome.shouldSpawnSpark && ctx.onSpawnTerrainScrapeSpark)
                {
                    Vector3 fwd = { 0.0f, 0.0f, 1.0f };
                    if (ctx.cameraObject)
                    {
                        const Matrix4x4& cMat = ctx.cameraObject->GetmatWorld();
                        fwd = { cMat.m[2][0], cMat.m[2][1], cMat.m[2][2] };
                    }
                    ctx.onSpawnTerrainScrapeSpark(outcome.sparkPos, outcome.sparkNormal, fwd);
                }

                if (ctx.cameraShakeTimer)
                {
                    if (outcome.kind == PlayerTerrainResponder::ContactKind::kCrash || outcome.wingBroken)
                    {
                        *ctx.cameraShakeTimer = 20.0f;
                    }
                    else if (outcome.causedDamage)
                    {
                        *ctx.cameraShakeTimer = 12.0f;
                    }
                    else if (outcome.kind == PlayerTerrainResponder::ContactKind::kScrape)
                    {
                        *ctx.cameraShakeTimer = (std::max)(*ctx.cameraShakeTimer, 2.0f);
                    }
                }
                activeParts = ctx.player->GetActivePartOBBs();
            }

            // デバッガへこの地形オブジェクトでの判定統計を記録
            TerrainCollisionDebugger::GetInstance()->RecordCollisionCheck(
                static_cast<int>(modelObj->GetMeshTriangleCount()),
                totalTestedTris,
                totalHitTris,
                hitAny ? &bestRes : nullptr
            );
        }

        // フレーム内の衝突有無に応じて、自機デバッグ用OBBコライダーの表示色を更新
        if (TerrainCollisionDebugger::GetInstance()->IsHit())
        {
            ctx.player->SetColliderColor({ 1.0f, 0.15f, 0.15f, 1.0f }); // 衝突中: 鮮やかな赤色
        }
        else
        {
            ctx.player->SetColliderColor({ 0.0f, 1.0f, 1.0f, 1.0f }); // 安全時: 鮮やかな水色
        }
    }
}

// プレイヤー通常弾（球） vs 地形メッシュ（移動線分AABBカリング＋BVH anyHit判定）
void CollisionManager::CheckPlayerBulletsVsTerrain(CollisionContext& ctx)
{
    if (!ctx.playerBullets || !ctx.terrainModels) return;

    const float bulletRadius = kBulletTerrainRadius;
    const float maxStepDist = bulletRadius * kBulletTerrainStepScale;

    for (auto& bullet : *ctx.playerBullets)
    {
        if (bullet->IsDead()) continue;

        Vector3 prev = bullet->GetPreviousPosition();
        Vector3 curr = bullet->GetPosition();
        Vector3 diff = { curr.x - prev.x, curr.y - prev.y, curr.z - prev.z };
        float moveLen = std::sqrt(diff.x * diff.x + diff.y * diff.y + diff.z * diff.z);

        // 弾の移動線分全体を包むAABBを算出し、無関係な遠方地形を事前カリング
        const float segMinX = (std::min)(prev.x, curr.x) - bulletRadius;
        const float segMaxX = (std::max)(prev.x, curr.x) + bulletRadius;
        const float segMinY = (std::min)(prev.y, curr.y) - bulletRadius;
        const float segMaxY = (std::max)(prev.y, curr.y) + bulletRadius;
        const float segMinZ = (std::min)(prev.z, curr.z) - bulletRadius;
        const float segMaxZ = (std::max)(prev.z, curr.z) + bulletRadius;

        // 移動距離が弾の直径を超える場合はサブステップで補間判定し、薄い地形のすり抜けを防止
        int steps = (std::clamp)(static_cast<int>(std::ceil(moveLen / maxStepDist)), 1, kBulletTerrainMaxSteps);
        bool hitTerrain = false;

        for (auto& modelObj : *ctx.terrainModels)
        {
            // コリジョン無効・背景専用の遠景山モデルは判定対象外
            if (!modelObj || !modelObj->IsCollisionEnabled() || modelObj->IsBackgroundMountain()) continue;

            // 地形全体のBroad-Phase AABBと弾移動線分AABBの交差で高速スキップ
            AABB terrainAABB{};
            if (!modelObj->GetMeshBroadAABB(terrainAABB)) continue;
            if (terrainAABB.max.x < segMinX || terrainAABB.min.x > segMaxX ||
                terrainAABB.max.y < segMinY || terrainAABB.min.y > segMaxY ||
                terrainAABB.max.z < segMinZ || terrainAABB.min.z > segMaxZ)
            {
                continue;
            }

            // 交差した地形に対してのみサブステップ球体判定（anyHit=trueで初撃即終了）
            for (int s = 1; s <= steps; ++s)
            {
                float t = static_cast<float>(s) / static_cast<float>(steps);
                Vector3 samplePos = {
                    prev.x + diff.x * t,
                    prev.y + diff.y * t,
                    prev.z + diff.z * t
                };
                Sphere bulletSphere = { samplePos, bulletRadius };

                CollisionResult colRes;
                if (modelObj->CheckCollisionWithSphere(bulletSphere, &colRes, true))
                {
                    bullet->OnCollision();
                    if (ctx.onSpawnBulletHit)
                    {
                        Vector3 hitPos = colRes.isHit ? colRes.hitPoint : samplePos;
                        ctx.onSpawnBulletHit(hitPos, bullet->GetVelocity());
                    }
                    hitTerrain = true;
                    break;
                }
            }
            if (hitTerrain) break;
        }
    }
}

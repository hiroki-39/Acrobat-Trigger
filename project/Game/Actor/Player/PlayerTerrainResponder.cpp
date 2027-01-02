#define NOMINMAX
#include "PlayerTerrainResponder.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <algorithm>
#include <cmath>

using namespace KHEngine;

namespace {
constexpr int kTerrainBodyDamage = 1000;
constexpr int kTerrainWingDamage = 500;
constexpr int kScrapeBodyDamage = 500;
constexpr int kScrapeWingDamage = 350;
constexpr float kTerrainHitInvincibilityFrames = 45.0f;
constexpr float kFrameDeltaSec = 1.0f / 60.0f;

// 平面擦り（スクレイプ）設定
constexpr float kHeadOnNormalZThreshold = -0.35f; // これより手前向きなら正面激突、それ以外は平面擦り
constexpr float kScrapeDamageIntervalSec = 0.50f; // 擦り継続ダメージの発生間隔（0.5秒おき）
constexpr float kScrapeRecoverRate = 2.2f;        // 離れた際の蓄積タイマー回復倍率
constexpr float kScrapePushMargin = 0.06f;        // 表面スライド時の微小押し戻しマージン
constexpr float kScrapeMaxPushPerFrame = 1.2f;    // 表面スライド時の1フレーム押し戻し上限
constexpr float kBorderMargin = 2.5f;             // 移動制限枠端の安全マージン
} // namespace

void PlayerTerrainResponder::UpdateScrapeState(Player& player, float gameSpeed)
{
	if (!player.wasScrapingThisFrame_)
	{
		if (player.terrainScrapeTimer_ > 0.0f)
		{
			player.terrainScrapeTimer_ = (std::max)(0.0f, player.terrainScrapeTimer_ - (kFrameDeltaSec * gameSpeed * kScrapeRecoverRate));
		}
	}
	player.wasScrapingThisFrame_ = false;
}

PlayerTerrainResponder::Outcome PlayerTerrainResponder::HandleCollision(
	Player& player,
	const Vector3& worldNormal,
	float penetrationDepth,
	Object3d* parentCamera,
	const Vector3* hitPoint,
	Player::PlayerPart hitPart,
	bool hitLeftWing,
	bool hitRightWing,
	const Vector3* leftWingHitPos,
	const Vector3* rightWingHitPos)
{
	Outcome outcome{};
	if (player.isDead_)
	{
		return outcome;
	}

	// ワールド法線をカメラのローカル空間（X:左右, Y:上下, Z:前後）に変換
	Vector3 localNormal = worldNormal;
	if (parentCamera)
	{
		const Matrix4x4& cMat = parentCamera->GetmatWorld();
		localNormal.x = worldNormal.x * cMat.m[0][0] + worldNormal.y * cMat.m[0][1] + worldNormal.z * cMat.m[0][2];
		localNormal.y = worldNormal.x * cMat.m[1][0] + worldNormal.y * cMat.m[1][1] + worldNormal.z * cMat.m[1][2];
		localNormal.z = worldNormal.x * cMat.m[2][0] + worldNormal.y * cMat.m[2][1] + worldNormal.z * cMat.m[2][2];
		float len = std::sqrt(localNormal.x * localNormal.x + localNormal.y * localNormal.y + localNormal.z * localNormal.z);
		if (len > 0.0001f)
		{
			localNormal.x /= len;
			localNormal.y /= len;
			localNormal.z /= len;
		}
	}

	// 衝突点から自機中心へのベクトル（カメラ空間）
	Vector3 hitOffsetLocal = { 0.0f, 0.0f, 0.0f };
	bool hasHitOffset = false;
	if (hitPoint && parentCamera)
	{
		OBB myOBB = player.GetWorldOBB();
		Vector3 diffWorld = { myOBB.center.x - hitPoint->x, myOBB.center.y - hitPoint->y, myOBB.center.z - hitPoint->z };
		const Matrix4x4& cMat = parentCamera->GetmatWorld();
		hitOffsetLocal.x = diffWorld.x * cMat.m[0][0] + diffWorld.y * cMat.m[0][1] + diffWorld.z * cMat.m[0][2];
		hitOffsetLocal.y = diffWorld.x * cMat.m[1][0] + diffWorld.y * cMat.m[1][1] + diffWorld.z * cMat.m[1][2];
		hitOffsetLocal.z = diffWorld.x * cMat.m[2][0] + diffWorld.y * cMat.m[2][1] + diffWorld.z * cMat.m[2][2];
		hasHitOffset = true;
	}

	float spaceLeft = player.logicalPosition_.x - (-player.playerLimitX_);
	float spaceRight = player.playerLimitX_ - player.logicalPosition_.x;
	float spaceDown = player.logicalPosition_.y - player.playerLimitYMin_;
	float spaceUp = player.playerLimitYMax_ - player.logicalPosition_.y;

	float pushDirX = localNormal.x;
	float pushDirY = localNormal.y;

	// 正面激突 vs 平面擦り（床・天井・ビル側面）の自動判別
	const bool isHeadOn = (localNormal.z < kHeadOnNormalZThreshold);

	if (isHeadOn)
	{
		outcome.kind = ContactKind::kCrash;

		float desiredX = 0.0f;
		if (hasHitOffset && std::abs(hitOffsetLocal.x) > 0.15f)
		{
			desiredX = (hitOffsetLocal.x > 0.0f) ? 1.0f : -1.0f;
		}
		else if (std::abs(localNormal.x) > 0.15f)
		{
			desiredX = (localNormal.x > 0.0f) ? 1.0f : -1.0f;
		}
		else
		{
			desiredX = (spaceRight >= spaceLeft) ? 1.0f : -1.0f;
		}

		if (desiredX > 0.0f && spaceRight < kBorderMargin) desiredX = -1.0f;
		else if (desiredX < 0.0f && spaceLeft < kBorderMargin) desiredX = 1.0f;

		float desiredY = 0.0f;
		if (hasHitOffset && std::abs(hitOffsetLocal.y) > 0.15f)
		{
			desiredY = (hitOffsetLocal.y > 0.0f) ? 1.0f : -1.0f;
		}
		else if (std::abs(localNormal.y) > 0.15f)
		{
			desiredY = (localNormal.y > 0.0f) ? 1.0f : -1.0f;
		}
		else
		{
			desiredY = 1.0f;
		}

		if (desiredY < 0.0f && spaceDown < kBorderMargin) desiredY = 1.0f;
		else if (desiredY > 0.0f && spaceUp < kBorderMargin) desiredY = -1.0f;

		pushDirX = desiredX;
		pushDirY = desiredY;
	}
	else
	{
		outcome.kind = ContactKind::kScrape;

		// 平面擦り時の枠外押し出し防止
		if (pushDirX > 0.0f && spaceRight < kBorderMargin) pushDirX = 0.0f;
		else if (pushDirX < 0.0f && spaceLeft < kBorderMargin) pushDirX = 0.0f;
		if (pushDirY < 0.0f && spaceDown < kBorderMargin) pushDirY = 0.0f;
		else if (pushDirY > 0.0f && spaceUp < kBorderMargin) pushDirY = 0.0f;
	}

	float dirLen = std::sqrt(pushDirX * pushDirX + pushDirY * pushDirY);
	if (dirLen > 0.0001f)
	{
		pushDirX /= dirLen;
		pushDirY /= dirLen;
	}
	else
	{
		pushDirX = 0.0f;
		pushDirY = 1.0f;
	}

	if (isHeadOn)
	{
		// --- A. 正面激突：しっかり押し戻し＋反発ノックバック＋即ダメージ ---
		constexpr float kMinEscapePush = 1.6f;
		constexpr float kHeadOnPushScale = 1.6f;
		float basePenetration = (std::max)(penetrationDepth + player.terrainPushMargin_, kMinEscapePush);
		float pushAmount = (std::min)(basePenetration, 3.0f) * kHeadOnPushScale;

		player.logicalPosition_.x += pushDirX * pushAmount;
		player.logicalPosition_.y += pushDirY * pushAmount;
		player.reticlePosition_.x += pushDirX * pushAmount;
		player.reticlePosition_.y += pushDirY * pushAmount;

		player.logicalPosition_.x = std::clamp(player.logicalPosition_.x, -player.playerLimitX_, player.playerLimitX_);
		player.logicalPosition_.y = std::clamp(player.logicalPosition_.y, player.playerLimitYMin_, player.playerLimitYMax_);
		player.reticlePosition_.x = std::clamp(player.reticlePosition_.x, -player.playerLimitX_ * 1.05f, player.playerLimitX_ * 1.05f);
		player.reticlePosition_.y = std::clamp(player.reticlePosition_.y, player.playerLimitYMin_ * 1.05f, player.playerLimitYMax_ * 1.05f);

		player.terrainBlockTimer_ = 14.0f;
		player.terrainBlockDir_ = { -pushDirX, -pushDirY };

		float velDot = player.velocity_.x * pushDirX + player.velocity_.y * pushDirY;
		if (velDot < 0.0f)
		{
			player.velocity_.x -= velDot * pushDirX;
			player.velocity_.y -= velDot * pushDirY;
		}
		player.velocity_.x += pushDirX * (player.terrainKnockbackPower_ * 1.5f);
		player.velocity_.y += pushDirY * (player.terrainKnockbackPower_ * 1.5f);

		if (player.logicalPosition_.x <= -player.playerLimitX_ + 0.1f && player.velocity_.x < 0.0f) player.velocity_.x = 0.0f;
		if (player.logicalPosition_.x >= player.playerLimitX_ - 0.1f && player.velocity_.x > 0.0f) player.velocity_.x = 0.0f;
		if (player.logicalPosition_.y <= player.playerLimitYMin_ + 0.1f && player.velocity_.y < 0.0f) player.velocity_.y = 0.0f;
		if (player.logicalPosition_.y >= player.playerLimitYMax_ - 0.1f && player.velocity_.y > 0.0f) player.velocity_.y = 0.0f;

		const bool wasLeftBroken = player.IsLeftWingBroken();
		const bool wasRightBroken = player.IsRightWingBroken();

		bool wingDamaged = false;
		if (hitPart == Player::PlayerPart::kLeftWing || hitLeftWing)
		{
			wingDamaged = player.DamageWing(Player::PlayerPart::kLeftWing, leftWingHitPos ? leftWingHitPos : hitPoint) || wingDamaged;
		}
		if (hitPart == Player::PlayerPart::kRightWing || hitRightWing)
		{
			wingDamaged = player.DamageWing(Player::PlayerPart::kRightWing, rightWingHitPos ? rightWingHitPos : hitPoint) || wingDamaged;
		}
		outcome.wingBroken = (!wasLeftBroken && player.IsLeftWingBroken()) || (!wasRightBroken && player.IsRightWingBroken());

		bool causedDamage = wingDamaged;
		if (!player.isGodMode_ && !player.isExecutionMode_ && !player.isCutsceneActive_ && player.invincibilityTimer_ <= 0.0f)
		{
			int terrainDamage = (hitPart == Player::PlayerPart::kBody) ? kTerrainBodyDamage : kTerrainWingDamage;
			player.hp_ -= terrainDamage;
			player.TriggerDamageFeedback(hitPoint);
			if (player.hp_ <= 0)
			{
				player.isDead_ = true;
			}
			else
			{
				player.invincibilityTimer_ = kTerrainHitInvincibilityFrames;
			}
			causedDamage = true;
		}
		outcome.causedDamage = causedDamage;
	}
	else
	{
		// --- B. 平面擦り（グラインド）：跳ね返さず表面スライド＋サイバー火花＋0.5秒おきダメージ ---
		float pushAmount = std::clamp(penetrationDepth + kScrapePushMargin, 0.02f, kScrapeMaxPushPerFrame);

		player.logicalPosition_.x += pushDirX * pushAmount;
		player.logicalPosition_.y += pushDirY * pushAmount;
		player.reticlePosition_.x += pushDirX * pushAmount;
		player.reticlePosition_.y += pushDirY * pushAmount;

		player.logicalPosition_.x = std::clamp(player.logicalPosition_.x, -player.playerLimitX_, player.playerLimitX_);
		player.logicalPosition_.y = std::clamp(player.logicalPosition_.y, player.playerLimitYMin_, player.playerLimitYMax_);
		player.reticlePosition_.x = std::clamp(player.reticlePosition_.x, -player.playerLimitX_ * 1.05f, player.playerLimitX_ * 1.05f);
		player.reticlePosition_.y = std::clamp(player.reticlePosition_.y, player.playerLimitYMin_ * 1.05f, player.playerLimitYMax_ * 1.05f);

		// 壁へ向かう速度成分のみを打ち消し、通常擦り中はノックバック反発・入力遮断を行わない
		float velDot = player.velocity_.x * pushDirX + player.velocity_.y * pushDirY;
		if (velDot < 0.0f)
		{
			player.velocity_.x -= velDot * pushDirX;
			player.velocity_.y -= velDot * pushDirY;
		}

		if (player.logicalPosition_.x <= -player.playerLimitX_ + 0.1f && player.velocity_.x < 0.0f) player.velocity_.x = 0.0f;
		if (player.logicalPosition_.x >= player.playerLimitX_ - 0.1f && player.velocity_.x > 0.0f) player.velocity_.x = 0.0f;
		if (player.logicalPosition_.y <= player.playerLimitYMin_ + 0.1f && player.velocity_.y < 0.0f) player.velocity_.y = 0.0f;
		if (player.logicalPosition_.y >= player.playerLimitYMax_ - 0.1f && player.velocity_.y > 0.0f) player.velocity_.y = 0.0f;

		// 火花発生位置・法線を記録
		outcome.shouldSpawnSpark = true;
		outcome.sparkPos = hitPoint ? *hitPoint : player.GetWorldPosition();
		outcome.sparkNormal = worldNormal;

		// 1フレーム内の複数メッシュ接触による二重加算を防ぎつつ 0.5秒おきにダメージ＆翼損傷を進行
		if (!player.wasScrapingThisFrame_)
		{
			player.wasScrapingThisFrame_ = true;
			player.terrainScrapeTimer_ += kFrameDeltaSec;

			if (player.terrainScrapeTimer_ >= kScrapeDamageIntervalSec)
			{
				player.terrainScrapeTimer_ -= kScrapeDamageIntervalSec;

				const bool wasLeftBroken = player.IsLeftWingBroken();
				const bool wasRightBroken = player.IsRightWingBroken();

				// 左右の壁に擦っている場合、胴体判定優先でも壁側の翼へ確実に損傷を進行させる
				bool applyLeftWing = (hitPart == Player::PlayerPart::kLeftWing || hitLeftWing);
				bool applyRightWing = (hitPart == Player::PlayerPart::kRightWing || hitRightWing);
				if (!applyLeftWing && !applyRightWing)
				{
					if (localNormal.x > 0.35f) applyLeftWing = true;       // 左側の壁に擦っている -> 左翼
					else if (localNormal.x < -0.35f) applyRightWing = true; // 右側の壁に擦っている -> 右翼
				}

				bool wingDamaged = false;
				if (applyLeftWing)
				{
					wingDamaged = player.DamageWing(Player::PlayerPart::kLeftWing, leftWingHitPos ? leftWingHitPos : hitPoint) || wingDamaged;
				}
				if (applyRightWing)
				{
					wingDamaged = player.DamageWing(Player::PlayerPart::kRightWing, rightWingHitPos ? rightWingHitPos : hitPoint) || wingDamaged;
				}

				const bool newlyBrokenWing = (!wasLeftBroken && player.IsLeftWingBroken()) || (!wasRightBroken && player.IsRightWingBroken());
				outcome.wingBroken = newlyBrokenWing;

				// 一定量擦り続けて翼が破損した瞬間は、以前と同様に大きく弾き返す（ノックバック＋一時入力遮断）
				if (newlyBrokenWing)
				{
					constexpr float kWingBreakEscapePush = 1.8f;
					player.logicalPosition_.x = std::clamp(player.logicalPosition_.x + pushDirX * kWingBreakEscapePush, -player.playerLimitX_, player.playerLimitX_);
					player.logicalPosition_.y = std::clamp(player.logicalPosition_.y + pushDirY * kWingBreakEscapePush, player.playerLimitYMin_, player.playerLimitYMax_);
					player.reticlePosition_.x = std::clamp(player.reticlePosition_.x + pushDirX * kWingBreakEscapePush, -player.playerLimitX_ * 1.05f, player.playerLimitX_ * 1.05f);
					player.reticlePosition_.y = std::clamp(player.reticlePosition_.y + pushDirY * kWingBreakEscapePush, player.playerLimitYMin_ * 1.05f, player.playerLimitYMax_ * 1.05f);
					player.terrainBlockTimer_ = 14.0f;
					player.terrainBlockDir_ = { -pushDirX, -pushDirY };
					player.velocity_.x += pushDirX * (player.terrainKnockbackPower_ * 1.5f);
					player.velocity_.y += pushDirY * (player.terrainKnockbackPower_ * 1.5f);
				}

				bool causedDamage = wingDamaged;
				if (!player.isGodMode_ && !player.isExecutionMode_ && !player.isCutsceneActive_)
				{
					int scrapeDamage = (applyLeftWing || applyRightWing) ? kScrapeWingDamage : kScrapeBodyDamage;
					player.hp_ -= scrapeDamage;
					player.TriggerDamageFeedback(hitPoint);
					if (player.hp_ <= 0)
					{
						player.isDead_ = true;
					}
					causedDamage = true;
				}
				outcome.causedDamage = causedDamage;
			}
		}
	}

	// 押し戻し後の座標のみを即時反映（Update3DObjectOnly()は回転をbaseRotation_へ上書きしてしまうため、
	// 現在の機体傾き・90度ナイフエッジ・ロール姿勢を保持したまま位置とコライダーだけを更新する）
	if (player.object_)
	{
		player.object_->SetTranslate(Vector3(
			player.logicalPosition_.x + player.modelPosOffset_.x,
			player.logicalPosition_.y + player.modelPosOffset_.y,
			player.logicalPosition_.z + player.modelPosOffset_.z
		));
		player.object_->Update();

		if (player.colliderObject_)
		{
			player.colliderObject_->SetTranslate(player.object_->GetTranslate());
			player.colliderObject_->SetRotationQuaternion(player.object_->GetRotationQuaternion());
			player.colliderObject_->Update();
		}
		player.UpdateModularWingObjectsAndColliders(0.0f);
	}
	return outcome;
}

#pragma once
#include "BaseBullet.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>

class Enemy;

class PlayerBullet : public BaseBullet
{
public:
	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& position, const KHEngine::Vector3& velocity, KHEngine::Object3d* parent, Enemy* targetEnemy = nullptr);

	/// <summary>
	/// 更新
	/// </summary>
	void Update(float gameSpeed = 1.0f) override;

	/// <summary>
	/// 3DオブジェクトOnlyの更新を行う。
	/// </summary>
	void Update3DObjectOnly() override
	{
		if (object_) object_->Update();
		if (trailObject_) trailObject_->Update();
	}

	/// <summary>
	/// 描画
	/// </summary>
	void Draw() override;

	/// <summary>
	/// Colliderの描画を行う。
	/// </summary>
	void DrawCollider() override;

	// デッドフラグ
	bool IsDead() const override { return isDead_; }

	/// <summary>
	/// 位置を取得する。
	/// </summary>
	/// <returns>取得した位置。</returns>
	const KHEngine::Vector3& GetPosition() const override { return logicalPosition_; }

	/// <summary>
	/// Previous位置を取得する。
	/// </summary>
	/// <returns>取得したPrevious位置。</returns>
	const KHEngine::Vector3& GetPreviousPosition() const override { return previousPosition_; }

	/// <summary>
	/// 速度を取得する。
	/// </summary>
	/// <returns>取得した速度。</returns>
	const KHEngine::Vector3& GetVelocity() const { return velocity_; }

	/// <summary>
	/// 衝突発生時のコールバック処理を行う。
	/// </summary>
	void OnCollision() override
	{
		if (isPenetrating_)
		{
			penetrationCount_--;
			if (penetrationCount_ <= 0)
			{
				isDead_ = true;
			}
		}
		else
		{
			isDead_ = true;
		}
	}

	// 威力・貫通・射程・外見カスタマイズ
	float GetDamage() const { return damage_; }

	/// <summary>
	/// ダメージ処理を設定する。
	/// </summary>
	/// <param name="dmg">dmg</param>
	void SetDamage(float dmg) { damage_ = dmg; }

	/// <summary>
	/// 最大距離計算を取得する。
	/// </summary>
	/// <returns>取得した最大距離計算。</returns>
	float GetMaxDistance() const { return maxDistance_; }

	/// <summary>
	/// 最大距離計算を設定する。
	/// </summary>
	/// <param name="maxDist">maxDist</param>
	void SetMaxDistance(float maxDist) { maxDistance_ = maxDist; }

	/// <summary>
	/// Penetratingかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsPenetrating() const { return isPenetrating_; }

	/// <summary>
	/// Penetratingを設定する。
	/// </summary>
	/// <param name="penetrating">penetrating</param>
	/// <param name="maxPenetrations">maxPenetrations</param>
	void SetPenetrating(bool penetrating, int maxPenetrations = 5)
	{
		isPenetrating_ = penetrating;
		penetrationCount_ = maxPenetrations;
	}

	/// <summary>
	/// 弾スケールを設定する。
	/// </summary>
	/// <param name="scale">スケール値</param>
	void SetBulletScale(const KHEngine::Vector3& scale)
	{
		targetScale_ = scale;
		targetTrailScale_ = { scale.x * 0.8f, scale.y * 0.8f, scale.z * 1.3f };
		if (colliderObject_) colliderObject_->SetScale({ scale.x * 2.8f, scale.y * 2.8f, scale.z * 0.8f });
		UpdateVisualTransform();
	}

	/// <summary>
	/// 弾色を設定する。
	/// </summary>
	/// <param name="color">色（RGBA）</param>
	void SetBulletColor(const KHEngine::Vector4& color)
	{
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

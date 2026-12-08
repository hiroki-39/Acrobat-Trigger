#pragma once
#include "BaseBullet.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>

class Enemy;
class ArmoredTrainBoss;

class PlayerMissile : public BaseBullet
{
public:
	enum class Phase
	{
		kDrop,    // 発射直後、自機から落下・分離するフェーズ
		kFlight   // スラスターを点火し、ターゲットに向かって飛行するフェーズ
	};

	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	/// <param name="position">座標</param>
	/// <param name="rotation">回転角</param>
	/// <param name="velocity">速度ベクトル</param>
	/// <param name="parent">parent</param>
	/// <param name="targetEnemy">target敵</param>
	/// <param name="targetBoss">targetボス</param>
	/// <param name="targetCarriageIndex">target車両インデックス</param>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& position, const KHEngine::Vector3& rotation, const KHEngine::Vector3& velocity, KHEngine::Object3d* parent, Enemy* targetEnemy = nullptr, ArmoredTrainBoss* targetBoss = nullptr, int targetCarriageIndex = -1);

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="gameSpeed">game速度</param>
	void Update(float gameSpeed = 1.0f) override;

	/// <summary>
	/// 3DオブジェクトOnlyの更新を行う。
	/// </summary>
	void Update3DObjectOnly() override { if (object_) object_->Update(); }

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	void Draw() override;

	/// <summary>
	/// Colliderの描画を行う。
	/// </summary>
	void DrawCollider() override;

	/// <summary>
	/// 死亡状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDead() const override { return isDead_; }

	/// <summary>
	/// 位置を取得する。
	/// </summary>
	/// <returns>取得した位置。</returns>
	const KHEngine::Vector3& GetPosition() const override { return object_ ? object_->GetTranslate() : position_; }

	/// <summary>
	/// Previous位置を取得する。
	/// </summary>
	/// <returns>取得したPrevious位置。</returns>
	const KHEngine::Vector3& GetPreviousPosition() const override { return previousPosition_; }

	// 衝突時の処理
	void OnCollision() override { isDead_ = true; }

	/// <summary>
	/// 現在フェーズを取得する。
	/// </summary>
	/// <returns>取得した現在フェーズ。</returns>
	Phase GetCurrentPhase() const { return currentPhase_; }

private:
	std::unique_ptr<KHEngine::Object3d> object_ = nullptr;
	std::unique_ptr<KHEngine::Object3d> colliderObject_ = nullptr;

	KHEngine::Vector3 spawnPosition_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 position_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 previousPosition_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 rotation_ = { 0.0f, 0.0f, 0.0f };

	bool isDead_ = false;
	float deathTimer_ = 180.0f; // 寿命（フレーム: 約3秒）
	float maxFlightDistance_ = 380.0f; // 最大飛行射程（m）

	Enemy* targetEnemy_ = nullptr;
	ArmoredTrainBoss* targetBoss_ = nullptr;
	int targetCarriageIndex_ = -1;

	Phase currentPhase_ = Phase::kDrop;
	float phaseTimer_ = 0.0f;
	const float dropDuration_ = 12.0f; // 落下フェーズの長さ (フレーム数。12.0f = 0.2秒)
};

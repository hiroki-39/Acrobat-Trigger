#pragma once
#include "BaseBullet.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>

class Player;

class EnemyBullet : public BaseBullet
{
public:
	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	/// <param name="position">座標</param>
	/// <param name="velocity">速度ベクトル</param>
	/// <param name="isHoming">isHoming</param>
	/// <param name="targetPlayer">targetプレイヤー</param>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& position, const KHEngine::Vector3& velocity, bool isHoming = false, Player* targetPlayer = nullptr);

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
	const KHEngine::Vector3& GetPosition() const override { return object_ ? object_->GetTranslate() : velocity_; }

	/// <summary>
	/// Previous位置を取得する。
	/// </summary>
	/// <returns>取得したPrevious位置。</returns>
	const KHEngine::Vector3& GetPreviousPosition() const override { return previousPosition_; }

	/// <summary>
	/// 衝突発生時のコールバック処理を行う。
	/// </summary>
	void OnCollision() override { isDead_ = true; }

	// 迎撃（撃墜）可能ミサイル関連の仮想インターフェース
	virtual bool IsDestructible() const { return false; }

	/// <summary>
	/// ミサイルかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	virtual bool IsMissile() const { return false; }
	virtual void OnDamaged(int damage = 1) { (void)damage; }

	/// <summary>
	/// 半径を取得する。
	/// </summary>
	/// <returns>取得した半径。</returns>
	virtual float GetRadius() const { return 1.2f; }

protected:
	/// <summary>
	/// オブジェクト3dを取得する。
	/// </summary>
	/// <returns>取得したオブジェクト3d。</returns>
	KHEngine::Object3d* GetObject3d() const { return object_.get(); }

	/// <summary>
	/// Objectsを設定する。
	/// </summary>
	/// <param name="obj">obj</param>
	/// <param name="colObj">colObj</param>
	void SetObjects(std::unique_ptr<KHEngine::Object3d> obj, std::unique_ptr<KHEngine::Object3d> colObj)
	{
		object_ = std::move(obj);
		colliderObject_ = std::move(colObj);
	}

	/// <summary>
	/// 速度を取得する。
	/// </summary>
	/// <returns>取得した速度。</returns>
	const KHEngine::Vector3& GetVelocity() const { return velocity_; }

	/// <summary>
	/// 速度を設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetVelocity(const KHEngine::Vector3& v) { velocity_ = v; }

	/// <summary>
	/// 回転を取得する。
	/// </summary>
	/// <returns>取得した回転。</returns>
	const KHEngine::Vector3& GetRotation() const { return rotation_; }

	/// <summary>
	/// 回転を設定する。
	/// </summary>
	/// <param name="r">r</param>
	void SetRotation(const KHEngine::Vector3& r) { rotation_ = r; }

	/// <summary>
	/// Previous位置を設定する。
	/// </summary>
	/// <param name="p">p</param>
	void SetPreviousPosition(const KHEngine::Vector3& p) { previousPosition_ = p; }

	/// <summary>
	/// 死亡状態を設定する。
	/// </summary>
	/// <param name="dead">dead</param>
	void SetDead(bool dead) { isDead_ = dead; }

	/// <summary>
	/// Deathタイマーを取得する。
	/// </summary>
	/// <returns>取得したDeathタイマー。</returns>
	float GetDeathTimer() const { return deathTimer_; }

	/// <summary>
	/// Deathタイマーを設定する。
	/// </summary>
	/// <param name="t">補間係数（0.0〜1.0）</param>
	void SetDeathTimer(float t) { deathTimer_ = t; }

	/// <summary>
	/// DecrementDeathタイマー処理を行う。
	/// </summary>
	/// <param name="amount">量</param>
	void DecrementDeathTimer(float amount) { deathTimer_ -= amount; }

	/// <summary>
	/// ターゲットプレイヤーを取得する。
	/// </summary>
	/// <returns>取得したターゲットプレイヤー。</returns>
	Player* GetTargetPlayer() const { return targetPlayer_; }

	/// <summary>
	/// ターゲットプレイヤーを設定する。
	/// </summary>
	/// <param name="p">p</param>
	void SetTargetPlayer(Player* p) { targetPlayer_ = p; }

private:
	std::unique_ptr<KHEngine::Object3d> object_ = nullptr; // 高エネルギーレーザービーム または ミサイル
	std::unique_ptr<KHEngine::Object3d> colliderObject_ = nullptr;
	KHEngine::Vector3 velocity_ = { 0.0f, 0.0f, -1.5f };
	KHEngine::Vector3 rotation_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 previousPosition_ = { 0.0f, 0.0f, 0.0f };
	bool isDead_ = false;
	float deathTimer_ = 180.0f;

	bool isHoming_ = false;
	Player* targetPlayer_ = nullptr;
};

/// <summary>
/// 撃墜可能な敵誘導ミサイル（EnemyBulletの派生クラスとしてポリモーフィズムで統一管理）
/// </summary>
class EnemyMissile : public EnemyBullet
{
public:
	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	/// <param name="position">座標</param>
	/// <param name="launchVel">launch速度</param>
	/// <param name="targetPlayer">targetプレイヤー</param>
	/// <param name="salvoIndex">salvoインデックス</param>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& position, const KHEngine::Vector3& launchVel, Player* targetPlayer, int salvoIndex = 0);

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="gameSpeed">game速度</param>
	void Update(float gameSpeed = 1.0f) override;

	/// <summary>
	/// Destructibleかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDestructible() const override { return true; }

	/// <summary>
	/// ミサイルかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsMissile() const override { return true; }

	/// <summary>
	/// Damaged発生時のコールバック処理を行う。
	/// </summary>
	/// <param name="damage">ダメージ量</param>
	void OnDamaged(int damage = 1) override;

	/// <summary>
	/// 半径を取得する。
	/// </summary>
	/// <returns>取得した半径。</returns>
	float GetRadius() const override { return 2.5f; }

private:
	int hp_ = 1;
	int missilePhase_ = 0; // 0: 上昇, 1: 追尾突進
	float missilePhaseTimer_ = 0.0f;
	int salvoIndex_ = 0;
	bool hasPassedPlayer_ = false;
	float prevDistToPlayer_ = 99999.0f;
};

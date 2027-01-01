#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>
#include <string>
#include "KHEngine/Scene/LevelLoader.h"
#include "KHEngine/Math/CollisionMath.h"
#include "Game/System/Rail.h"
#include <list>

class Player;
class EnemyBullet;

/// <summary>
/// 敵の行動パターンを多態化するための基底インターフェース
/// </summary>
class IEnemyBehavior
{
public:
	struct Context
	{
		KHEngine::Vector3& position;
		const KHEngine::Vector3& spawnPos;
		KHEngine::Object3d* object;
		Rail* movePath;
		float& pathProgress;
		float moveSpeed;
		float moveAmplitude;
		float activeTimer;
		bool& isDead;
		const KHEngine::Vector3& playerWorldPos;
		const KHEngine::Vector3& cameraPos;
		const KHEngine::Vector3& cameraForward;
		float gameSpeed;
		int formationIndex;
		const KHEngine::Vector3& formationOffset;
		bool justDamaged;
		bool justFired;
	};

	/// <summary>
	/// IEnemyBehaviorのデストラクタ。
	/// </summary>
	virtual ~IEnemyBehavior() = default;

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="ctx">ctx</param>
	virtual void Update(Context& ctx) = 0;

	/// <summary>
	/// クランプHeightすべきかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	virtual bool ShouldClampHeight() const { return true; }

	/// <summary>
	/// 行動パターン固有のアクティブ化距離を取得する（0以下なら既定の spawnDist_ を使用）
	/// カメラローカル曲線飛行（SF_*）は800m先の編隊が一斉集合しないよう近めの距離で起動する
	/// </summary>
	virtual float GetActivationDistance() const { return -1.0f; }

protected:
	/// <summary>
	/// LookAtプレイヤー処理を行う。
	/// </summary>
	/// <param name="object">object</param>
	/// <param name="pos">座標</param>
	/// <param name="target">target</param>
	static void LookAtPlayer(KHEngine::Object3d* object, const KHEngine::Vector3& pos, const KHEngine::Vector3& target);
};

class Enemy
{
public:
	/// <summary>
	/// Enemyのコンストラクタ。
	/// </summary>
	Enemy() = default;

	/// <summary>
	/// Enemyのデストラクタ。
	/// </summary>
	~Enemy();

	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	/// <param name="nodeData">nodeデータ</param>
	/// <param name="skyboxTexIndex">skyboxTexインデックス</param>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::LevelObjectData& nodeData, uint32_t skyboxTexIndex);

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="cameraPos">camera位置</param>
	/// <param name="cameraForward">camera前方ベクトル</param>
	/// <param name="player">プレイヤーインスタンス</param>
	/// <param name="enemyBullets">enemyBullets</param>
	/// <param name="gameSpeed">game速度</param>
	void Update(const KHEngine::Vector3& cameraPos, const KHEngine::Vector3& cameraForward, Player* player, std::list<std::unique_ptr<EnemyBullet>>& enemyBullets, float gameSpeed = 1.0f);

	/// <summary>
	/// 3DオブジェクトOnlyの更新を行う。
	/// </summary>
	void Update3DObjectOnly()
	{
		if (object_) object_->Update();
		if (colliderObject_) colliderObject_->Update();
	}

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	void Draw();

	/// <summary>
	/// Colliderの描画を行う。
	/// </summary>
	void DrawCollider(); // デバッグ描画用

	/// <summary>
	/// 衝突発生時のコールバック処理を行う。
	/// </summary>
	/// <param name="damage">ダメージ量</param>
	void OnCollision(float damage = 1.0f); // 弾が当たった時の処理

	/// <summary>
	/// Kill処理を行う。
	/// </summary>
	void Kill(); // 即座に倒す

	/// <summary>
	/// 移動パスを設定する。
	/// </summary>
	/// <param name="path">パス</param>
	void SetMovePath(std::unique_ptr<Rail> path);

	/// <summary>
	/// 生成進捗を設定する。
	/// </summary>
	/// <param name="progress">progress</param>
	void SetSpawnProgress(float progress) { spawnProgress_ = progress; }

	/// <summary>
	/// 生成Delayを設定する。
	/// </summary>
	/// <param name="delay">delay</param>
	void SetSpawnDelay(float delay) { spawnDelay_ = delay; }

	/// <summary>
	/// テクスチャパスを設定する。
	/// </summary>
	/// <param name="path">パス</param>
	void SetTexturePath(const std::string& path);

	// Getter / Setter
	const KHEngine::Vector3& GetPosition() const { return position_; }

	/// <summary>
	/// Visual位置を取得する。
	/// </summary>
	/// <returns>取得したVisual位置。</returns>
	KHEngine::Vector3 GetVisualPosition() const
	{
		return { position_.x + modelPosOffset_.x, position_.y + modelPosOffset_.y, position_.z + modelPosOffset_.z };
	}

	/// <summary>
	/// Collider中心を取得する。
	/// </summary>
	/// <returns>取得したCollider中心。</returns>
	KHEngine::Vector3 GetColliderCenter() const
	{
		return { position_.x + modelPosOffset_.x + collider_.center.x, position_.y + modelPosOffset_.y + collider_.center.y, position_.z + modelPosOffset_.z + collider_.center.z };
	}

	/// <summary>
	/// Colliderを取得する。
	/// </summary>
	/// <returns>取得したCollider。</returns>
	const KHEngine::LevelCollider& GetCollider() const { return collider_; }

	/// <summary>
	/// 死亡状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDead() const { return isDead_; }

	/// <summary>
	/// Dissolvingかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDissolving() const { return isDissolving_; }

	/// <summary>
	/// ReadyToEraseかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsReadyToErase() const { return isDead_ && !isDissolving_; }

	/// <summary>
	/// DeathRewardGivenかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDeathRewardGiven() const { return deathRewardGiven_; }

	/// <summary>
	/// MarkDeathRewardGiven処理を行う。
	/// </summary>
	void MarkDeathRewardGiven() { deathRewardGiven_ = true; }

	/// <summary>
	/// 有効状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsActive() const { return isActive_; }

	/// <summary>
	/// 移動パスを取得する。
	/// </summary>
	/// <returns>取得した移動パス。</returns>
	const Rail* GetMovePath() const { return movePath_.get(); }

	/// <summary>
	/// 生成進捗を取得する。
	/// </summary>
	/// <returns>取得した生成進捗。</returns>
	float GetSpawnProgress() const { return spawnProgress_; }

	/// <summary>
	/// レール進捗を設定する。
	/// </summary>
	/// <param name="progress">progress</param>
	void SetRailProgress(float progress) { railProgress_ = progress; }
	float GetRailProgress() const { return (railProgress_ >= 0.0f) ? railProgress_ : spawnProgress_; }

	/// <summary>
	/// 生成位置を取得する。
	/// </summary>
	/// <returns>取得した生成位置。</returns>
	const KHEngine::Vector3& GetSpawnPos() const { return spawnPos_; }

	/// <summary>
	/// 生成Distを取得する。
	/// </summary>
	/// <returns>取得した生成Dist。</returns>
	float GetSpawnDist() const { return spawnDist_; }

	/// <summary>
	/// 種別名前を取得する。
	/// </summary>
	/// <returns>取得した種別名前。</returns>
	const std::string& GetTypeName() const { return typeName_; }

	// 衝突判定用メソッド
	bool CheckCollision(const KHEngine::Sphere& bulletSphere) const;

	/// <summary>
	/// レイキャストの判定を行う。
	/// </summary>
	/// <param name="ray">ray</param>
	/// <param name="outDist">outDist</param>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool CheckRaycast(const KHEngine::Ray& ray, float* outDist) const;

	/// <summary>
	/// 所属艦隊ID・リーダー機設定・編隊内インデックスを適用する（リーダー機はサイズ・カラーを強調）
	/// </summary>
	void SetFormationInfo(int formationId, bool isLeader, int formationIndex = 0);

	/// <summary>
	/// 編隊内のローカル陣形オフセット（V字・横隊・円陣等）を設定する
	/// </summary>
	void SetFormationOffset(const KHEngine::Vector3& offset) { formationOffset_ = offset; }

	/// <summary>
	/// 所属艦隊IDを取得する（-1は単体）
	/// </summary>
	int GetFormationId() const { return formationId_; }

	/// <summary>
	/// リーダー機（メモリ確定ドロップ対象）かどうかを判定する
	/// </summary>
	bool IsFormationLeader() const { return isFormationLeader_; }

	/// <summary>
	/// プレイヤーの攻撃によって撃破されたかどうかを判定する（画面外逃亡による消滅と区別）
	/// </summary>
	bool WasDefeatedByPlayer() const { return wasDefeatedByPlayer_; }

private:
	std::unique_ptr<KHEngine::Object3d> object_;
	std::unique_ptr<KHEngine::Object3d> colliderObject_; // デバッグ描画用オブジェクト
	KHEngine::Object3dCommon* object3dCommon_ = nullptr; // 弾の発射用
	KHEngine::Vector3 spawnPos_; // 初期配置座標
	KHEngine::Vector3 position_;
	KHEngine::Vector3 velocity_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::LevelCollider collider_; // コライダー情報
	float hp_ = 3.0f;
	bool isDead_ = false;
	bool isDissolving_ = false;
	bool deathRewardGiven_ = false;
	float dissolveTimer_ = 0.0f;
	float dissolveDuration_ = 0.65f;
	std::string typeName_;

	// パス移動用
	std::unique_ptr<Rail> movePath_;
	float pathProgress_ = 0.0f;

	bool isActive_ = false;
	float spawnProgress_ = 0.0f;
	float railProgress_ = -1.0f;
	std::string texturePath_;
	bool isAutoAI_ = false;
	KHEngine::Vector3 aiOffset_ = { 0.0f, 0.0f, 0.0f };

	// 拡張AI用プロパティ（新規追加分）
	std::string behavior_ = "STRAIGHT"; // 行動パターン
	std::unique_ptr<IEnemyBehavior> behaviorStrategy_;
	float moveSpeed_ = 1.0f;            // 移動速度
	float moveAmplitude_ = 10.0f;       // 移動幅（往復の振幅）
	float shootInterval_ = 180.0f;      // 射撃間隔
	float spawnDist_ = 800.0f;          // 出現距離
	float spawnDelay_ = 0.0f;                // スポナーで生成された時の遅延（フレーム数）
	float activeTimer_ = 0.0f;               // アクティブになってからの経過時間
	bool isHomingBullet_ = false;       // 弾のホーミング有無
	float bulletSpeed_ = 2.0f;          // 弾速

	// 拡張AI用プロパティ（既存）
	KHEngine::Vector3 targetPos_;
	bool hasHeightLimit_ = false;
	float maxY_ = 1000.0f;
	float minY_ = -1000.0f;
	int formationId_ = -1;
	int formationIndex_ = 0;
	KHEngine::Vector3 formationOffset_ = { 0.0f, 0.0f, 0.0f };
	bool isFormationLeader_ = false;
	bool wasDefeatedByPlayer_ = false;
	float invincibilityTimer_ = 0.0f;
	float attackTimer_ = 0.0f;
	bool justDamaged_ = false;
	bool justFired_ = false;
	int pendingBurstShots_ = 0;
	float burstCooldown_ = 0.0f;
	int shotSequenceCount_ = 0;
	KHEngine::Vector3 dashVelocity_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	KHEngine::Vector3 rotation_ = { 0.0f, 3.14159265f, 0.0f };
	KHEngine::Vector3 modelPosOffset_ = { 0.0f, 0.0f, 0.0f };
};

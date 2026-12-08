#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>
#include <string>
#include "KHEngine/Scene/LevelLoader.h"
#include "KHEngine/Math/CollisionMath.h"

class Player;

enum class RingType
{
	kPowerUp,
	kHeal
};

class EnhanceRing
{
public:
	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	/// <param name="pos">座標</param>
	/// <param name="scale">スケール値</param>
	/// <param name="rotation">回転角</param>
	/// <param name="fileName">file名前</param>
	/// <param name="type">type</param>
	/// <param name="skyboxTexIndex">skyboxTexインデックス</param>
	/// <param name="colliderInfo">collider情報</param>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& pos, const KHEngine::Vector3& scale, const KHEngine::Vector3& rotation, const std::string& fileName, RingType type, uint32_t skyboxTexIndex, const KHEngine::LevelCollider& colliderInfo);

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	void Update();

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	void Draw();

	/// <summary>
	/// Colliderの描画を行う。
	/// </summary>
	void DrawCollider();

	/// <summary>
	/// Shrinkの開始を行う。
	/// </summary>
	/// <param name="player">プレイヤーインスタンス</param>
	void StartShrink(Player* player);

	/// <summary>
	/// 死亡状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDead() const { return isDead_; }

	// プレイヤーがくぐったかどうかを判定する (コライダーベースの判定)
	bool CheckCollision(Player* player);

	/// <summary>
	/// 種別を取得する。
	/// </summary>
	/// <returns>取得した種別。</returns>
	RingType GetType() const { return type_; }

	/// <summary>
	/// 位置を取得する。
	/// </summary>
	/// <returns>取得した位置。</returns>
	const KHEngine::Vector3& GetPosition() const { return position_; }

private:
	std::unique_ptr<KHEngine::Object3d> object_;      // ring_core（強化=赤 / 回復=緑）
	std::unique_ptr<KHEngine::Object3d> ring1Object_; // ring_1（共通=白、回転パーツ）
	std::unique_ptr<KHEngine::Object3d> colliderObject_;
	KHEngine::Vector3 position_;
	KHEngine::Vector3 rotation_;
	KHEngine::Vector3 baseScale_;
	RingType type_;
	KHEngine::LevelCollider collider_;

	float animTimer_ = 0.0f;
	float ring1RotZ_ = 0.0f;
	bool isDead_ = false;
	bool isShrinking_ = false;
	float shrinkScale_ = 1.0f;
	float radius_ = 1.0f;
	Player* targetPlayer_ = nullptr;
};

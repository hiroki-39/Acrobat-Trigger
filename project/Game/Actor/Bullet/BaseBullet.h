#pragma once
#include "KHEngine/Math/Vector3.h"

/// <summary>
/// 全ての弾・ミサイルアクターの共通基底クラス
/// </summary>
class BaseBullet
{
public:
	/// <summary>
	/// BaseBulletのデストラクタ。
	/// </summary>
	virtual ~BaseBullet() = default;

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="gameSpeed">game速度</param>
	virtual void Update(float gameSpeed = 1.0f) = 0;

	/// <summary>
	/// 3DオブジェクトOnlyの更新を行う。
	/// </summary>
	virtual void Update3DObjectOnly() = 0;

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	virtual void Draw() = 0;

	/// <summary>
	/// Colliderの描画を行う。
	/// </summary>
	virtual void DrawCollider() = 0;

	/// <summary>
	/// 衝突発生時のコールバック処理を行う。
	/// </summary>
	virtual void OnCollision() = 0;

	/// <summary>
	/// 死亡状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	virtual bool IsDead() const = 0;

	/// <summary>
	/// 位置を取得する。
	/// </summary>
	/// <returns>取得した位置。</returns>
	virtual const KHEngine::Vector3& GetPosition() const = 0;

	/// <summary>
	/// Previous位置を取得する。
	/// </summary>
	/// <returns>取得したPrevious位置。</returns>
	virtual const KHEngine::Vector3& GetPreviousPosition() const = 0;
};

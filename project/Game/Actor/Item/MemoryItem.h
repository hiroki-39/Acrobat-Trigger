#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "Game/Actor/Weapon/MemoryType.h"
#include <array>
#include <memory>

class Player;
class GamePlayVfxManager;

/// <summary>
/// 敵撃破時にドロップするメモリ（データチップ）オブジェクト
/// プレイヤーが接近するとマグネット吸引され、接触すると武器形態が変化する
/// </summary>
class MemoryItem
{
public:
	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	/// <param name="pos">座標</param>
	/// <param name="type">type</param>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& pos, MemoryType type = MemoryType::kCyberBit);

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="gameSpeed">game速度</param>
	/// <param name="player">プレイヤーインスタンス</param>
	/// <param name="vfxManager">vfxManager</param>
	void Update(float gameSpeed, Player* player, GamePlayVfxManager* vfxManager = nullptr);

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	void Draw();

	/// <summary>
	/// 死亡状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDead() const { return isDead_; }

	/// <summary>
	/// メモリ種別を取得する。
	/// </summary>
	/// <returns>取得したメモリ種別。</returns>
	MemoryType GetMemoryType() const { return memoryType_; }
	
	/// <summary>
	/// 位置を取得する。
	/// </summary>
	/// <returns>取得した位置。</returns>
	const KHEngine::Vector3& GetPosition() const { return position_; }

	// ボスドロップ等、遠距離から出現直後に自機へ吸い寄せるための即吸引モード
	void StartImmediateAttraction(float initialSpeed = 1.6f)
	{
		isAttracting_ = true;
		attractSpeed_ = initialSpeed;
	}

	// デバッグ・調整用グローバル設定アクセサ
	static float GetScaleMultiplier() { return sScaleMultiplier; }
	
	/// <summary>
	/// スケールMultiplierを設定する。
	/// </summary>
	/// <param name="multiplier">multiplier</param>
	static void SetScaleMultiplier(float multiplier) { sScaleMultiplier = multiplier; }
	
	/// <summary>
	/// Customビット色を取得する。
	/// </summary>
	/// <returns>取得したCustomビット色。</returns>
	static const KHEngine::Vector4& GetCustomBitColor() { return sCustomBitColor; }
	
	/// <summary>
	/// Customビット色を設定する。
	/// </summary>
	/// <param name="color">色（RGBA）</param>
	static void SetCustomBitColor(const KHEngine::Vector4& color) { sCustomBitColor = color; }

private:
	static float sScaleMultiplier;
	static KHEngine::Vector4 sCustomBitColor;
	static constexpr int kOrbitBitCount = 3;

	std::unique_ptr<KHEngine::Object3d> object_ = nullptr;      // memory_core（メモリ種類ごとの色）
	std::unique_ptr<KHEngine::Object3d> subObject_ = nullptr;   // memory_1（全メモリ共通色）
	std::array<std::unique_ptr<KHEngine::Object3d>, kOrbitBitCount> orbitBits_;
	KHEngine::Vector3 position_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 spawnStartPos_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 rotation_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 baseScale_ = { 0.065f, 0.065f, 0.065f }; // 視認性を高めた拡大スケール (約2.6倍)

	MemoryType memoryType_ = MemoryType::kCyberBit;
	KHEngine::Vector4 itemColor_ = { 1.0f, 0.65f, 0.12f, 1.0f }; // 地形（シアン/青）の補色となる高輝度エレクトリックオレンジ

	float animTimer_ = 0.0f;
	float spawnTimer_ = 0.0f;
	float spawnDuration_ = 0.45f; // 出現ポップアップ時間
	bool hasSpawnedBurst_ = false;
	float trailAccum_ = 0.0f;
	float ambientVoxelAccum_ = 0.0f;
	float lifeTimer_ = 600.0f; // 約10秒間滞留（回収されなければ自然消滅）
	bool isDead_ = false;

	// マグネット吸引処理
	bool isAttracting_ = false;
	float attractSpeed_ = 0.0f;
	const float magnetRadius_ = 35.0f; // マグネット吸引開始距離 (m)
	const float collectRadius_ = 2.5f;  // 回収完了接触距離 (m)
};

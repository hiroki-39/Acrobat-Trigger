#pragma once
#include "Game/Actor/Player/Player.h"

namespace KHEngine {
	class Object3d;
}

/// <summary>
/// プレイヤーと地形・障害物との衝突応答（正面激突 vs 平面擦りグラインド）を担当するヘルパークラス
/// </summary>
class PlayerTerrainResponder
{
public:
	enum class ContactKind
	{
		kNone,
		kScrape, // 床・天井・ビル側面などの平面擦り（跳ね返さず火花を散らしながら滑走）
		kCrash,  // 正面激突（しっかり押し戻し＋ノックバック＋即ダメージ）
	};

	struct Outcome
	{
		ContactKind kind = ContactKind::kNone;
		bool causedDamage = false;
		bool wingBroken = false; // この衝突・擦りで翼が新たに破損したか（破損時は大きく弾き返す）
		bool shouldSpawnSpark = false;
		KHEngine::Vector3 sparkPos{ 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 sparkNormal{ 0.0f, 1.0f, 0.0f };
	};

	/// <summary>
	/// 毎フレームの擦り蓄積タイマー更新（接触していないフレームは素早く減衰）
	/// </summary>
	static void UpdateScrapeState(Player& player, float gameSpeed);

	/// <summary>
	/// 地形・障害物との接触応答を実行する（正面激突と平面擦りを自動判別）
	/// </summary>
	static Outcome HandleCollision(
		Player& player,
		const KHEngine::Vector3& worldNormal,
		float penetrationDepth,
		KHEngine::Object3d* parentCamera,
		const KHEngine::Vector3* hitPoint,
		Player::PlayerPart hitPart,
		bool hitLeftWing = false,
		bool hitRightWing = false,
		const KHEngine::Vector3* leftWingHitPos = nullptr,
		const KHEngine::Vector3* rightWingHitPos = nullptr);
};

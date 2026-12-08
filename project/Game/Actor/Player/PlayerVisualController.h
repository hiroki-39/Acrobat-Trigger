#pragma once
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include <list>
#include <memory>

class Player;
class Enemy;
class ArmoredTrainBoss;
namespace KHEngine { class Object3d; }

/// <summary>
/// プレイヤーの照準（レティクル・エイムアシスト）および視覚演出（接地マーカー・バーニア・ロール残像）を担当するクラス
/// Player本体から照準制御と演出更新の責務を分離する
/// </summary>
class PlayerVisualController {
public:
    static void UpdateGroundMarker(Player& player);
    static void UpdateVerniers(Player& player, float gameSpeed);
    static void UpdateRollAfterImages(Player& player, float gameSpeed, KHEngine::Object3d* parentCamera);

    static void SetReticleColor(Player& player, const KHEngine::Vector4& color);
    static KHEngine::Vector3 GetReticleWorldPosition(const Player& player);
    static KHEngine::Vector3 GetFrontReticleWorldPosition(const Player& player);
    static void UpdateReticleAndAimAssist(Player& player,
                                          const std::list<std::unique_ptr<Enemy>>& enemies,
                                          ArmoredTrainBoss* boss,
                                          float gameSpeed);
};

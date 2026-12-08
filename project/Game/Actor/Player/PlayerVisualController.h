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
    /// <summary>
    /// GroundMarkerの更新を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    static void UpdateGroundMarker(Player& player);

    /// <summary>
    /// Verniersの更新を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="gameSpeed">game速度</param>
    static void UpdateVerniers(Player& player, float gameSpeed);

    /// <summary>
    /// ロール残像Imagesの更新を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="gameSpeed">game速度</param>
    /// <param name="parentCamera">parentカメラ</param>
    static void UpdateRollAfterImages(Player& player, float gameSpeed, KHEngine::Object3d* parentCamera);

    /// <summary>
    /// レティクル色を設定する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="color">色（RGBA）</param>
    static void SetReticleColor(Player& player, const KHEngine::Vector4& color);

    /// <summary>
    /// レティクルワールド位置を取得する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <returns>取得したレティクルワールド位置。</returns>
    static KHEngine::Vector3 GetReticleWorldPosition(const Player& player);

    /// <summary>
    /// 前方レティクルワールド位置を取得する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <returns>取得した前方レティクルワールド位置。</returns>
    static KHEngine::Vector3 GetFrontReticleWorldPosition(const Player& player);

    /// <summary>
    /// レティクルAndAimAssistの更新を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="enemies">enemies</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="gameSpeed">game速度</param>
    static void UpdateReticleAndAimAssist(Player& player,
                                          const std::list<std::unique_ptr<Enemy>>& enemies,
                                          ArmoredTrainBoss* boss,
                                          float gameSpeed);
};

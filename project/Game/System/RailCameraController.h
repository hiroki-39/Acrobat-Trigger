#pragma once
#include "KHEngine/Graphics/3d/Camera/Camera.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "Game/System/Rail.h"
#include <algorithm>
#include <cmath>

class RailCameraController {
public:
    /// <summary>
    /// RailCameraControllerのコンストラクタ。
    /// </summary>
    RailCameraController() = default;

    /// <summary>
    /// RailCameraControllerのデストラクタ。
    /// </summary>
    ~RailCameraController() = default;

    /// <summary>
    /// 初期化
    /// </summary>
    /// <param name="rails">追従する複数のレール</param>
    /// <param name="camera">描画用カメラ</param>
    /// <param name="parentObject">プレイヤー等の親となるオブジェクト</param>
    void Initialize(const std::vector<Rail*>& rails, KHEngine::Camera* camera, KHEngine::Object3d* parentObject);

    /// <summary>
    /// 更新処理
    /// </summary>
    /// <param name="gameSpeed">ゲームスピードの倍率</param>
    /// <param name="playerLocalPos">プレイヤーのローカルオフセット（パンやパララックス用）</param>
    void Update(float gameSpeed = 1.0f, const KHEngine::Vector3& playerLocalPos = {0.0f, 0.0f, 0.0f});

    /// <summary>
    /// レールの先頭にリセットする
    /// </summary>
    void Reset();

    /// <summary>
    /// レール参照を安全にクリアする（再ロード時の解放後アクセス防止）
    /// </summary>
    void ClearRails();

    /// <summary>
    /// 進行度を取得
    /// </summary>
    float GetProgress() const { return progress_; }

    /// <summary>
    /// 進行度を設定（ImGui操作用など）
    /// </summary>
    void SetProgress(float p) {
        progress_ = std::clamp(p, 0.0f, 1.0f);
        ApplyTransform({0.0f, 0.0f, 0.0f});
    }

    /// <summary>
    /// 現在レールインデックスを取得する。
    /// </summary>
    /// <returns>取得した現在レールインデックス。</returns>
    int GetCurrentRailIndex() const { return currentRailIndex_; }

    /// <summary>
    /// 現在レールインデックスを設定する。
    /// </summary>
    /// <param name="idx">インデックス</param>
    void SetCurrentRailIndex(int idx) { currentRailIndex_ = idx; }

    /// <summary>
    /// レール基準速度の設定（秒速m/s、ゲーム側で一括管理）
    /// </summary>
    void SetBaseSpeed(float speed) { baseSpeed_ = speed; }

    /// <summary>
    /// Base速度を取得する。
    /// </summary>
    /// <returns>取得したBase速度。</returns>
    float GetBaseSpeed() const { return baseSpeed_; }

    /// <summary>
    /// 速度倍率の設定（ブースト・ブレーキ等）
    /// </summary>
    void SetSpeedMultiplier(float mult) { speedMultiplier_ = mult; }

    /// <summary>
    /// 速度Multiplierを取得する。
    /// </summary>
    /// <returns>取得した速度Multiplier。</returns>
    float GetSpeedMultiplier() const { return speedMultiplier_; }

    /// <summary>
    /// カメラのローカルオフセット設定
    /// </summary>
    void SetCameraOffset(const KHEngine::Vector3& offset) { cameraOffset_ = offset; }

    /// <summary>
    /// カメラオフセットを取得する。
    /// </summary>
    /// <returns>取得したカメラオフセット。</returns>
    const KHEngine::Vector3& GetCameraOffset() const { return cameraOffset_; }

    /// <summary>
    /// カメラの自機追従率設定 (スターフォックス仕様では微小または0)
    /// </summary>
    void SetCameraFollowRate(float rateX, float rateY) { cameraFollowRateX_ = rateX; cameraFollowRateY_ = rateY; }

    /// <summary>
    /// カットシーン用シネマティックカメラの設定
    /// </summary>
    /// <param name="active">シネマティックカメラ有効フラグ</param>
    /// <param name="localPos">レールアンカーローカルでのカメラ位置</param>
    /// <param name="localLookAtTarget">レールアンカーローカルでの注視点（例: 自機のローカル位置）</param>
    /// <param name="blendWeight">0.0f(通常カメラ) 〜 1.0f(シネマティックカメラ)</param>
    void SetCinematicCamera(bool active, const KHEngine::Vector3& localPos, const KHEngine::Vector3& localLookAtTarget, float blendWeight = 1.0f) {
        isCinematicActive_ = active;
        cinematicLocalPos_ = localPos;
        cinematicLookAt_ = localLookAtTarget;
        cinematicBlend_ = blendWeight;
    }

    /// <summary>
    /// Cinematic有効状態かどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsCinematicActive() const { return isCinematicActive_; }

    /// <summary>
    /// Cinematicローカル位置を取得する。
    /// </summary>
    /// <returns>取得したCinematicローカル位置。</returns>
    const KHEngine::Vector3& GetCinematicLocalPos() const { return cinematicLocalPos_; }

    /// <summary>
    /// CinematicLookAtを取得する。
    /// </summary>
    /// <returns>取得したCinematicLookAt。</returns>
    const KHEngine::Vector3& GetCinematicLookAt() const { return cinematicLookAt_; }

    /// <summary>
    /// ImGuiデバッグUI
    /// </summary>
    void DrawImGui();

    /// <summary>
    /// ImGuiContentの描画を行う。
    /// </summary>
    void DrawImGuiContent();

private:
    /// <summary>
    /// 座標変換の適用を行う。
    /// </summary>
    /// <param name="playerLocalPos">playerローカル位置</param>
    void ApplyTransform(const KHEngine::Vector3& playerLocalPos);

private:
    std::vector<Rail*> rails_;
    int currentRailIndex_ = 0;
    KHEngine::Camera* camera_ = nullptr;
    KHEngine::Object3d* parentObject_ = nullptr;

    float progress_ = 0.0f;
    float baseSpeed_ = 50.0f;          // レール進行速度（秒速50m）
    float speedMultiplier_ = 1.0f;     // ブースト等による速度倍率
    KHEngine::Vector3 cameraOffset_ = { 0.0f, 2.5f, -8.0f }; // カメラオフセット
    KHEngine::Vector3 currentCameraLocalPos_ = { 0.0f, 2.5f, -8.0f }; // スムーズ補間用カメラローカル位置
    float cameraFollowRateX_ = 0.70f;  // 自機の移動に伴うカメラ横追従（自機を画面内に収めつつ大きくスライド）
    float cameraFollowRateY_ = 0.68f;  // 自機の移動に伴うカメラ縦追従（上限引き上げ時の見切れを防止）

    // シネマティック演出用
    bool isCinematicActive_ = false;
    KHEngine::Vector3 cinematicLocalPos_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 cinematicLookAt_ = { 0.0f, 0.0f, 0.0f };
    float cinematicBlend_ = 0.0f;
};

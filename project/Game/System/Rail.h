#pragma once
#include "KHEngine/Scene/LevelLoader.h"
#include "KHEngine/Math/Vector3.h"
#include <vector>

class Rail {
public:
    /// <summary>
    /// Railのコンストラクタ。
    /// </summary>
    Rail();

    /// <summary>
    /// Railのデストラクタ。
    /// </summary>
    ~Rail();

    /// <summary>
    /// レールの制御点を初期化する
    /// </summary>
    void Initialize(const std::vector<KHEngine::LevelCurvePoint>& points);

    /// <summary>
    /// 進行度(t) における3D座標を取得する
    /// </summary>
    /// <param name="t">進行度 (0.0f = 始点, 1.0f = 終点)</param>
    KHEngine::Vector3 GetPosition(float t) const;

    /// <summary>
    /// 進行度(t) における進行方向(接線ベクトル)を取得する
    /// </summary>
    KHEngine::Vector3 GetForward(float t) const;

    /// <summary>
    /// 進行度(t) におけるロール角（Tilt）を取得する
    /// </summary>
    float GetTilt(float t) const;

    /// <summary>
    /// 進行度(t) における速度（Speed）を取得する
    /// </summary>
    float GetSpeed(float t) const;

    /// <summary>
    /// ゲーム側で一括設定する基準速度を設定する
    /// </summary>
    void SetCustomSpeed(float speed) { customSpeed_ = speed; }

    /// <summary>
    /// Custom速度を取得する。
    /// </summary>
    /// <returns>取得したCustom速度。</returns>
    float GetCustomSpeed() const { return customSpeed_; }

    /// <summary>
    /// UseCustom速度を設定する。
    /// </summary>
    /// <param name="use">use</param>
    void SetUseCustomSpeed(bool use) { useCustomSpeed_ = use; }

    /// <summary>
    /// UsingCustom速度かどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsUsingCustomSpeed() const { return useCustomSpeed_; }

    /// <summary>
    /// 進行度(t) におけるイベント名を取得する
    /// </summary>
    std::string GetEvent(float t) const;

    /// <summary>
    /// レールの総長を取得する（近似値）
    /// </summary>
    float GetTotalLength() const { return totalLength_; }

    /// <summary>
    /// 制御点がセットされているか
    /// </summary>
    bool IsValid() const { return points_.size() >= 2; }

    /// <summary>
    /// 指定ワールド座標に最も近いレール進行度(0.0f〜1.0f)を取得する
    /// </summary>
    float GetClosestProgress(const KHEngine::Vector3& worldPos, int sampleCount = 100) const;

    // 狭窄区間（トンネル・建物隙間）の設定
    struct NarrowZone {
        float startT;
        float endT;
        float limitX = 10.0f;
        float limitYMin = -3.0f;
        float limitYMax = 8.0f;
    };

    /// <summary>
    /// NarrowZoneの追加を行う。
    /// </summary>
    /// <param name="startT">startT</param>
    /// <param name="endT">endT</param>
    /// <param name="limitX">limitX</param>
    /// <param name="limitYMin">limitY最小</param>
    /// <param name="limitYMax">limitY最大</param>
    void AddNarrowZone(float startT, float endT, float limitX = 10.0f, float limitYMin = -3.0f, float limitYMax = 8.0f);

    /// <summary>
    /// 移動Limitsを取得する。
    /// </summary>
    /// <param name="t">補間係数（0.0〜1.0）</param>
    /// <param name="outLimitX">outLimitX</param>
    /// <param name="outLimitYMin">outLimitY最小</param>
    /// <param name="outLimitYMax">outLimitY最大</param>
    void GetMoveLimits(float t, float& outLimitX, float& outLimitYMin, float& outLimitYMax) const;

    /// <summary>
    /// デフォルト移動Limitsを設定する。
    /// </summary>
    /// <param name="limitX">limitX</param>
    /// <param name="limitYMin">limitY最小</param>
    /// <param name="limitYMax">limitY最大</param>
    void SetDefaultMoveLimits(float limitX, float limitYMin, float limitYMax) {
        defaultLimitX_ = limitX;
        defaultLimitYMin_ = limitYMin;
        defaultLimitYMax_ = limitYMax;
    }

    /// <summary>
    /// NarrowZonesを取得する。
    /// </summary>
    /// <returns>取得したNarrowZones。</returns>
    const std::vector<NarrowZone>& GetNarrowZones() const { return narrowZones_; }

    /// <summary>
    /// NarrowZonesのクリアを行う。
    /// </summary>
    void ClearNarrowZones() { narrowZones_.clear(); }

    // 弧長サンプリングによる距離ベースパラメータ化
    struct ArcLengthSample {
        float rawT = 0.0f;
        float distance = 0.0f;
    };

    /// <summary>
    /// TFrom距離計算を取得する。
    /// </summary>
    /// <param name="distance">distance</param>
    /// <returns>取得したTFrom距離計算。</returns>
    float GetTFromDistance(float distance) const;

private:
    std::vector<KHEngine::LevelCurvePoint> points_;
    std::vector<NarrowZone> narrowZones_;
    std::vector<ArcLengthSample> arcLengthSamples_;
    float totalLength_ = 0.0f;
    float customSpeed_ = 50.0f;
    bool useCustomSpeed_ = true;

    // デフォルト移動制限（幅±35m, 下限-4m, 上限+20m）
    float defaultLimitX_ = 35.0f;
    float defaultLimitYMin_ = -4.0f;
    float defaultLimitYMax_ = 20.0f;

    // 区間と区間内進行度を計算する補助関数
    void GetSegment(float rawT, int& outIndex, float& outLocalT) const;

    /// <summary>
    /// EvaluateRaw位置処理を行う。
    /// </summary>
    /// <param name="rawT">rawT</param>
    /// <returns>処理結果の戻り値。</returns>
    KHEngine::Vector3 EvaluateRawPosition(float rawT) const;

    /// <summary>
    /// EvaluateRaw前方ベクトル処理を行う。
    /// </summary>
    /// <param name="rawT">rawT</param>
    /// <returns>処理結果の戻り値。</returns>
    KHEngine::Vector3 EvaluateRawForward(float rawT) const;
};

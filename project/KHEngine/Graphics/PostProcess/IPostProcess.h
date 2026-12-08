#pragma once
#include <string>
#include "externals/nlohmann/json.hpp"

namespace KHEngine {


// 今後増えるエフェクト用パラメータをすべて詰め込む定数バッファ構造体
struct PostProcessData {
	int enableGrayscale;
	int enableSepia;
	float sepiaStrength;
	int enableVignette;

	float vignetteIntensity;
	float vignettePower;
	int enableSmoothing;
	float smoothingKernelSize;

	int enableGaussian;
	float gaussianSigma;
	int enableOutline;
	float outlineThreshold;

	int enableRadialBlur;
	float radialBlurCenterX;
	float radialBlurCenterY;
	float radialBlurIntensity;

	int enableDissolve;
	float dissolveThreshold;
	float dissolveEdgeWidth;
	float padding1;

	float dissolveEdgeColor[3];
	int enableRandom;

	float randomTime;
	float glitchStrength;
	float noiseStrength;
	float damagePulse;      // 被弾瞬間パルス (1.0 -> 0.0)

	float lowHpIntensity;   // HP減少・危機時の外周赤脈動強度 (0.0 ~ 1.0)
	float padding2[3];
};

class IPostProcess {
public:
  /// <summary>
  /// IPostProcessのコンストラクタ。
  /// </summary>
  /// <param name="name">名前</param>
  explicit IPostProcess(std::string name = "None") : name_(std::move(name)) {}

  /// <summary>
  /// IPostProcessのデストラクタ。
  /// </summary>
  virtual ~IPostProcess() = default;

  /// <summary>
  /// 初期化処理を行う。
  /// </summary>
  virtual void Initialize() = 0;

  /// <summary>
  /// デバッグ用ImGuiウィンドウを描画する。
  /// </summary>
  virtual void DrawImGui() = 0;

  /// <summary>
  /// Toデータの適用を行う。
  /// </summary>
  /// <param name="data">data</param>
  virtual void ApplyToData(PostProcessData& data) const = 0;
  virtual void SaveToJson(nlohmann::json& effectJson) const { (void)effectJson; }
  virtual void LoadFromJson(const nlohmann::json& effectJson) { (void)effectJson; }

  /// <summary>
  /// 有効状態かどうかを判定する。
  /// </summary>
  /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
  bool IsActive() const { return isActive_; }

  /// <summary>
  /// 有効状態を設定する。
  /// </summary>
  /// <param name="active">アクティブフラグ</param>
  void SetActive(bool active) { isActive_ = active; }

  /// <summary>
  /// 名前を取得する。
  /// </summary>
  /// <returns>取得した名前。</returns>
  const std::string& GetName() const { return name_; }

private:
  bool isActive_ = false;
  std::string name_ = "None";
};

} // namespace KHEngine

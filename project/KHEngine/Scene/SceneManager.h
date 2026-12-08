#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <functional>
#include "KHEngine/Core/Framework/BaseScene.h"
#include "KHEngine/Scene/AbstractSceneFactory.h"
#include "KHEngine/Math/Vector4.h"

#include "KHEngine/Graphics/Transition/TransitionRenderer.h"

namespace KHEngine {


class Sprite;
class SceneManager;

/// <summary>
/// シーン遷移（トランジション）の各フェーズを表すState基底クラス
/// </summary>
class ITransitionState
{
public:
	/// <summary>
	/// ITransitionStateのデストラクタ。
	/// </summary>
	virtual ~ITransitionState() = default;

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="mgr">mgr</param>
	/// <param name="dt">フレーム経過時間（秒）</param>
	virtual void Update(SceneManager& mgr, float dt) = 0;

	/// <summary>
	/// 状態インデックスを取得する。
	/// </summary>
	/// <returns>取得した状態インデックス。</returns>
	virtual int GetStateIndex() const = 0;

	/// <summary>
	/// Transitioningかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	virtual bool IsTransitioning() const { return true; }

	/// <summary>
	/// オープニングかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	virtual bool IsOpening() const { return false; }

	/// <summary>
	/// HoldFullBlackすべきかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	virtual bool ShouldHoldFullBlack() const { return false; }
};

class SceneManager
{
public:
	enum class TransitionState
	{
		kNone,            // 通常時
		kFadeOut,         // 暗転中（旧シーン稼働中 -> 左右から中央へ閉じる）
		kFadeOutHold,     // 暗転完了・完全黒描画確定待ち（真っ黒を画面にPresent）
		kLoading,         // 暗転中ロード実行（旧シーン破棄＆新シーン初期化）
		kFadeInWait,      // ロード直後のタメ（先行更新と黒画面保持）
		kFadeIn           // 明転中（新シーン稼働中 -> 中央から左右端へ開く）
	};

	/// <summary>
	/// SceneManagerのコンストラクタ。
	/// </summary>
	SceneManager();

	/// <summary>
	/// SceneManagerのデストラクタ。
	/// </summary>
	~SceneManager();

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	void Update();

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	void Draw();

	/// <summary>
	/// UI要素の描画処理を行う。
	/// </summary>
	void DrawUI();

	/// <summary>
	/// 遷移の描画を行う。
	/// </summary>
	void DrawTransition();

	/// <summary>
	/// シーン変更（トランジション付き）
	/// </summary>
	/// <param name="sceneName">遷移先のシーン名</param>
	/// <param name="fadeDuration">フェードアウト/インにかける時間（秒）</param>
	/// <param name="fadeColor">フェード色（デフォルト: 仮想空間ディープティール）</param>
	void ChangeScene(const std::string& sceneName, float fadeDuration = 0.5f, const Vector4& fadeColor = { 0.012f, 0.045f, 0.080f, 1.0f }, TransitionType type = TransitionType::kHexagon);

	/// <summary>
	/// 遷移中かどうか
	/// </summary>
	bool IsTransitioning() const { return state_ && state_->IsTransitioning(); }

	/// <summary>
	/// 遷移状態を取得する。
	/// </summary>
	/// <returns>取得した遷移状態。</returns>
	TransitionState GetTransitionState() const {
		return state_ ? static_cast<TransitionState>(state_->GetStateIndex()) : TransitionState::kNone;
	}

	/// <summary>
	/// 遷移進捗を取得する。
	/// </summary>
	/// <returns>取得した遷移進捗。</returns>
	float GetTransitionProgress() const { return transitionProgress_; }

	/// <summary>
	/// シーンFactoryを設定する。
	/// </summary>
	/// <param name="factory">factory</param>
	void SetSceneFactory(AbstractSceneFactory* factory) { sceneFactory_ = factory; }

	/// <summary>
	/// 現在シーン名前を取得する。
	/// </summary>
	/// <returns>取得した現在シーン名前。</returns>
	const std::string& GetCurrentSceneName() const { return currentSceneName_; }

	// トランジション調整用
	TransitionType GetTransitionType() const { return transitionType_; }

	/// <summary>
	/// 遷移種別を設定する。
	/// </summary>
	/// <param name="type">type</param>
	void SetTransitionType(TransitionType type) { transitionType_ = type; }

	/// <summary>
	/// Fade継続時間を取得する。
	/// </summary>
	/// <returns>取得したFade継続時間。</returns>
	float GetFadeDuration() const { return fadeDuration_; }

	/// <summary>
	/// Fade継続時間を設定する。
	/// </summary>
	/// <param name="duration">duration</param>
	void SetFadeDuration(float duration) { fadeDuration_ = duration; }

	/// <summary>
	/// EdgeSoftnessを取得する。
	/// </summary>
	/// <returns>取得したEdgeSoftness。</returns>
	float GetEdgeSoftness() const { return edgeSoftness_; }

	/// <summary>
	/// EdgeSoftnessを設定する。
	/// </summary>
	/// <param name="s">s</param>
	void SetEdgeSoftness(float s) { edgeSoftness_ = s; }

	/// <summary>
	/// Fade色を取得する。
	/// </summary>
	/// <returns>取得したFade色。</returns>
	Vector4 GetFadeColor() const { return fadeColor_; }

	/// <summary>
	/// Fade色を設定する。
	/// </summary>
	/// <param name="c">c</param>
	void SetFadeColor(const Vector4& c) { fadeColor_ = c; }

	/// <summary>
	/// Edge色を取得する。
	/// </summary>
	/// <returns>取得したEdge色。</returns>
	Vector4 GetEdgeColor() const { return edgeColor_; }

	/// <summary>
	/// Edge色を設定する。
	/// </summary>
	/// <param name="c">c</param>
	void SetEdgeColor(const Vector4& c) { edgeColor_ = c; }

	// Hexagon用パラメータアクセサ
	const Vector2& GetHexOrigin() const { return hexOrigin_; }

	/// <summary>
	/// HexOriginを設定する。
	/// </summary>
	/// <param name="o">o</param>
	void SetHexOrigin(const Vector2& o) { hexOrigin_ = o; }

	/// <summary>
	/// HexTileスケールを取得する。
	/// </summary>
	/// <returns>取得したHexTileスケール。</returns>
	float GetHexTileScale() const { return hexTileScale_; }

	/// <summary>
	/// HexTileスケールを設定する。
	/// </summary>
	/// <param name="s">s</param>
	void SetHexTileScale(float s) { hexTileScale_ = s; }

	/// <summary>
	/// HexBorderWidthを取得する。
	/// </summary>
	/// <returns>取得したHexBorderWidth。</returns>
	float GetHexBorderWidth() const { return hexBorderWidth_; }

	/// <summary>
	/// HexBorderWidthを設定する。
	/// </summary>
	/// <param name="w">w</param>
	void SetHexBorderWidth(float w) { hexBorderWidth_ = w; }

	/// <summary>
	/// HexGlitchIntensityを取得する。
	/// </summary>
	/// <returns>取得したHexGlitchIntensity。</returns>
	float GetHexGlitchIntensity() const { return hexGlitchIntensity_; }

	/// <summary>
	/// HexGlitchIntensityを設定する。
	/// </summary>
	/// <param name="g">g</param>
	void SetHexGlitchIntensity(float g) { hexGlitchIntensity_ = g; }

	// ImGui用共通UI
	void DrawSceneSelectorUI();

	/// <summary>
	/// 遷移設定UIの描画を行う。
	/// </summary>
	void DrawTransitionSettingsUI();

private:
	class NoneTransitionState;
	class FadeOutTransitionState;
	class FadeOutHoldTransitionState;
	class LoadingTransitionState;
	class FadeInWaitTransitionState;
	class FadeInTransitionState;

	/// <summary>
	/// 遷移の初期化を行う。
	/// </summary>
	void InitTransition();

	/// <summary>
	/// 遷移状態の変更を行う。
	/// </summary>
	/// <param name="nextState">next状態</param>
	void ChangeTransitionState(std::unique_ptr<ITransitionState> nextState);

	/// <summary>
	/// 現在シーンの更新を行う。
	/// </summary>
	void UpdateCurrentScene();

	/// <summary>
	/// Performシーン読み込み処理を行う。
	/// </summary>
	void PerformSceneLoad();

	/// <summary>
	/// 遷移パラメータ残像完了のリセットを行う。
	/// </summary>
	void ResetTransitionParamsAfterComplete();

private:
	std::unique_ptr<BaseScene> nextScene_ = nullptr;
	std::unique_ptr<BaseScene> scene_ = nullptr;
	AbstractSceneFactory* sceneFactory_ = nullptr;

	std::string currentSceneName_ = "TITLE";

	// トランジション管理 (StatePattern)
	TransitionType defaultTransitionType_ = TransitionType::kHexagon;
	TransitionType transitionType_ = TransitionType::kHexagon; // デフォルト: ヘキサゴン
	std::unique_ptr<ITransitionState> state_;
	std::string nextSceneName_;
	float fadeDuration_ = 0.9f; // Hexagonのデフォルト仕様 (片道0.9秒、往復トータル1.8秒)
	float fadeTimer_ = 0.0f;
	float transitionProgress_ = 0.0f;
	float edgeSoftness_ = 0.06f;
	int holdFrames_ = 0;

	// 四角形グリッド用カラー
	Vector4 squareFadeColor_ = { 0.012f, 0.045f, 0.080f, 1.0f }; // 仮想空間ディープサイバーティール
	Vector4 squareEdgeColor_ = { 0.20f, 1.0f, 0.88f, 0.95f };    // ネオンエメラルド/シアン境界発光

	// ヘキサゴン用パラメータ (仮想空間サイバー世界観カラー)
	Vector4 hexFadeColor_ = { 0.010f, 0.040f, 0.075f, 1.0f };   // 仮想空間ディープサイバーティール/ネイビー
	Vector4 hexGlowColor_ = { 0.15f, 1.0f, 0.88f, 1.0f };        // 鮮やかなエメラルドグリーン / ネオンシアン発光
	Vector2 hexOrigin_ = { 0.5f, 0.5f };                          // 波紋の起点 (画面中央)
	float hexTileScale_ = 14.0f;                                  // 六角形タイルの密度・サイズ (14.0: 迫力ある大ぶりサイズ)
	float hexBorderWidth_ = 0.08f;                                // 六角形輪郭線の太さ
	float hexGlitchIntensity_ = 0.25f;                            // ピーク時の明滅・乱数幅

	Vector4 fadeColor_ = hexFadeColor_;
	Vector4 edgeColor_ = hexGlowColor_;

	std::unique_ptr<TransitionRenderer> transitionRenderer_ = nullptr;
	uint32_t ruleTextureIndex_ = UINT32_MAX;
};


} // namespace KHEngine

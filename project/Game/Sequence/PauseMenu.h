#pragma once
#include <array>

struct ImDrawList;
struct ImFont;
struct ImVec2;

namespace KHEngine { class SceneManager; }

/// <summary>
/// ゲーム中のポーズメニューの入力・アニメーション・UI描画を担当するクラス
/// 左側の斜めカットサイドバーがイージングでスライドインし、
/// 選択決定した項目の詳細（操作説明・設定・タイトル復帰確認）を右側パネルへ展開する
/// </summary>
class PauseMenu
{
public:
	/// <summary>
	/// 左サイドバーのメインメニュー項目
	/// </summary>
	enum class Option
	{
		kResume = 0,   // 戻る
		kControls = 1, // 操作説明
		kSettings = 2, // 設定
		kTitle = 3,    // タイトルへ
		kCount
	};

	/// <summary>
	/// 右側に展開する詳細パネルの種別
	/// </summary>
	enum class SubPanel
	{
		kNone = 0,
		kControls,
		kSettings,
		kTitleConfirm
	};

	/// <summary>
	/// ポーズメニュー用テキストを UITextManager（ポーズメニューフォルダ）へ初期登録する
	/// </summary>
	void RegisterDefaultTexts();

	/// <summary>
	/// ポーズの開閉を切り替え（右パネル表示中のESC/STARTはまず右パネルを閉じる）
	/// </summary>
	void Toggle();

	/// <summary>
	/// ポーズメニューの入力・イージングアニメーション更新
	/// </summary>
	/// <param name="dt">経過時間（秒）</param>
	/// <param name="sceneManager">シーン遷移用マネージャ</param>
	void Update(float dt, KHEngine::SceneManager* sceneManager);

	/// <summary>
	/// ポーズメニューUIの描画
	/// </summary>
	void DrawUI();

	/// <summary>
	/// 一時停止状態（スライドアウト演出中を含む）かどうかを判定する
	/// </summary>
	bool IsPaused() const { return animState_ != AnimState::kClosed; }

	/// <summary>
	/// 一時停止状態を強制設定する（シーンリセット等用）
	/// </summary>
	void SetPaused(bool paused);

private:
	enum class AnimState
	{
		kClosed = 0,
		kOpening,
		kOpen,
		kClosing
	};

	enum class SettingsRow
	{
		kMasterVolume = 0,
		kBgmVolume = 1,
		kSeVolume = 2,
		kCount
	};

	/// <summary>
	/// ポーズを閉じるスライドアウト演出を開始する
	/// </summary>
	void BeginClose(bool playCancelSe);

	/// <summary>
	/// 右側詳細パネルを閉じて左メニューへフォーカスを戻す
	/// </summary>
	void CloseSubPanel();

	/// <summary>
	/// 左サイドバーの入力処理
	/// </summary>
	void UpdateMainMenuInput(bool up, bool down, bool decide, bool cancel);

	/// <summary>
	/// 右側「設定」パネルの入力処理
	/// </summary>
	void UpdateSettingsInput(bool up, bool down, bool left, bool right, bool decide, bool cancel);

	/// <summary>
	/// 右側「タイトルへ」確認パネルの入力処理
	/// </summary>
	void UpdateTitleConfirmInput(bool up, bool down, bool left, bool right, bool decide, bool cancel, KHEngine::SceneManager* sceneManager);

	/// <summary>
	/// 左側斜めカットサイドバーの描画
	/// </summary>
	void DrawLeftSidebar(ImDrawList* drawList, const ImVec2& viewPos, float screenW, float screenH, float scale, float slideT, ImFont* jpFont, ImFont* jpLargeFont, ImFont* enFont) const;

	/// <summary>
	/// 右側詳細パネルの描画（操作説明 / 設定 / タイトル復帰確認）
	/// </summary>
	void DrawRightSubPanel(ImDrawList* drawList, const ImVec2& viewPos, float screenW, float screenH, float scale, float subSlideT, ImFont* jpFont, ImFont* jpLargeFont, ImFont* enFont) const;

	void DrawControlsContent(ImDrawList* drawList, const ImVec2& panelMin, const ImVec2& panelMax, float scale, ImFont* jpFont, ImFont* enFont) const;
	void DrawSettingsContent(ImDrawList* drawList, const ImVec2& panelMin, const ImVec2& panelMax, float scale, ImFont* jpFont, ImFont* enFont) const;
	void DrawTitleConfirmContent(ImDrawList* drawList, const ImVec2& panelMin, const ImVec2& panelMax, float scale, ImFont* jpFont, ImFont* enFont) const;

	AnimState animState_ = AnimState::kClosed;
	Option selectedOption_ = Option::kResume;
	SubPanel activeSubPanel_ = SubPanel::kNone;
	SubPanel displaySubPanel_ = SubPanel::kNone;

	SettingsRow selectedSettingsRow_ = SettingsRow::kMasterVolume;
	bool confirmTitleYes_ = false; // 誤操作防止のためデフォルトは「いいえ」

	float openProgress_ = 0.0f;    // 左サイドバーのスライド進捗 (0.0 -> 1.0)
	float subPanelProgress_ = 0.0f; // 右詳細パネルのスライド進捗 (0.0 -> 1.0)
	float pulseTimer_ = 0.0f;      // 選択中アクセントの微細パルス用
	std::array<float, static_cast<size_t>(Option::kCount)> itemScale_{ { 1.0f, 1.0f, 1.0f, 1.0f } };

	// 左スティックのエッジ検出用
	bool prevStickUp_ = false;
	bool prevStickDown_ = false;
	bool prevStickLeft_ = false;
	bool prevStickRight_ = false;
};

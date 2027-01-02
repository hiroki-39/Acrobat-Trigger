#pragma once
#include <array>

struct ImDrawList;
struct ImVec2;
struct ImFont;

/// <summary>
/// タイトル画面の中央縦並びメニュー（ゲームスタート / チュートリアル / 設定 / クレジット / 戻る）と
/// 各サブ画面のがわ（オーバーレイ枠）を管理・描画するUIクラス
/// </summary>
class TitleMenuUI
{
public:
	enum class Action
	{
		kNone,
		kStartGame, // 「ゲームスタート」が決定された
	};

	enum class State
	{
		kPressStart, // 初期状態（タイトル＋StartPrompt表示中）
		kMainMenu,   // 中央縦並び5項目メニュー表示中（タイトル文字は残す）
		kSubPanel,   // チュートリアル / 設定 / クレジット のがわ表示中
	};

	enum class SubPanel
	{
		kNone,
		kTutorial,
		kSettings,
		kCredits,
	};

	/// <summary>
	/// 状態を初期化する（kPressStart へリセット）
	/// </summary>
	void Initialize();

	/// <summary>
	/// UIテキストエディターで調整できるよう、タイトルメニュー用テキストを UITextManager へ登録する
	/// </summary>
	static void RegisterDefaultTexts();

	/// <summary>
	/// 入力処理とアニメーション更新を行う
	/// </summary>
	/// <param name="dt">デルタタイム（秒）</param>
	/// <param name="allowInput">入力を受け付けるか（イントロ中・出撃中・エディタ一時停止中は false）</param>
	/// <returns>ゲーム開始が選択された場合は Action::kStartGame</returns>
	Action Update(float dt, bool allowInput);

	/// <summary>
	/// 中央メニューおよび各サブ画面のがわを描画する
	/// </summary>
	void Draw() const;

	/// <summary>
	/// 現在「PRESS START」待機状態か（TitleScene側のStartPrompt表示制御用）
	/// </summary>
	bool IsPressStartState() const { return state_ == State::kPressStart; }

	/// <summary>
	/// 現在メニューまたはサブ画面を開いているか
	/// </summary>
	bool IsMenuActive() const { return state_ != State::kPressStart || menuAnimProgress_ > 0.001f; }

private:
	static constexpr int kMenuItemCount = 5;

	void UpdateInput();
	void DrawMainMenu(ImDrawList* drawList, const ImVec2& viewPos, float screenW, float screenH, float scale, float openT, ImFont* jpFont, ImFont* jpLargeFont) const;
	void DrawSubPanel(ImDrawList* drawList, const ImVec2& viewPos, float screenW, float screenH, float scale, float subT, ImFont* jpFont, ImFont* jpLargeFont) const;

	State state_ = State::kPressStart;
	SubPanel activeSubPanel_ = SubPanel::kNone;
	SubPanel displaySubPanel_ = SubPanel::kNone;

	int selectedIndex_ = 0; // 0:ゲームスタート, 1:チュートリアル, 2:設定, 3:クレジット, 4:戻る
	float menuAnimProgress_ = 0.0f;
	float subAnimProgress_ = 0.0f;
	float pulseTimer_ = 0.0f;
	std::array<float, kMenuItemCount> itemScales_{ 1.18f, 1.0f, 1.0f, 1.0f, 1.0f };

	// スティック入力のエッジ検出用
	bool prevStickUp_ = false;
	bool prevStickDown_ = false;
	bool isStartingGame_ = false;
};

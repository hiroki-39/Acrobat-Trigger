#pragma once

namespace KHEngine { class SceneManager; }

/// <summary>
/// ゲーム中のポーズメニューの入力・状態管理・UI描画を担当するクラス
/// </summary>
class PauseMenu
{
public:
	enum class Option
	{
		kResume = 0,
		kRetry = 1,
		kTitle = 2
	};

	/// <summary>
	/// ポーズの開閉を切り替え
	/// </summary>
	void Toggle();

	/// <summary>
	/// ポーズメニューの入力更新
	/// </summary>
	void Update(KHEngine::SceneManager* sceneManager);

	/// <summary>
	/// ポーズメニューUIの描画
	/// </summary>
	void DrawUI();

	/// <summary>
	/// 一時停止状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsPaused() const { return isPaused_; }

	/// <summary>
	/// 一時停止状態を設定する。
	/// </summary>
	/// <param name="paused">paused</param>
	void SetPaused(bool paused) { isPaused_ = paused; }

private:
	bool isPaused_ = false;
	Option selectedOption_ = Option::kResume;
};

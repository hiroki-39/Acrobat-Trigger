#pragma once
#include <Windows.h>
#include <cstdint>

#ifdef USE_IMGUI

#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_win32.h"

/// <summary>
/// ImGuiImplWin32WndProcHandler処理を行う。
/// </summary>
/// <param name="hWnd">hWnd</param>
/// <param name="msg">msg</param>
/// <param name="wParam">wパラメータ</param>
/// <param name="lParam">lパラメータ</param>
/// <returns>処理結果の戻り値。</returns>
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

#endif // USE_IMGUI

namespace KHEngine {



class WinApp
{
public:

	/// <summary>
	/// Procのウィンドウを行う。
	/// </summary>
	/// <param name="hand">hand</param>
	/// <param name="msg">msg</param>
	/// <param name="wparam">wparam</param>
	/// <param name="lparm">lparm</param>
	/// <returns>処理結果の戻り値。</returns>
	static LRESULT CALLBACK WindowProc(HWND hand, UINT msg, WPARAM wparam, LPARAM lparm);

	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize();

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	///	終了処理
	/// </summary>
	void Finalize();

	//メッセージの処理
	bool ProcessMessage();

	//getter
	HWND GetHwnd() { return hwnd_; }

	/// <summary>
	/// Hシングルトンインスタンスを取得する。
	/// </summary>
	/// <returns>取得したHシングルトンインスタンス。</returns>
	HINSTANCE GetHInstance() const { return wc_.hInstance; }

	// 現在のクライアント領域サイズを取得
	uint32_t GetClientWidth() const;

	/// <summary>
	/// ClientHeightを取得する。
	/// </summary>
	/// <returns>取得したClientHeight。</returns>
	uint32_t GetClientHeight() const;

	// フルスクリーン切り替え
	void ToggleFullscreen();

	/// <summary>
	/// Fullscreenかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsFullscreen() const { return isFullscreen_; }

public://定数

	//クライアント領域のサイズ (基準解像度)
	static const int32_t kClientWidth = 1280;
	static const int32_t kClientHeight = 720;

private:

	//ウィンドウのハンドル
	HWND hwnd_ = nullptr;

	//ウィンドウクラスの設定
	WNDCLASS wc_{};

	// フルスクリーン管理
	bool isFullscreen_ = false;
	WINDOWPLACEMENT windowPlacement_ = { sizeof(windowPlacement_) };
};


} // namespace KHEngine

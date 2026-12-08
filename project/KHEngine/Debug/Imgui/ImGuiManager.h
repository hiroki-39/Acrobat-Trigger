#pragma once

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_win32.h"
#include "externals/imgui/imgui_impl_dx12.h"
#endif // USE_IMGUI
#include "KHEngine/Core/OS/WinApp.h"
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/Resource/Descriptor/SrvManager.h"

namespace KHEngine {


// imguiの管理
class ImGuiManager
{
public:

	/// <summary>
	/// ImGuiの初期化 
	/// </summary>
	void Initialize(DirectXCommon* dxcommon, WinApp* winApp);

	/// <summary>
	/// Imgui受付開始
	/// </summary>
	void Begin();

	/// <summary>
	/// Imgui受付終了
	/// </summary>
	void End();

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw();

	/// <summary>
	/// 終了処理
	/// </summary>
	void Finalize();

	/// <summary>
	/// モダンなダークテーマを適用
	/// </summary>
	static void ApplyModernDarkTheme();

	// フォント種別
	enum class FontType
	{
		kDefault = 0,
		kJapaneseMplus,
		kJapaneseMplusLarge,
		kEnglishFiraMono,
		kEnglishFiraMonoLarge,
		kCount
	};

#ifdef USE_IMGUI
	/// <summary>
	/// 指定フォントの取得
	/// </summary>
	ImFont* GetFont(FontType type) const;

	/// <summary>
	/// ゲーム画面オーバーレイ描画用の DrawList とビューポート領域を取得する
	/// </summary>
	static bool TryGetGameViewport(ImDrawList*& outDrawList, ImVec2& outViewPos, ImVec2& outViewSize);
#endif

private:
	WinApp* winApp_ = nullptr;

	DirectXCommon* dxCommon_;

#ifdef USE_IMGUI
	ImFont* fonts_[static_cast<size_t>(FontType::kCount)] = {};
#endif
};


} // namespace KHEngine

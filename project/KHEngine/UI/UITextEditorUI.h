#pragma once

namespace KHEngine {

class UITextManager;

/// <summary>
/// UITextManager の ImGui 編集画面（フォルダツリー表示・検索・プロパティ編集）を担当する専用UIクラス
/// UITextManager 本体の肥大化を防ぎ、エディタUIの拡張・保守を独立させる
/// </summary>
class UITextEditorUI
{
public:
#ifdef USE_IMGUI
	/// <summary>
	/// テキスト配置エディタの ImGui パネルを描画する
	/// </summary>
	static void Draw(UITextManager& manager);
#endif
};

} // namespace KHEngine

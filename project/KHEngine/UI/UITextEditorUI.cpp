#define NOMINMAX
#include "UITextEditorUI.h"
#include "UITextManager.h"

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace KHEngine {

namespace
{
	// 文字列の部分一致（英字は大文字小文字無視）
	bool ContainsCaseInsensitive(const std::string& haystack, const std::string& needle)
	{
		if (needle.empty())
		{
			return true;
		}
		auto toLower = [](unsigned char c) { return static_cast<char>(std::tolower(c)); };
		std::string h = haystack;
		std::string n = needle;
		std::transform(h.begin(), h.end(), h.begin(), toLower);
		std::transform(n.begin(), n.end(), n.begin(), toLower);
		return h.find(n) != std::string::npos;
	}

	// 左リスト用の短いプレビュー文字列（UTF-8の途中で切らない）
	std::string MakeShortPreview(const std::string& text, size_t maxBytes)
	{
		if (text.size() <= maxBytes)
		{
			return text;
		}
		size_t cut = maxBytes;
		while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80)
		{
			--cut;
		}
		return text.substr(0, cut) + "...";
	}
} // namespace

void UITextEditorUI::Draw(UITextManager& manager)
{
	ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "■ UIテキスト配置エディタ (シーン・フォルダ別)");
	ImGui::Separator();

	auto& knownScenes = manager.GetKnownScenes();
	const std::string& editingScene = manager.GetEditingScene();

	// 1. 編集対象シーン選択
	ImGui::Text("編集対象シーン:");
	ImGui::SameLine();

	std::vector<const char*> sceneNamePtrs;
	int currentSceneIdx = -1;
	for (size_t i = 0; i < knownScenes.size(); ++i)
	{
		sceneNamePtrs.push_back(knownScenes[i].c_str());
		if (knownScenes[i] == editingScene)
		{
			currentSceneIdx = static_cast<int>(i);
		}
	}
	if (currentSceneIdx == -1)
	{
		knownScenes.push_back(editingScene);
		sceneNamePtrs.push_back(editingScene.c_str());
		currentSceneIdx = static_cast<int>(knownScenes.size() - 1);
	}

	ImGui::SetNextItemWidth(150.0f);
	if (ImGui::Combo("##SelectEditingScene", &currentSceneIdx, sceneNamePtrs.data(), static_cast<int>(sceneNamePtrs.size())))
	{
		manager.SetEditingScene(knownScenes[currentSceneIdx]);
	}

	ImGui::SameLine();
	ImGui::Checkbox("実行中シーンに自動追従", &manager.GetFollowActiveSceneRef());

	ImGui::Spacing();

	// 2. 保存 & 再読込 & 選択枠
	if (ImGui::Button("設定を保存 (Save JSON)", ImVec2(165, 26)))
	{
		manager.SaveSettings();
	}
	ImGui::SameLine();
	if (ImGui::Button("設定を再読込 (Reload)", ImVec2(145, 26)))
	{
		manager.LoadSettings();
	}
	ImGui::SameLine();
	ImGui::Checkbox("選択枠を表示", &manager.GetShowGizmoRef());
	ImGui::SameLine();
	ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "(変更は自動保存)");

	ImGui::Spacing();

	// 3. アイテム新規追加（ID＋フォルダ指定）
	static char newIdBuffer[64] = "";
	static char newGroupBuffer[64] = "";
	ImGui::SetNextItemWidth(160.0f);
	ImGui::InputTextWithHint("##NewTextID", "新規ID (例: StageName)", newIdBuffer, sizeof(newIdBuffer));
	ImGui::SameLine();
	ImGui::SetNextItemWidth(140.0f);
	ImGui::InputTextWithHint("##NewTextGroup", "フォルダ名 (省略で自動)", newGroupBuffer, sizeof(newGroupBuffer));
	ImGui::SameLine();
	if (ImGui::Button("追加 (Add)") && std::strlen(newIdBuffer) > 0)
	{
		std::string newId = newIdBuffer;
		auto& scene = manager.GetEditingSceneContainer();
		if (scene.itemMap.find(newId) == scene.itemMap.end())
		{
			UITextItem newItem;
			newItem.id = newId;
			newItem.group = (std::strlen(newGroupBuffer) > 0)
				? std::string(newGroupBuffer)
				: UITextManager::InferDefaultGroup(newId, manager.GetEditingScene());
			newItem.text = newId;
			newItem.position = { 640.0f, 360.0f };
			manager.RegisterText(newItem, manager.GetEditingScene());
			newIdBuffer[0] = '\0';
			manager.GetSelectedItemIndexRef() = static_cast<int>(scene.items.size() - 1);
			manager.SaveSettings();
		}
	}

	ImGui::Separator();

	auto& scene = manager.GetEditingSceneContainer();
	if (scene.items.empty())
	{
		ImGui::TextDisabled("シーン「%s」に登録されているUIテキストがありません。", manager.GetEditingScene().c_str());
		return;
	}

	int& selectedIdx = manager.GetSelectedItemIndexRef();
	if (selectedIdx < 0 || selectedIdx >= static_cast<int>(scene.items.size()))
	{
		selectedIdx = 0;
	}

	// 4. グループ集計（登録順を維持しつつフォルダごとにまとめる）
	std::vector<std::string> groupOrder;
	std::unordered_map<std::string, std::vector<int>> groupedIndices;
	for (int i = 0; i < static_cast<int>(scene.items.size()); ++i)
	{
		std::string grp = scene.items[i].group;
		if (grp.empty())
		{
			grp = UITextManager::InferDefaultGroup(scene.items[i].id, manager.GetEditingScene());
			scene.items[i].group = grp;
		}
		if (groupedIndices.find(grp) == groupedIndices.end())
		{
			groupOrder.push_back(grp);
		}
		groupedIndices[grp].push_back(i);
	}

	// 2カラムレイアウト（左: フォルダツリー / 右: プロパティ）
	ImGui::Columns(2, "UITextColumns", true);
	static bool setColWidth = true;
	if (setColWidth)
	{
		ImGui::SetColumnWidth(0, 260.0f);
		setColWidth = false;
	}

	// --- 左カラム: 検索＋全展開/全閉じ＋フォルダツリー ---
	static char filterBuf[64] = "";
	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##FilterText", "検索 (ID / 文字 / フォルダ)", filterBuf, sizeof(filterBuf));

	int expandCmd = 0; // 1 = 全展開, -1 = 全閉じ
	if (ImGui::SmallButton("すべて展開")) { expandCmd = 1; }
	ImGui::SameLine();
	if (ImGui::SmallButton("すべて閉じる")) { expandCmd = -1; }

	std::string filterStr(filterBuf);

	ImGui::BeginChild("TextItemList", ImVec2(0, 340), true);
	for (const std::string& grpName : groupOrder)
	{
		const auto& indices = groupedIndices[grpName];
		bool groupMatches = ContainsCaseInsensitive(grpName, filterStr);

		// フィルタに一致するアイテムを抽出
		std::vector<int> visibleIndices;
		for (int idx : indices)
		{
			const auto& it = scene.items[idx];
			if (groupMatches || ContainsCaseInsensitive(it.id, filterStr) || ContainsCaseInsensitive(it.text, filterStr))
			{
				visibleIndices.push_back(idx);
			}
		}
		if (visibleIndices.empty())
		{
			continue;
		}

		// 検索中または全展開・全閉じ指定時はツリー開閉状態を制御
		if (expandCmd == 1 || !filterStr.empty())
		{
			ImGui::SetNextItemOpen(true, ImGuiCond_Always);
		}
		else if (expandCmd == -1)
		{
			ImGui::SetNextItemOpen(false, ImGuiCond_Always);
		}

		char folderHeader[160] = "";
		std::snprintf(folderHeader, sizeof(folderHeader), "[%s] (%zu)##Folder_%s", grpName.c_str(), visibleIndices.size(), grpName.c_str());

		ImGuiTreeNodeFlags folderFlags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_Framed;
		bool opened = ImGui::TreeNodeEx(folderHeader, folderFlags);
		if (opened)
		{
			for (int idx : visibleIndices)
			{
				const auto& it = scene.items[idx];
				std::string preview = MakeShortPreview(it.text, 18);
				std::string rowLabel = it.id;
				if (!preview.empty() && preview != it.id)
				{
					rowLabel += " : " + preview;
				}
				if (!it.isVisible)
				{
					rowLabel += " [非表示]";
				}
				rowLabel += "##Item_" + std::to_string(idx);

				if (!it.isVisible)
				{
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.62f, 0.68f, 0.72f, 0.85f));
				}
				if (ImGui::Selectable(rowLabel.c_str(), selectedIdx == idx))
				{
					selectedIdx = idx;
				}
				if (!it.isVisible)
				{
					ImGui::PopStyleColor();
				}
			}
			ImGui::TreePop();
		}
	}
	ImGui::EndChild();

	ImGui::NextColumn();

	// --- 右カラム: 選択中アイテムのプロパティ編集 ---
	if (selectedIdx >= 0 && selectedIdx < static_cast<int>(scene.items.size()))
	{
		auto& item = scene.items[selectedIdx];

		ImGui::BeginChild("TextItemProps", ImVec2(0, 388), false);
		ImGui::Text("ID: %s  (シーン: %s)", item.id.c_str(), manager.GetEditingScene().c_str());
		ImGui::SameLine();
		if (ImGui::Button("削除 (Delete)") && scene.items.size() > 1)
		{
			scene.items.erase(scene.items.begin() + selectedIdx);
			scene.itemMap.clear();
			for (size_t k = 0; k < scene.items.size(); ++k)
			{
				scene.itemMap[scene.items[k].id] = k;
			}
			selectedIdx = 0;
			manager.SaveSettings();
			ImGui::EndChild();
			ImGui::Columns(1);
			return;
		}

		bool isChanged = false;

		// 所属フォルダ（グループ）の編集・移動
		char groupBuf[64] = "";
		strncpy_s(groupBuf, item.group.c_str(), sizeof(groupBuf));
		ImGui::SetNextItemWidth(170.0f);
		if (ImGui::InputText("フォルダ (Group)", groupBuf, sizeof(groupBuf)))
		{
			item.group = groupBuf;
			isChanged = true;
		}
		ImGui::SameLine();
		if (ImGui::BeginCombo("##GroupQuickPick", "既存から選択"))
		{
			for (const std::string& g : groupOrder)
			{
				if (ImGui::Selectable(g.c_str(), item.group == g))
				{
					item.group = g;
					isChanged = true;
				}
			}
			ImGui::EndCombo();
		}

		if (ImGui::Checkbox("表示 (Visible)", &item.isVisible)) isChanged = true;

		// 表示文字列
		char textBuf[256] = "";
		strncpy_s(textBuf, item.text.c_str(), sizeof(textBuf));
		if (ImGui::InputText("表示文字列", textBuf, sizeof(textBuf)))
		{
			item.text = textBuf;
			isChanged = true;
		}

		// 座標ドラッグ (1280x720 基準)
		if (ImGui::DragFloat2("座標 (X, Y)", &item.position.x, 1.0f, 0.0f, 1280.0f, "%.1f")) isChanged = true;

		// 位置プリセットボタン
		ImGui::TextDisabled("プリセット位置:");
		ImGui::SameLine();
		if (ImGui::SmallButton("左上")) { item.position = { 40.0f, 30.0f }; item.align = UITextAlign::kLeft; isChanged = true; }
		ImGui::SameLine();
		if (ImGui::SmallButton("右上")) { item.position = { 1240.0f, 30.0f }; item.align = UITextAlign::kRight; isChanged = true; }
		ImGui::SameLine();
		if (ImGui::SmallButton("中央")) { item.position = { 640.0f, 360.0f }; item.align = UITextAlign::kCenter; isChanged = true; }
		ImGui::SameLine();
		if (ImGui::SmallButton("下中央")) { item.position = { 640.0f, 650.0f }; item.align = UITextAlign::kCenter; isChanged = true; }

		// 揃え
		int alignInt = static_cast<int>(item.align);
		const char* alignNames[] = { "左揃え (Left)", "中央揃え (Center)", "右揃え (Right)" };
		if (ImGui::Combo("テキスト揃え", &alignInt, alignNames, IM_ARRAYSIZE(alignNames)))
		{
			item.align = static_cast<UITextAlign>(alignInt);
			isChanged = true;
		}

		// フォント選択
		int fontInt = static_cast<int>(item.fontType);
		const char* fontNames[] = {
			"デフォルト (YuGoth 14px)",
			"日本語 MPLUS (24px)",
			"日本語 MPLUS 大 (48px)",
			"等幅英数 FiraMono (24px)",
			"等幅英数 FiraMono 大 (48px)"
		};
		if (ImGui::Combo("フォント", &fontInt, fontNames, IM_ARRAYSIZE(fontNames)))
		{
			item.fontType = static_cast<ImGuiManager::FontType>(fontInt);
			isChanged = true;
		}

		// サイズ・文字色
		if (ImGui::SliderFloat("フォントサイズ (px)", &item.fontSize, 10.0f, 100.0f, "%.1f")) isChanged = true;
		if (ImGui::ColorEdit4("文字色 (Color)", &item.color.x)) isChanged = true;

		// 縁取り (アウトライン)
		if (ImGui::CollapsingHeader("縁取り設定 (Outline)", ImGuiTreeNodeFlags_DefaultOpen))
		{
			if (ImGui::Checkbox("縁取りを有効化", &item.hasOutline)) isChanged = true;
			if (item.hasOutline)
			{
				if (ImGui::SliderFloat("縁取り太さ", &item.outlineThickness, 0.5f, 5.0f, "%.1f")) isChanged = true;
				if (ImGui::ColorEdit4("縁取り色", &item.outlineColor.x)) isChanged = true;
			}
		}

		// ドロップシャドウ
		if (ImGui::CollapsingHeader("影設定 (Shadow)"))
		{
			if (ImGui::Checkbox("影を有効化", &item.hasShadow)) isChanged = true;
			if (item.hasShadow)
			{
				if (ImGui::DragFloat2("影オフセット", &item.shadowOffset.x, 0.5f, -20.0f, 20.0f, "%.1f")) isChanged = true;
				if (ImGui::ColorEdit4("影の色", &item.shadowColor.x)) isChanged = true;
			}
		}

		// 下線 (アンダーバー)
		if (ImGui::CollapsingHeader("下線設定 (Underline)", item.hasUnderline ? ImGuiTreeNodeFlags_DefaultOpen : 0))
		{
			if (ImGui::Checkbox("下線を有効化", &item.hasUnderline)) isChanged = true;
			if (item.hasUnderline)
			{
				if (ImGui::SliderFloat("下線の長さ (幅)", &item.underlineWidth, 10.0f, 1280.0f, "%.1f")) isChanged = true;
				if (ImGui::SliderFloat("下線の太さ", &item.underlineThickness, 0.5f, 20.0f, "%.1f")) isChanged = true;
				if (ImGui::DragFloat("Yオフセット (上下位置)", &item.underlineOffsetY, 0.5f, -100.0f, 200.0f, "%.1f")) isChanged = true;
				if (ImGui::ColorEdit4("下線の色", &item.underlineColor.x)) isChanged = true;
			}
		}

		if (isChanged)
		{
			manager.SaveSettings();
		}

		ImGui::EndChild();
	}

	ImGui::Columns(1);
}

} // namespace KHEngine
#endif

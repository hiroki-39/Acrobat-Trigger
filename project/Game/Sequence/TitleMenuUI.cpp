#define NOMINMAX
#include "TitleMenuUI.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include "KHEngine/Input/Input.h"
#include "KHEngine/Sound/Core/SoundManager.h"
#include "KHEngine/Debug/Imgui/ImGuiManager.h"
#include "KHEngine/UI/UITextManager.h"
#include "externals/imgui/imgui.h"
#include <algorithm>
#include <cmath>

using namespace KHEngine;

namespace
{
	constexpr float kMenuOpenDuration = 0.24f;
	constexpr float kMenuCloseDuration = 0.18f;
	constexpr float kSubPanelDuration = 0.20f;
	constexpr float kSelectedScaleTarget = 1.12f;
	constexpr float kUnselectedScaleTarget = 1.0f;
	constexpr float kScaleLerpSpeed = 16.0f;
	constexpr float kStickDeadzone = 0.55f;

	// サイバー世界観カラーパレット（PauseMenuと統一）
	const ImU32 kColorPanelFill = IM_COL32(5, 16, 26, 218);
	const ImU32 kColorSubPanelFill = IM_COL32(6, 20, 32, 232);
	const ImU32 kColorGridLine = IM_COL32(0, 210, 220, 18);
	const ImU32 kColorNeonCyan = IM_COL32(0, 235, 245, 255);
	const ImU32 kColorNeonCyanSoft = IM_COL32(0, 220, 230, 150);
	const ImU32 kColorGold = IM_COL32(255, 230, 65, 255);
	const ImU32 kColorWhite = IM_COL32(245, 252, 255, 255);
	const ImU32 kColorSilver = IM_COL32(185, 215, 230, 220);
	const ImU32 kColorMutedText = IM_COL32(135, 175, 195, 200);
	const ImU32 kColorShadow = IM_COL32(0, 0, 0, 225);

	const char* kMenuTextIds[5] = {
		"TitleMenuStart",
		"TitleMenuTutorial",
		"TitleMenuSettings",
		"TitleMenuCredits",
		"TitleMenuBack",
	};

	const char* kMenuLabels[5] = {
		"ゲームスタート",
		"チュートリアル",
		"設定",
		"クレジット",
		"戻る",
	};

	constexpr float kMenuDefaultPosX = 640.0f;
	constexpr float kMenuDefaultPosY[5] = { 355.0f, 417.0f, 479.0f, 541.0f, 603.0f };
	constexpr float kMenuDefaultFontSize = 45.0f;

	ImU32 ToImU32(const Vector4& c)
	{
		return IM_COL32(
			static_cast<int>(std::clamp(c.x, 0.0f, 1.0f) * 255.0f),
			static_cast<int>(std::clamp(c.y, 0.0f, 1.0f) * 255.0f),
			static_cast<int>(std::clamp(c.z, 0.0f, 1.0f) * 255.0f),
			static_cast<int>(std::clamp(c.w, 0.0f, 1.0f) * 255.0f));
	}

	struct ResolvedTitleText
	{
		const char* text;
		ImFont* font;
		float fontSize;
		ImU32 color;
		Vector2 position;
		UITextAlign align;
	};

	ResolvedTitleText ResolveTitleText(const char* id, const char* fallbackText, ImFont* fallbackFont, float fallbackSize, ImU32 fallbackColor, float fallbackX, float fallbackY, float scale)
	{
		ResolvedTitleText out{ fallbackText, fallbackFont, fallbackSize * scale, fallbackColor, { fallbackX, fallbackY }, UITextAlign::kCenter };
		auto* textMgr = UITextManager::GetInstance();
		const UITextItem* item = textMgr ? textMgr->GetTextItem(id, "TITLE") : nullptr;
		if (!item) return out;

		if (!item->text.empty()) out.text = item->text.c_str();
		if (auto* imguiMgr = EngineServices::GetInstance()->GetImGuiManager())
		{
			if (ImFont* f = imguiMgr->GetFont(item->fontType)) out.font = f;
		}
		out.fontSize = item->fontSize * scale;
		out.color = ToImU32(item->color);
		out.position = item->position;
		out.align = item->align;
		return out;
	}

	float CalcAlignedX(float anchorX, float textWidth, UITextAlign align)
	{
		switch (align)
		{
		case UITextAlign::kCenter: return anchorX - textWidth * 0.5f;
		case UITextAlign::kRight:  return anchorX - textWidth;
		case UITextAlign::kLeft:
		default:                   return anchorX;
		}
	}

	float EaseOutCubic(float t)
	{
		float inv = 1.0f - std::clamp(t, 0.0f, 1.0f);
		return 1.0f - inv * inv * inv;
	}

	float EaseInCubic(float t)
	{
		float c = std::clamp(t, 0.0f, 1.0f);
		return c * c * c;
	}

	ImU32 ApplyAlpha(ImU32 col, float alphaMul)
	{
		float a = static_cast<float>((col >> IM_COL32_A_SHIFT) & 0xFF) * std::clamp(alphaMul, 0.0f, 1.0f);
		return (col & ~IM_COL32_A_MASK) | (static_cast<ImU32>(a) << IM_COL32_A_SHIFT);
	}

	void DrawCenteredText(ImDrawList* drawList, ImFont* font, float size, float centerX, float y, ImU32 col, const char* text, float scale, float alphaMul = 1.0f)
	{
		ImVec2 tSize = font->CalcTextSizeA(size, FLT_MAX, -1.0f, text);
		ImVec2 pos(centerX - tSize.x * 0.5f, y);
		float o = 1.8f * scale;
		drawList->AddText(font, size, ImVec2(pos.x + o, pos.y + o), ApplyAlpha(kColorShadow, alphaMul), text);
		drawList->AddText(font, size, pos, ApplyAlpha(col, alphaMul), text);
	}

	void DrawCornerBrackets(ImDrawList* drawList, const ImVec2& minPt, const ImVec2& maxPt, float cornerLen, float thick, ImU32 col)
	{
		drawList->AddLine(minPt, ImVec2(minPt.x + cornerLen, minPt.y), col, thick);
		drawList->AddLine(minPt, ImVec2(minPt.x, minPt.y + cornerLen), col, thick);
		drawList->AddLine(ImVec2(maxPt.x, minPt.y), ImVec2(maxPt.x - cornerLen, minPt.y), col, thick);
		drawList->AddLine(ImVec2(maxPt.x, minPt.y), ImVec2(maxPt.x, minPt.y + cornerLen), col, thick);
		drawList->AddLine(ImVec2(minPt.x, maxPt.y), ImVec2(minPt.x + cornerLen, maxPt.y), col, thick);
		drawList->AddLine(ImVec2(minPt.x, maxPt.y), ImVec2(minPt.x, maxPt.y - cornerLen), col, thick);
		drawList->AddLine(maxPt, ImVec2(maxPt.x - cornerLen, maxPt.y), col, thick);
		drawList->AddLine(maxPt, ImVec2(maxPt.x, maxPt.y - cornerLen), col, thick);
	}

	bool IsAnyStartButtonTriggered(Input* input)
	{
		if (!input) return false;
		if (input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_RETURN) || input->TriggerKey(DIK_Z))
		{
			return true;
		}
		if (input->TriggerPadButton(XINPUT_GAMEPAD_A) ||
			input->TriggerPadButton(XINPUT_GAMEPAD_B) ||
			input->TriggerPadButton(XINPUT_GAMEPAD_X) ||
			input->TriggerPadButton(XINPUT_GAMEPAD_Y) ||
			input->TriggerPadButton(XINPUT_GAMEPAD_START))
		{
			return true;
		}
		return false;
	}
} // namespace

void TitleMenuUI::RegisterDefaultTexts()
{
	auto* textMgr = UITextManager::GetInstance();
	if (!textMgr) return;

	auto registerIfMissing = [&](const char* id, const char* text, float posX, float posY, float fontSize, const Vector4& color) {
		if (textMgr->HasTextItem(id, "TITLE")) return;
		UITextItem item;
		item.id = id;
		item.group = "タイトルメニュー";
		item.text = text;
		item.position = { posX, posY };
		item.fontSize = fontSize;
		item.fontType = ImGuiManager::FontType::kJapaneseMplus;
		item.color = color;
		item.align = UITextAlign::kCenter;
		item.isVisible = false; // TitleMenuUI側でイージング・選択演出付きで描画するため通常描画から除外
		textMgr->RegisterText(item, "TITLE");
	};

	for (int i = 0; i < kMenuItemCount; ++i)
	{
		registerIfMissing(kMenuTextIds[i], kMenuLabels[i], kMenuDefaultPosX, kMenuDefaultPosY[i], kMenuDefaultFontSize, { 0.96f, 0.99f, 1.0f, 1.0f });
	}
	registerIfMissing("TitleMenuGuide", "選択: W/S・上下   決定: SPACE / A   戻る: ESC / B", 640.0f, 673.0f, 14.0f, { 0.53f, 0.69f, 0.76f, 0.78f });
	registerIfMissing("TitleSubGuide",  "[ESC / B / SPACE / A] メニューへ戻る",              640.0f, 618.0f, 15.0f, { 1.0f, 0.90f, 0.25f, 1.0f });
}

void TitleMenuUI::Initialize()
{
	RegisterDefaultTexts();
	state_ = State::kPressStart;
	activeSubPanel_ = SubPanel::kNone;
	displaySubPanel_ = SubPanel::kNone;
	selectedIndex_ = 0;
	menuAnimProgress_ = 0.0f;
	subAnimProgress_ = 0.0f;
	pulseTimer_ = 0.0f;
	itemScales_ = { kSelectedScaleTarget, 1.0f, 1.0f, 1.0f, 1.0f };
	prevStickUp_ = false;
	prevStickDown_ = false;
	isStartingGame_ = false;
}

TitleMenuUI::Action TitleMenuUI::Update(float dt, bool allowInput)
{
	pulseTimer_ += dt;

	// メインメニュー開閉イージング
	const bool wantMenuVisible = (state_ == State::kMainMenu);
	if (wantMenuVisible)
	{
		menuAnimProgress_ = (std::min)(1.0f, menuAnimProgress_ + dt / kMenuOpenDuration);
	}
	else
	{
		menuAnimProgress_ = (std::max)(0.0f, menuAnimProgress_ - dt / kMenuCloseDuration);
	}

	// サブ画面（がわ）開閉イージング
	const bool wantSubVisible = (state_ == State::kSubPanel && activeSubPanel_ != SubPanel::kNone);
	if (wantSubVisible)
	{
		displaySubPanel_ = activeSubPanel_;
		subAnimProgress_ = (std::min)(1.0f, subAnimProgress_ + dt / kSubPanelDuration);
	}
	else
	{
		subAnimProgress_ = (std::max)(0.0f, subAnimProgress_ - dt / kSubPanelDuration);
		if (subAnimProgress_ <= 0.001f)
		{
			displaySubPanel_ = SubPanel::kNone;
		}
	}

	// 各項目の選択拡大スケール補間
	const float lerpFactor = std::clamp(dt * kScaleLerpSpeed, 0.0f, 1.0f);
	for (int i = 0; i < kMenuItemCount; ++i)
	{
		float target = (state_ == State::kMainMenu && i == selectedIndex_) ? kSelectedScaleTarget : kUnselectedScaleTarget;
		itemScales_[i] += (target - itemScales_[i]) * lerpFactor;
	}

	isStartingGame_ = false;
	if (allowInput)
	{
		UpdateInput();
	}

	return isStartingGame_ ? Action::kStartGame : Action::kNone;
}

void TitleMenuUI::UpdateInput()
{
	auto services = EngineServices::GetInstance();
	Input* input = services ? services->GetInput() : nullptr;
	if (!input) return;

	// 1. 初期状態（タイトル＋StartPrompt）：何かしらのボタンを押したら中央メニューへ
	if (state_ == State::kPressStart)
	{
		if (IsAnyStartButtonTriggered(input))
		{
			state_ = State::kMainMenu;
			selectedIndex_ = 0;
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.75f);
		}
		return;
	}

	// スティック入力のエッジ検出
	float ly = input->GetPadLeftStickY();
	bool stickUp = (ly > kStickDeadzone);
	bool stickDown = (ly < -kStickDeadzone);
	bool triggerUp = (stickUp && !prevStickUp_) ||
		input->TriggerKey(DIK_W) || input->TriggerKey(DIK_UP) ||
		input->TriggerPadButton(XINPUT_GAMEPAD_DPAD_UP);
	bool triggerDown = (stickDown && !prevStickDown_) ||
		input->TriggerKey(DIK_S) || input->TriggerKey(DIK_DOWN) ||
		input->TriggerPadButton(XINPUT_GAMEPAD_DPAD_DOWN);
	prevStickUp_ = stickUp;
	prevStickDown_ = stickDown;

	bool triggerDecide = input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_RETURN) ||
		input->TriggerPadButton(XINPUT_GAMEPAD_A);
	bool triggerCancel = input->TriggerKey(DIK_ESCAPE) || input->TriggerKey(DIK_BACKSPACE) ||
		input->TriggerPadButton(XINPUT_GAMEPAD_B);

	// 2. サブ画面（チュートリアル / 設定 / クレジットのがわ）表示中：戻る操作のみ受付
	if (state_ == State::kSubPanel)
	{
		if (triggerCancel || triggerDecide)
		{
			activeSubPanel_ = SubPanel::kNone;
			state_ = State::kMainMenu;
			SoundManager::GetInstance()->PlaySE("Cancel_button.mp3", 0.70f);
		}
		return;
	}

	// 3. メインメニュー（中央縦並び5項目）操作
	if (triggerUp)
	{
		selectedIndex_ = (selectedIndex_ + kMenuItemCount - 1) % kMenuItemCount;
		SoundManager::GetInstance()->PlaySE("select.mp3", 0.65f);
	}
	else if (triggerDown)
	{
		selectedIndex_ = (selectedIndex_ + 1) % kMenuItemCount;
		SoundManager::GetInstance()->PlaySE("select.mp3", 0.65f);
	}

	if (triggerCancel)
	{
		state_ = State::kPressStart;
		SoundManager::GetInstance()->PlaySE("Cancel_button.mp3", 0.70f);
		return;
	}

	if (triggerDecide)
	{
		switch (selectedIndex_)
		{
		case 0: // ゲームスタート
			state_ = State::kPressStart;
			menuAnimProgress_ = 0.0f;
			isStartingGame_ = true;
			break;
		case 1: // チュートリアル（がわ）
			activeSubPanel_ = SubPanel::kTutorial;
			state_ = State::kSubPanel;
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.75f);
			break;
		case 2: // 設定（がわ）
			activeSubPanel_ = SubPanel::kSettings;
			state_ = State::kSubPanel;
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.75f);
			break;
		case 3: // クレジット（がわ）
			activeSubPanel_ = SubPanel::kCredits;
			state_ = State::kSubPanel;
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.75f);
			break;
		case 4: // 戻る（1個前のタイトル待機状態へ）
			state_ = State::kPressStart;
			SoundManager::GetInstance()->PlaySE("Cancel_button.mp3", 0.70f);
			break;
		default:
			break;
		}
	}
}

void TitleMenuUI::Draw() const
{
#ifdef USE_IMGUI
	if (menuAnimProgress_ <= 0.001f && subAnimProgress_ <= 0.001f)
	{
		return;
	}

	ImDrawList* drawList = nullptr;
	ImVec2 viewPos{};
	ImVec2 viewSize{};
	if (!ImGuiManager::TryGetGameViewport(drawList, viewPos, viewSize))
	{
		return;
	}

	float screenW = viewSize.x;
	float screenH = viewSize.y;
	float scale = (std::min)(screenW / 1280.0f, screenH / 720.0f);
	if (scale < 0.35f) scale = 0.35f;

	auto services = EngineServices::GetInstance();
	ImGuiManager* imguiMgr = services ? services->GetImGuiManager() : nullptr;
	ImFont* jpFont = imguiMgr ? imguiMgr->GetFont(ImGuiManager::FontType::kJapaneseMplus) : ImGui::GetFont();
	ImFont* jpLargeFont = imguiMgr ? imguiMgr->GetFont(ImGuiManager::FontType::kJapaneseMplusLarge) : jpFont;
	if (!jpFont) jpFont = ImGui::GetFont();
	if (!jpLargeFont) jpLargeFont = jpFont;

	drawList->PushClipRect(viewPos, ImVec2(viewPos.x + screenW, viewPos.y + screenH), true);

	if (menuAnimProgress_ > 0.001f)
	{
		float openT = (state_ == State::kMainMenu) ? EaseOutCubic(menuAnimProgress_) : (1.0f - EaseInCubic(1.0f - menuAnimProgress_));
		DrawMainMenu(drawList, viewPos, screenW, screenH, scale, openT, jpFont, jpLargeFont);
	}

	if (displaySubPanel_ != SubPanel::kNone && subAnimProgress_ > 0.001f)
	{
		float subT = (state_ == State::kSubPanel) ? EaseOutCubic(subAnimProgress_) : (1.0f - EaseInCubic(1.0f - subAnimProgress_));
		DrawSubPanel(drawList, viewPos, screenW, screenH, scale, subT, jpFont, jpLargeFont);
	}

	drawList->PopClipRect();
#endif
}

void TitleMenuUI::DrawMainMenu(ImDrawList* drawList, const ImVec2& viewPos, float screenW, float screenH, float scale, float openT, ImFont* jpFont, ImFont* jpLargeFont) const
{
	float scaleX = screenW / 1280.0f;
	float scaleY = screenH / 720.0f;
	float slideY = (1.0f - openT) * 24.0f * scale;
	float pulse = 0.5f + 0.5f * std::sin(pulseTimer_ * 5.0f);

	// パネル枠を使わず、下半分にかけて境界線のないソフトな暗転グラデーションだけを敷いて背景同化を防ぐ
	{
		ImVec2 gradMin(viewPos.x, viewPos.y + screenH * 0.32f);
		ImVec2 gradMax(viewPos.x + screenW, viewPos.y + screenH);
		ImU32 topCol = IM_COL32(2, 8, 16, 0);
		ImU32 botCol = IM_COL32(2, 8, 16, static_cast<int>(135.0f * openT));
		drawList->AddRectFilledMultiColor(gradMin, gradMax, topCol, topCol, botCol, botCol);
	}

	// 8方向オフセット（背景と絶対に同化しないくっきり縁取り用）
	const float kOutlineDirs[8][2] = {
		{ -1.0f,  0.0f }, { 1.0f,  0.0f }, {  0.0f, -1.0f }, { 0.0f, 1.0f },
		{ -0.71f, -0.71f }, { 0.71f, -0.71f }, { -0.71f, 0.71f }, { 0.71f, 0.71f }
	};

	// UITextManager(UIテキストエディター)の座標・サイズ・色・文言をリアルタイム反映して描画
	for (int i = 0; i < kMenuItemCount; ++i)
	{
		bool isSelected = (i == selectedIndex_);
		ImFont* fallbackFont = jpLargeFont ? jpLargeFont : jpFont;
		ResolvedTitleText rt = ResolveTitleText(
			kMenuTextIds[i], kMenuLabels[i], fallbackFont, kMenuDefaultFontSize, kColorWhite,
			kMenuDefaultPosX, kMenuDefaultPosY[i], scale);

		float anchorX = viewPos.x + rt.position.x * scaleX;
		float rowCenterY = viewPos.y + rt.position.y * scaleY + slideY;
		float fontSize = rt.fontSize * itemScales_[i];
		ImFont* useFont = jpLargeFont ? jpLargeFont : rt.font;
		// シアン系3D背景に映えるよう、選択中は鮮やかなネオンゴールド、未選択は高コントラストのホワイト
		ImU32 textCol = isSelected ? kColorGold : rt.color;
		ImVec2 tSize = useFont->CalcTextSizeA(fontSize, FLT_MAX, -1.0f, rt.text);
		float textLeftX = CalcAlignedX(anchorX, tSize.x, rt.align);
		float textCenterX = textLeftX + tSize.x * 0.5f;

		// 選択中項目のみ：枠なしで背後に柔らかい横長グロー光帯＋細いネオンライン＋左右マーカー
		if (isSelected)
		{
			float bandHalfW = tSize.x * 0.62f + 42.0f * scale;
			float bandHalfH = tSize.y * 0.48f + 4.0f * scale;
			ImU32 edgeZero = IM_COL32(0, 12, 24, 0);
			ImU32 centerDark = IM_COL32(0, 14, 28, static_cast<int>((110.0f + 25.0f * pulse) * openT));
			ImVec2 leftMidMin(textCenterX - bandHalfW, rowCenterY - bandHalfH);
			ImVec2 leftMidMax(textCenterX, rowCenterY + bandHalfH);
			ImVec2 rightMidMin(textCenterX, rowCenterY - bandHalfH);
			ImVec2 rightMidMax(textCenterX + bandHalfW, rowCenterY + bandHalfH);
			drawList->AddRectFilledMultiColor(leftMidMin, leftMidMax, edgeZero, centerDark, centerDark, edgeZero);
			drawList->AddRectFilledMultiColor(rightMidMin, rightMidMax, centerDark, edgeZero, edgeZero, centerDark);

			float lineHalfW = tSize.x * 0.52f + 18.0f * scale;
			float lineY = rowCenterY + tSize.y * 0.46f + 3.0f * scale;
			ImU32 glowCol = ApplyAlpha(IM_COL32(255, 225, 60, static_cast<int>(95 + 55 * pulse)), openT);
			drawList->AddLine(ImVec2(textCenterX - lineHalfW, lineY), ImVec2(textCenterX + lineHalfW, lineY), glowCol, 5.0f * scale);
			drawList->AddLine(ImVec2(textCenterX - lineHalfW, lineY), ImVec2(textCenterX + lineHalfW, lineY), ApplyAlpha(kColorGold, openT), 2.2f * scale);

			float chevronOffset = tSize.x * 0.5f + 26.0f * scale + pulse * 5.0f * scale;
			float cSize = 26.0f * scale;
			ImVec2 cDim = jpFont->CalcTextSizeA(cSize, FLT_MAX, -1.0f, ">");
			DrawCenteredText(drawList, jpFont, cSize, textCenterX - chevronOffset, rowCenterY - cDim.y * 0.5f, kColorNeonCyan, ">", scale, openT);
			DrawCenteredText(drawList, jpFont, cSize, textCenterX + chevronOffset, rowCenterY - cDim.y * 0.5f, kColorNeonCyan, "<", scale, openT);
		}

		// 8方向・太めダークアウトライン＋ドロップシャドウで3D背景からくっきり浮かび上がらせる
		ImVec2 textPos(textLeftX, rowCenterY - tSize.y * 0.5f);
		float shadowOff = 3.5f * scale;
		drawList->AddText(useFont, fontSize, ImVec2(textPos.x + shadowOff, textPos.y + shadowOff), ApplyAlpha(IM_COL32(0, 4, 10, 215), openT), rt.text);

		float outThick = (isSelected ? 3.2f : 2.6f) * scale;
		ImU32 outlineCol = ApplyAlpha(IM_COL32(2, 10, 20, 245), openT);
		for (int d = 0; d < 8; ++d)
		{
			drawList->AddText(useFont, fontSize, ImVec2(textPos.x + kOutlineDirs[d][0] * outThick, textPos.y + kOutlineDirs[d][1] * outThick), outlineCol, rt.text);
		}
		drawList->AddText(useFont, fontSize, textPos, ApplyAlpha(textCol, openT), rt.text);
	}

	// 画面下部ミニ操作ガイド（UIテキストエディター連動）
	ResolvedTitleText guideRt = ResolveTitleText(
		"TitleMenuGuide", "選択: W/S・上下   決定: SPACE / A   戻る: ESC / B",
		jpFont, 14.0f, kColorMutedText, 640.0f, 673.0f, scale);
	ImVec2 gSize = guideRt.font->CalcTextSizeA(guideRt.fontSize, FLT_MAX, -1.0f, guideRt.text);
	ImVec2 gPos(CalcAlignedX(viewPos.x + guideRt.position.x * scaleX, gSize.x, guideRt.align), viewPos.y + guideRt.position.y * scaleY);
	float go = 1.8f * scale;
	drawList->AddText(guideRt.font, guideRt.fontSize, ImVec2(gPos.x + go, gPos.y + go), ApplyAlpha(kColorShadow, openT), guideRt.text);
	drawList->AddText(guideRt.font, guideRt.fontSize, gPos, ApplyAlpha(guideRt.color, openT), guideRt.text);
}

void TitleMenuUI::DrawSubPanel(ImDrawList* drawList, const ImVec2& viewPos, float screenW, float screenH, float scale, float subT, ImFont* jpFont, ImFont* jpLargeFont) const
{
	// 背面を軽く暗く落として見やすくする
	uint8_t dimAlpha = static_cast<uint8_t>(120.0f * subT);
	drawList->AddRectFilled(viewPos, ImVec2(viewPos.x + screenW, viewPos.y + screenH), IM_COL32(2, 10, 18, dimAlpha));

	float centerX = viewPos.x + screenW * 0.5f;
	float slideY = (1.0f - subT) * 26.0f * scale;
	float panelW = 680.0f * scale;
	float panelH = 340.0f * scale;
	float panelTop = viewPos.y + screenH * 0.44f + slideY;
	ImVec2 panelMin(centerX - panelW * 0.5f, panelTop);
	ImVec2 panelMax(centerX + panelW * 0.5f, panelTop + panelH);

	drawList->AddRectFilled(panelMin, panelMax, ApplyAlpha(kColorSubPanelFill, subT), 8.0f * scale);

	// 内部グリッド装飾
	float gridStep = 36.0f * scale;
	for (float y = panelMin.y + gridStep; y < panelMax.y; y += gridStep)
	{
		drawList->AddLine(ImVec2(panelMin.x, y), ImVec2(panelMax.x, y), ApplyAlpha(kColorGridLine, subT), 1.0f);
	}
	for (float x = panelMin.x + gridStep; x < panelMax.x; x += gridStep)
	{
		drawList->AddLine(ImVec2(x, panelMin.y), ImVec2(x, panelMax.y), ApplyAlpha(kColorGridLine, subT), 1.0f);
	}

	drawList->AddRect(panelMin, panelMax, ApplyAlpha(kColorNeonCyanSoft, subT), 8.0f * scale, 0, 1.8f * scale);
	DrawCornerBrackets(drawList, panelMin, panelMax, 18.0f * scale, 3.0f * scale, ApplyAlpha(kColorNeonCyan, subT));

	const char* titleText = "";
	const char* subTitleText = "";
	switch (displaySubPanel_)
	{
	case SubPanel::kTutorial:
		titleText = "チュートリアル";
		subTitleText = "TUTORIAL";
		break;
	case SubPanel::kSettings:
		titleText = "設定";
		subTitleText = "SETTINGS";
		break;
	case SubPanel::kCredits:
		titleText = "クレジット";
		subTitleText = "CREDITS";
		break;
	default:
		break;
	}

	// ヘッダー見出し＋区切り線
	DrawCenteredText(drawList, jpLargeFont, 34.0f * scale, centerX, panelMin.y + 24.0f * scale, kColorWhite, titleText, scale, subT);
	DrawCenteredText(drawList, jpFont, 14.0f * scale, centerX, panelMin.y + 66.0f * scale, kColorNeonCyan, subTitleText, scale, subT);
	drawList->AddLine(
		ImVec2(panelMin.x + 48.0f * scale, panelMin.y + 92.0f * scale),
		ImVec2(panelMax.x - 48.0f * scale, panelMin.y + 92.0f * scale),
		ApplyAlpha(kColorNeonCyanSoft, subT), 1.5f * scale);

	// 準備中（がわ）プレースホルダー表示
	DrawCenteredText(drawList, jpFont, 22.0f * scale, centerX, panelMin.y + 165.0f * scale, kColorSilver, "準備中 (COMING SOON)", scale, subT);
	DrawCenteredText(drawList, jpFont, 15.0f * scale, centerX, panelMin.y + 205.0f * scale, kColorMutedText, "この項目の中身は今後実装予定です", scale, subT);

	// 下部戻るガイド（UIテキストエディター連動）
	float scaleX = screenW / 1280.0f;
	float scaleY = screenH / 720.0f;
	ResolvedTitleText subGuideRt = ResolveTitleText(
		"TitleSubGuide", "[ESC / B / SPACE / A] メニューへ戻る",
		jpFont, 15.0f, kColorGold, 640.0f, 618.0f, scale);
	ImVec2 sgSize = subGuideRt.font->CalcTextSizeA(subGuideRt.fontSize, FLT_MAX, -1.0f, subGuideRt.text);
	ImVec2 sgPos(CalcAlignedX(viewPos.x + subGuideRt.position.x * scaleX, sgSize.x, subGuideRt.align), viewPos.y + subGuideRt.position.y * scaleY + slideY);
	float sgo = 1.5f * scale;
	drawList->AddText(subGuideRt.font, subGuideRt.fontSize, ImVec2(sgPos.x + sgo, sgPos.y + sgo), ApplyAlpha(kColorShadow, subT), subGuideRt.text);
	drawList->AddText(subGuideRt.font, subGuideRt.fontSize, sgPos, ApplyAlpha(subGuideRt.color, subT), subGuideRt.text);
}

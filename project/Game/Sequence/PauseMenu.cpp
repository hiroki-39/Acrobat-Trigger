#define NOMINMAX
#include "PauseMenu.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include "KHEngine/Input/Input.h"
#include "KHEngine/Sound/Core/SoundManager.h"
#include "KHEngine/Scene/SceneManager.h"
#include "KHEngine/Debug/Imgui/ImGuiManager.h"
#include "KHEngine/UI/UITextManager.h"
#include "externals/imgui/imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace KHEngine;

namespace
{
	// アニメーション・イージング定数
	constexpr float kOpenDuration = 0.24f;
	constexpr float kCloseDuration = 0.18f;
	constexpr float kSubPanelDuration = 0.20f;
	constexpr float kSelectedScaleTarget = 1.24f;
	constexpr float kUnselectedScaleTarget = 1.0f;
	constexpr float kScaleLerpSpeed = 16.0f;
	constexpr float kStickDeadzone = 0.55f;

	// 左サイドバー形状比率（右端が上から下へ斜めにカットされた台形）
	constexpr float kLeftPanelTopWidthRatio = 0.39f;
	constexpr float kLeftPanelBottomWidthRatio = 0.27f;
	constexpr float kGridSpacing = 36.0f;

	// 音量調整ステップ
	constexpr float kVolumeStep = 0.10f;
	constexpr float kBgmMaxVolume = 0.25f; // ゲーム本編の基準BGM音量(0.125f)を50%相当として調整しやすくする
	constexpr int kVolumeSegments = 10;

	// サイバー世界観カラーパレット
	constexpr float kBackdropMaxAlpha = 165.0f; // 右側背景の暗転アルファ（0〜255）
	const ImU32 kColorPanelFill = IM_COL32(5, 16, 26, 232);
	const ImU32 kColorSubPanelFill = IM_COL32(6, 20, 32, 228);
	const ImU32 kColorGridLine = IM_COL32(0, 210, 220, 20);
	const ImU32 kColorNeonCyan = IM_COL32(0, 235, 245, 255);
	const ImU32 kColorNeonCyanGlow = IM_COL32(0, 215, 240, 75);
	const ImU32 kColorNeonCyanSoft = IM_COL32(0, 220, 230, 145);
	const ImU32 kColorGold = IM_COL32(255, 230, 65, 255);
	const ImU32 kColorGoldBg = IM_COL32(255, 215, 40, 38);
	const ImU32 kColorWhite = IM_COL32(245, 252, 255, 255);
	const ImU32 kColorSilver = IM_COL32(175, 205, 220, 210);
	const ImU32 kColorMutedText = IM_COL32(125, 165, 185, 180);
	const ImU32 kColorBadgeBg = IM_COL32(12, 42, 58, 220);
	const ImU32 kColorShadow = IM_COL32(0, 0, 0, 220);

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

	void DrawTextWithShadow(ImDrawList* drawList, ImFont* font, float size, const ImVec2& pos, ImU32 col, const char* text, float scale)
	{
		float o = 1.5f * scale;
		drawList->AddText(font, size, ImVec2(pos.x + o, pos.y + o), kColorShadow, text);
		drawList->AddText(font, size, pos, col, text);
	}

	void DrawCenteredText(ImDrawList* drawList, ImFont* font, float size, float centerX, float y, ImU32 col, const char* text, float scale, bool withShadow = true)
	{
		ImVec2 tSize = font->CalcTextSizeA(size, FLT_MAX, -1.0f, text);
		ImVec2 pos(centerX - tSize.x * 0.5f, y);
		if (withShadow)
		{
			DrawTextWithShadow(drawList, font, size, pos, col, text, scale);
		}
		else
		{
			drawList->AddText(font, size, pos, col, text);
		}
	}

	void DrawCornerBrackets(ImDrawList* drawList, const ImVec2& minPt, const ImVec2& maxPt, float cornerLen, float thick, ImU32 col)
	{
		// 左上
		drawList->AddLine(minPt, ImVec2(minPt.x + cornerLen, minPt.y), col, thick);
		drawList->AddLine(minPt, ImVec2(minPt.x, minPt.y + cornerLen), col, thick);
		// 右上
		drawList->AddLine(ImVec2(maxPt.x, minPt.y), ImVec2(maxPt.x - cornerLen, minPt.y), col, thick);
		drawList->AddLine(ImVec2(maxPt.x, minPt.y), ImVec2(maxPt.x, minPt.y + cornerLen), col, thick);
		// 左下
		drawList->AddLine(ImVec2(minPt.x, maxPt.y), ImVec2(minPt.x + cornerLen, maxPt.y), col, thick);
		drawList->AddLine(ImVec2(minPt.x, maxPt.y), ImVec2(minPt.x, maxPt.y - cornerLen), col, thick);
		// 右下
		drawList->AddLine(maxPt, ImVec2(maxPt.x - cornerLen, maxPt.y), col, thick);
		drawList->AddLine(maxPt, ImVec2(maxPt.x, maxPt.y - cornerLen), col, thick);
	}

	ImU32 ToImU32(const Vector4& c)
	{
		return IM_COL32(
			static_cast<int>(std::clamp(c.x, 0.0f, 1.0f) * 255.0f),
			static_cast<int>(std::clamp(c.y, 0.0f, 1.0f) * 255.0f),
			static_cast<int>(std::clamp(c.z, 0.0f, 1.0f) * 255.0f),
			static_cast<int>(std::clamp(c.w, 0.0f, 1.0f) * 255.0f)
		);
	}

	struct ResolvedText
	{
		const char* text = "";
		ImFont* font = nullptr;
		float fontSize = 24.0f;
		ImU32 color = IM_COL32(255, 255, 255, 255);
		Vector2 position = { 0.0f, 0.0f }; // 1280x720 基準座標
		UITextAlign align = UITextAlign::kCenter;
	};

	/// <summary>
	/// UITextManager から指定IDの文言・フォント・サイズ・色・座標・揃えを取得（未登録時は既定値へフォールバック）
	/// </summary>
	ResolvedText ResolvePauseText(const char* id, const char* fallbackText, ImFont* fallbackFont, float fallbackSize, ImU32 fallbackColor, float fallbackPosX, float fallbackPosY, float scale, bool overrideColor = false, ImU32 forcedColor = 0)
	{
		ResolvedText out{ fallbackText, fallbackFont, fallbackSize * scale, overrideColor ? forcedColor : fallbackColor, { fallbackPosX, fallbackPosY }, UITextAlign::kCenter };
		auto* textMgr = UITextManager::GetInstance();
		const UITextItem* item = textMgr ? textMgr->GetTextItem(id, "GAMEPLAY") : nullptr;
		if (!item)
		{
			return out;
		}
		if (!item->text.empty())
		{
			out.text = item->text.c_str();
		}
		if (auto* imguiMgr = EngineServices::GetInstance()->GetImGuiManager())
		{
			if (ImFont* f = imguiMgr->GetFont(item->fontType))
			{
				out.font = f;
			}
		}
		out.fontSize = item->fontSize * scale;
		out.position = item->position;
		out.align = item->align;
		if (!overrideColor)
		{
			out.color = ToImU32(item->color);
		}
		return out;
	}

	/// <summary>
	/// 揃え方向（左・中央・右）に応じて描画開始X座標を計算する
	/// </summary>
	float CalcAlignedX(float anchorX, float textWidth, UITextAlign align)
	{
		switch (align)
		{
		case UITextAlign::kCenter:
			return anchorX - textWidth * 0.5f;
		case UITextAlign::kRight:
			return anchorX - textWidth;
		case UITextAlign::kLeft:
		default:
			return anchorX;
		}
	}

	void DrawAlignedText(ImDrawList* drawList, ImFont* font, float size, float anchorX, float y, UITextAlign align, ImU32 col, const char* text, float scale, bool withShadow = true)
	{
		ImVec2 tSize = font->CalcTextSizeA(size, FLT_MAX, -1.0f, text);
		ImVec2 pos(CalcAlignedX(anchorX, tSize.x, align), y);
		if (withShadow)
		{
			DrawTextWithShadow(drawList, font, size, pos, col, text, scale);
		}
		else
		{
			drawList->AddText(font, size, pos, col, text);
		}
	}
} // namespace

void PauseMenu::RegisterDefaultTexts()
{
	auto* textMgr = UITextManager::GetInstance();
	if (!textMgr)
	{
		return;
	}

	auto registerIfMissing = [&](const char* id, const char* group, const char* text, float posX, float posY, float fontSize, ImGuiManager::FontType fontType, const Vector4& color, UITextAlign align = UITextAlign::kCenter) {
		if (textMgr->HasTextItem(id, "GAMEPLAY"))
		{
			return;
		}
		UITextItem item;
		item.id = id;
		item.group = group;
		item.text = text;
		item.position = { posX, posY };
		item.fontSize = fontSize;
		item.fontType = fontType;
		item.color = color;
		item.align = align;
		item.isVisible = false; // 専用シーケンス側でアニメーション付き描画するため通常HUD描画からは除外
		textMgr->RegisterText(item, "GAMEPLAY");
	};

	// ポーズメニュー用テキスト（ポーズメニューフォルダ）
	registerIfMissing("PauseTitle",         "ポーズメニュー", "ポーズ",                                                                     215.0f,  80.0f, 46.0f, ImGuiManager::FontType::kJapaneseMplusLarge, { 0.96f, 0.99f, 1.0f, 1.0f });
	registerIfMissing("PauseSubTitle",      "ポーズメニュー", "// SYSTEM PAUSE",                                                            215.0f, 134.0f, 13.0f, ImGuiManager::FontType::kJapaneseMplus,    { 0.0f, 0.86f, 0.90f, 0.57f });
	registerIfMissing("PauseItemResume",    "ポーズメニュー", "戻る",                                                                       215.0f, 245.0f, 27.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.96f, 0.99f, 1.0f, 1.0f });
	registerIfMissing("PauseItemControls",  "ポーズメニュー", "操作説明",                                                                   215.0f, 311.0f, 27.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.96f, 0.99f, 1.0f, 1.0f });
	registerIfMissing("PauseItemSettings",  "ポーズメニュー", "設定",                                                                       215.0f, 377.0f, 27.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.96f, 0.99f, 1.0f, 1.0f });
	registerIfMissing("PauseItemTitle",     "ポーズメニュー", "タイトルへ",                                                                 215.0f, 443.0f, 27.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.96f, 0.99f, 1.0f, 1.0f });
	registerIfMissing("PauseGuideMain",     "ポーズメニュー", "決定: SPACE / A   戻る: ESC / B",                                            205.0f, 678.0f, 12.5f, ImGuiManager::FontType::kJapaneseMplus,      { 0.49f, 0.65f, 0.73f, 0.71f });
	registerIfMissing("PauseGuideSettings", "ポーズメニュー", "[上下] 項目選択   [左右] 音量調整   [SPACE / A] ミュート切替   [ESC / B] 戻る", 876.0f, 575.0f, 13.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.49f, 0.65f, 0.73f, 0.71f });
	registerIfMissing("PauseGuideBack",     "ポーズメニュー", "[ESC / B] 戻る",                                                             876.0f, 575.0f, 13.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.49f, 0.65f, 0.73f, 0.71f });
	registerIfMissing("PauseConfirmTitle",  "ポーズメニュー", "タイトル画面へ戻りますか？",                                                 876.0f, 300.0f, 24.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.96f, 0.99f, 1.0f, 1.0f });
	registerIfMissing("PauseConfirmSub",    "ポーズメニュー", "現在の進行状況はリセットされます",                                           876.0f, 338.0f, 15.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.49f, 0.65f, 0.73f, 0.71f });
	registerIfMissing("PauseConfirmNo",     "ポーズメニュー", "いいえ",                                                                     780.0f, 390.0f, 22.0f, ImGuiManager::FontType::kJapaneseMplus,      { 0.0f, 0.92f, 0.96f, 1.0f });
	registerIfMissing("PauseConfirmYes",    "ポーズメニュー", "はい",                                                                       972.0f, 390.0f, 22.0f, ImGuiManager::FontType::kJapaneseMplus,      { 1.0f, 0.90f, 0.25f, 1.0f });

	// 小さいガイドテキスト類も起動直後からエディタ一覧に表示されるよう事前登録
	registerIfMissing("CutsceneSkip",       "開始演出",       "[SPACE] SKIP",                                                              1140.0f, 620.0f, 16.0f, ImGuiManager::FontType::kJapaneseMplus,    { 0.78f, 0.78f, 0.78f, 0.71f }, UITextAlign::kLeft);
	registerIfMissing("GameOverNavGuide",   "ゲームオーバー", "[W / S] SELECT      [SPACE] DECIDE",                                         640.0f, 576.0f, 17.0f, ImGuiManager::FontType::kJapaneseMplus,    { 0.43f, 0.86f, 0.96f, 0.86f }, UITextAlign::kCenter);
}

void PauseMenu::SetPaused(bool paused)
{
	if (paused)
	{
		animState_ = AnimState::kOpen;
		openProgress_ = 1.0f;
		selectedOption_ = Option::kResume;
		activeSubPanel_ = SubPanel::kNone;
		displaySubPanel_ = SubPanel::kNone;
		subPanelProgress_ = 0.0f;
		itemScale_ = { kSelectedScaleTarget, 1.0f, 1.0f, 1.0f };
	}
	else
	{
		animState_ = AnimState::kClosed;
		openProgress_ = 0.0f;
		activeSubPanel_ = SubPanel::kNone;
		displaySubPanel_ = SubPanel::kNone;
		subPanelProgress_ = 0.0f;
	}
}

void PauseMenu::Toggle()
{
	if (animState_ == AnimState::kClosed || animState_ == AnimState::kClosing)
	{
		animState_ = AnimState::kOpening;
		selectedOption_ = Option::kResume;
		activeSubPanel_ = SubPanel::kNone;
		displaySubPanel_ = SubPanel::kNone;
		subPanelProgress_ = 0.0f;
		confirmTitleYes_ = false;
		prevStickUp_ = prevStickDown_ = prevStickLeft_ = prevStickRight_ = false;
		SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.65f);
	}
	else
	{
		// 右側詳細パネル表示中の ESC / START はまず右パネルを閉じて左メニューへ戻る
		if (activeSubPanel_ != SubPanel::kNone)
		{
			CloseSubPanel();
		}
		else
		{
			BeginClose(true);
		}
	}
}

void PauseMenu::BeginClose(bool playCancelSe)
{
	if (animState_ == AnimState::kClosing || animState_ == AnimState::kClosed)
	{
		return;
	}
	animState_ = AnimState::kClosing;
	activeSubPanel_ = SubPanel::kNone;
	if (playCancelSe)
	{
		SoundManager::GetInstance()->PlaySE("Cancel_button.mp3", 0.65f);
	}
}

void PauseMenu::CloseSubPanel()
{
	if (activeSubPanel_ != SubPanel::kNone)
	{
		activeSubPanel_ = SubPanel::kNone;
		SoundManager::GetInstance()->PlaySE("Cancel_button.mp3", 0.65f);
	}
}

void PauseMenu::Update(float dt, SceneManager* sceneManager)
{
	if (animState_ == AnimState::kClosed)
	{
		return;
	}

	float safeDt = std::clamp(dt, 0.0f, 0.05f);
	pulseTimer_ += safeDt;

	// 左サイドバーの開閉イージング進行
	if (animState_ == AnimState::kOpening)
	{
		openProgress_ += safeDt / kOpenDuration;
		if (openProgress_ >= 1.0f)
		{
			openProgress_ = 1.0f;
			animState_ = AnimState::kOpen;
		}
	}
	else if (animState_ == AnimState::kClosing)
	{
		openProgress_ -= safeDt / kCloseDuration;
		if (openProgress_ <= 0.0f)
		{
			openProgress_ = 0.0f;
			subPanelProgress_ = 0.0f;
			displaySubPanel_ = SubPanel::kNone;
			animState_ = AnimState::kClosed;
			return;
		}
	}

	// 右側詳細パネルのスライド進行
	if (activeSubPanel_ != SubPanel::kNone)
	{
		displaySubPanel_ = activeSubPanel_;
		subPanelProgress_ = (std::min)(1.0f, subPanelProgress_ + safeDt / kSubPanelDuration);
	}
	else
	{
		subPanelProgress_ = (std::max)(0.0f, subPanelProgress_ - safeDt / kSubPanelDuration);
		if (subPanelProgress_ <= 0.0f)
		{
			displaySubPanel_ = SubPanel::kNone;
		}
	}

	// 選択中項目の文字拡大アニメーション補間
	float scaleLerp = std::clamp(safeDt * kScaleLerpSpeed, 0.0f, 1.0f);
	for (size_t i = 0; i < itemScale_.size(); ++i)
	{
		float target = (static_cast<size_t>(selectedOption_) == i) ? kSelectedScaleTarget : kUnselectedScaleTarget;
		itemScale_[i] += (target - itemScale_[i]) * scaleLerp;
	}

	// 閉じアニメーション中またはシーン遷移中は入力を受け付けない
	if (animState_ == AnimState::kClosing)
	{
		return;
	}
	if (sceneManager && sceneManager->IsTransitioning())
	{
		return;
	}

	auto input = EngineServices::GetInstance()->GetInput();
	if (!input)
	{
		return;
	}

	// 左スティックのエッジ検出
	float lx = input->GetPadLeftStickX();
	float ly = input->GetPadLeftStickY();
	bool curStickUp = (ly > kStickDeadzone);
	bool curStickDown = (ly < -kStickDeadzone);
	bool curStickRight = (lx > kStickDeadzone);
	bool curStickLeft = (lx < -kStickDeadzone);

	bool stickUpTrig = curStickUp && !prevStickUp_;
	bool stickDownTrig = curStickDown && !prevStickDown_;
	bool stickLeftTrig = curStickLeft && !prevStickLeft_;
	bool stickRightTrig = curStickRight && !prevStickRight_;

	prevStickUp_ = curStickUp;
	prevStickDown_ = curStickDown;
	prevStickLeft_ = curStickLeft;
	prevStickRight_ = curStickRight;

	// 共通入力（キーボード＋ゲームパッド統一）
	bool up = input->TriggerKey(DIK_W) || input->TriggerKey(DIK_UP) || input->TriggerPadButton(XINPUT_GAMEPAD_DPAD_UP) || stickUpTrig;
	bool down = input->TriggerKey(DIK_S) || input->TriggerKey(DIK_DOWN) || input->TriggerPadButton(XINPUT_GAMEPAD_DPAD_DOWN) || stickDownTrig;
	bool left = input->TriggerKey(DIK_A) || input->TriggerKey(DIK_LEFT) || input->TriggerPadButton(XINPUT_GAMEPAD_DPAD_LEFT) || stickLeftTrig;
	bool right = input->TriggerKey(DIK_D) || input->TriggerKey(DIK_RIGHT) || input->TriggerPadButton(XINPUT_GAMEPAD_DPAD_RIGHT) || stickRightTrig;
	bool decide = input->TriggerKey(DIK_SPACE) || input->TriggerKey(DIK_RETURN) || input->TriggerPadButton(XINPUT_GAMEPAD_A);
	// Bボタンはキャンセル（ESCキーは GamePlayScene 経由で Toggle() を呼ぶ）
	bool cancel = input->TriggerPadButton(XINPUT_GAMEPAD_B);

	switch (activeSubPanel_)
	{
	case SubPanel::kNone:
		UpdateMainMenuInput(up, down, decide, cancel);
		break;
	case SubPanel::kControls:
		if (cancel || decide)
		{
			CloseSubPanel();
		}
		break;
	case SubPanel::kSettings:
		UpdateSettingsInput(up, down, left, right, decide, cancel);
		break;
	case SubPanel::kTitleConfirm:
		UpdateTitleConfirmInput(up, down, left, right, decide, cancel, sceneManager);
		break;
	}
}

void PauseMenu::UpdateMainMenuInput(bool up, bool down, bool decide, bool cancel)
{
	constexpr int kCount = static_cast<int>(Option::kCount);
	if (up)
	{
		int opt = (static_cast<int>(selectedOption_) - 1 + kCount) % kCount;
		selectedOption_ = static_cast<Option>(opt);
		SoundManager::GetInstance()->PlaySE("select.mp3", 0.6f);
	}
	else if (down)
	{
		int opt = (static_cast<int>(selectedOption_) + 1) % kCount;
		selectedOption_ = static_cast<Option>(opt);
		SoundManager::GetInstance()->PlaySE("select.mp3", 0.6f);
	}

	if (decide)
	{
		switch (selectedOption_)
		{
		case Option::kResume:
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.7f);
			BeginClose(false);
			break;
		case Option::kControls:
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.7f);
			activeSubPanel_ = SubPanel::kControls;
			break;
		case Option::kSettings:
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.7f);
			selectedSettingsRow_ = SettingsRow::kMasterVolume;
			activeSubPanel_ = SubPanel::kSettings;
			break;
		case Option::kTitle:
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.7f);
			confirmTitleYes_ = false; // デフォルトは「いいえ」で誤操作防止
			activeSubPanel_ = SubPanel::kTitleConfirm;
			break;
		default:
			break;
		}
	}
	else if (cancel)
	{
		BeginClose(true);
	}
}

void PauseMenu::UpdateSettingsInput(bool up, bool down, bool left, bool right, bool decide, bool cancel)
{
	if (cancel)
	{
		CloseSubPanel();
		return;
	}

	constexpr int kRowCount = static_cast<int>(SettingsRow::kCount);
	if (up)
	{
		int row = (static_cast<int>(selectedSettingsRow_) - 1 + kRowCount) % kRowCount;
		selectedSettingsRow_ = static_cast<SettingsRow>(row);
		SoundManager::GetInstance()->PlaySE("select.mp3", 0.6f);
	}
	else if (down)
	{
		int row = (static_cast<int>(selectedSettingsRow_) + 1) % kRowCount;
		selectedSettingsRow_ = static_cast<SettingsRow>(row);
		SoundManager::GetInstance()->PlaySE("select.mp3", 0.6f);
	}

	auto* sm = SoundManager::GetInstance();
	if (!sm)
	{
		return;
	}

	float delta = right ? kVolumeStep : (left ? -kVolumeStep : 0.0f);
	if (delta != 0.0f)
	{
		switch (selectedSettingsRow_)
		{
		case SettingsRow::kMasterVolume:
		{
			float v = std::clamp(std::round((sm->GetMasterVolume() + delta) * 10.0f) * 0.1f, 0.0f, 1.0f);
			sm->SetMasterMute(false);
			sm->SetMasterVolume(v);
			break;
		}
		case SettingsRow::kBgmVolume:
		{
			float ratio = std::clamp(sm->GetBGMVolume() / kBgmMaxVolume, 0.0f, 1.0f);
			float nextRatio = std::clamp(std::round((ratio + delta) * 10.0f) * 0.1f, 0.0f, 1.0f);
			sm->SetBGMMute(false);
			sm->SetBGMVolume(nextRatio * kBgmMaxVolume);
			break;
		}
		case SettingsRow::kSeVolume:
		{
			float v = std::clamp(std::round((sm->GetSEVolume() + delta) * 10.0f) * 0.1f, 0.0f, 1.0f);
			sm->SetSEMute(false);
			sm->SetSEVolume(v);
			break;
		}
		default:
			break;
		}
		sm->PlaySE("select.mp3", 0.65f);
	}
	else if (decide)
	{
		// 決定ボタンで選択中チャンネルのミュートON/OFF切替
		switch (selectedSettingsRow_)
		{
		case SettingsRow::kMasterVolume:
			sm->ToggleMasterMute();
			break;
		case SettingsRow::kBgmVolume:
			sm->ToggleBGMMute();
			break;
		case SettingsRow::kSeVolume:
			sm->ToggleSEMute();
			break;
		default:
			break;
		}
		sm->PlaySE("select_button.mp3", 0.65f);
	}
}

void PauseMenu::UpdateTitleConfirmInput(bool up, bool down, bool left, bool right, bool decide, bool cancel, SceneManager* sceneManager)
{
	if (cancel)
	{
		CloseSubPanel();
		return;
	}

	if (left || right || up || down)
	{
		confirmTitleYes_ = !confirmTitleYes_;
		SoundManager::GetInstance()->PlaySE("select.mp3", 0.6f);
	}

	if (decide)
	{
		if (confirmTitleYes_)
		{
			SoundManager::GetInstance()->PlaySE("select_button.mp3", 0.75f);
			SoundManager::GetInstance()->StopBGM();
			SetPaused(false);
			if (sceneManager)
			{
				sceneManager->ChangeScene("TITLE", 0.6f);
			}
		}
		else
		{
			CloseSubPanel();
		}
	}
}

void PauseMenu::DrawUI()
{
#ifdef USE_IMGUI
	if (animState_ == AnimState::kClosed)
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
	if (scale < 0.35f)
	{
		scale = 0.35f;
	}

	auto* imguiManager = EngineServices::GetInstance()->GetImGuiManager();
	ImFont* jpFont = imguiManager ? imguiManager->GetFont(ImGuiManager::FontType::kJapaneseMplus) : ImGui::GetFont();
	ImFont* jpLargeFont = imguiManager ? imguiManager->GetFont(ImGuiManager::FontType::kJapaneseMplusLarge) : jpFont;
	ImFont* enFont = imguiManager ? imguiManager->GetFont(ImGuiManager::FontType::kJapaneseMplus) : jpFont;
	if (!jpFont) jpFont = ImGui::GetFont();
	if (!jpLargeFont) jpLargeFont = jpFont;
	if (!enFont) enFont = jpFont;

	float slideT = (animState_ == AnimState::kClosing) ? (1.0f - EaseInCubic(1.0f - openProgress_)) : EaseOutCubic(openProgress_);
	float subSlideT = (activeSubPanel_ != SubPanel::kNone) ? EaseOutCubic(subPanelProgress_) : (1.0f - EaseInCubic(1.0f - subPanelProgress_));

	drawList->PushClipRect(viewPos, ImVec2(viewPos.x + screenW, viewPos.y + screenH), true);

	// 1. 右側ゲーム画面を少し暗く落とすオーバーレイ
	uint8_t dimAlpha = static_cast<uint8_t>(kBackdropMaxAlpha * slideT);
	drawList->AddRectFilled(viewPos, ImVec2(viewPos.x + screenW, viewPos.y + screenH), IM_COL32(2, 10, 18, dimAlpha));

	// 2. 右側詳細パネル（左サイドバーより奥側レイヤーに配置し、左斜辺の下から出てくる印象に）
	if (displaySubPanel_ != SubPanel::kNone && subSlideT > 0.01f)
	{
		DrawRightSubPanel(drawList, viewPos, screenW, screenH, scale, subSlideT, jpFont, jpLargeFont, enFont);
	}

	// 3. 左側斜めカットサイドバー
	DrawLeftSidebar(drawList, viewPos, screenW, screenH, scale, slideT, jpFont, jpLargeFont, enFont);

	drawList->PopClipRect();
#endif
}

void PauseMenu::DrawLeftSidebar(ImDrawList* drawList, const ImVec2& viewPos, float screenW, float screenH, float scale, float slideT, ImFont* jpFont, ImFont* jpLargeFont, ImFont* enFont) const
{
	float topW = screenW * kLeftPanelTopWidthRatio;
	float botW = screenW * kLeftPanelBottomWidthRatio;
	float slideOffset = -(topW + 30.0f * scale) * (1.0f - slideT);

	ImVec2 pTL(viewPos.x + slideOffset, viewPos.y);
	ImVec2 pTR(viewPos.x + topW + slideOffset, viewPos.y);
	ImVec2 pBR(viewPos.x + botW + slideOffset, viewPos.y + screenH);
	ImVec2 pBL(viewPos.x + slideOffset, viewPos.y + screenH);

	// 1. 斜めカット台形ベース（ディープサイバーダーク）
	drawList->AddQuadFilled(pTL, pTR, pBR, pBL, kColorPanelFill);

	// 2. パネル内部のサイバーグリッド装飾（斜め境界内に収まるよう計算）
	float gridStep = kGridSpacing * scale;
	for (float y = gridStep; y < screenH; y += gridStep)
	{
		float t = y / screenH;
		float rightX = pTR.x + (pBR.x - pTR.x) * t;
		drawList->AddLine(ImVec2(pTL.x, viewPos.y + y), ImVec2(rightX, viewPos.y + y), kColorGridLine, 1.0f);
	}
	for (float x = gridStep; x < topW; x += gridStep)
	{
		float worldX = pTL.x + x;
		float bottomY = viewPos.y + screenH;
		if (x > botW)
		{
			float ratio = (topW - x) / (std::max)(1.0f, topW - botW);
			bottomY = viewPos.y + screenH * ratio;
		}
		drawList->AddLine(ImVec2(worldX, viewPos.y), ImVec2(worldX, bottomY), kColorGridLine, 1.0f);
	}

	// 3. 右斜辺のネオンシアン発光エッジ（3層：グロー＋メイン＋内側サブライン）
	drawList->AddLine(pTR, pBR, kColorNeonCyanGlow, 9.0f * scale);
	drawList->AddLine(pTR, pBR, kColorNeonCyan, 2.8f * scale);
	float innerShift = 8.0f * scale;
	drawList->AddLine(ImVec2(pTR.x - innerShift, pTR.y), ImVec2(pBR.x - innerShift, pBR.y), kColorNeonCyanSoft, 1.2f * scale);

	float scaleX = screenW / 1280.0f;
	float scaleY = screenH / 720.0f;

	// 4. ヘッダー「ポーズ」（エディタ座標 + スライドオフセット連動）
	ResolvedText titleRt = ResolvePauseText("PauseTitle", "ポーズ", jpLargeFont, 46.0f, kColorWhite, 214.0f, 79.0f, scale);
	float titleX = viewPos.x + titleRt.position.x * scaleX + slideOffset;
	float titleY = viewPos.y + titleRt.position.y * scaleY;
	DrawAlignedText(drawList, titleRt.font, titleRt.fontSize, titleX, titleY, titleRt.align, titleRt.color, titleRt.text, scale, true);

	ResolvedText subRt = ResolvePauseText("PauseSubTitle", "// SYSTEM PAUSE", enFont, 13.0f, kColorNeonCyanSoft, 214.0f, 133.0f, scale);
	float subX = viewPos.x + subRt.position.x * scaleX + slideOffset;
	float subTitleY = viewPos.y + subRt.position.y * scaleY;
	DrawAlignedText(drawList, subRt.font, subRt.fontSize, subX, subTitleY, subRt.align, subRt.color, subRt.text, scale, false);

	// タイトル下アクセントライン（サブタイトル位置に追従）
	float lineY = subTitleY + 24.0f * scale;
	float lineHalfW = 95.0f * scale;
	drawList->AddLine(ImVec2(subX - lineHalfW, lineY), ImVec2(subX + lineHalfW, lineY), kColorNeonCyanSoft, 1.5f * scale);

	// 5. メニュー4項目（選択中の文字を拡大して強調・エディタ座標連動）
	const char* itemIds[static_cast<size_t>(Option::kCount)] = {
		"PauseItemResume",
		"PauseItemControls",
		"PauseItemSettings",
		"PauseItemTitle"
	};
	const char* labels[static_cast<size_t>(Option::kCount)] = {
		"戻る",
		"操作説明",
		"設定",
		"タイトルへ"
	};

	bool isSubFocused = (activeSubPanel_ != SubPanel::kNone);
	float pulse = 0.5f + 0.5f * std::sinf(pulseTimer_ * 5.0f);

	for (size_t i = 0; i < static_cast<size_t>(Option::kCount); ++i)
	{
		bool isSelected = (static_cast<size_t>(selectedOption_) == i);
		float fallbackY = 245.0f + static_cast<float>(i) * 66.0f;
		ResolvedText itemRt = ResolvePauseText(itemIds[i], labels[i], jpFont, 27.0f, kColorWhite, 214.0f, fallbackY, scale);
		float itemAnchorX = viewPos.x + itemRt.position.x * scaleX + slideOffset;
		float itemCenterY = viewPos.y + itemRt.position.y * scaleY;
		float fontSize = itemRt.fontSize * itemScale_[i];
		ImVec2 tSize = itemRt.font->CalcTextSizeA(fontSize, FLT_MAX, -1.0f, itemRt.text);
		ImVec2 textPos(CalcAlignedX(itemAnchorX, tSize.x, itemRt.align), itemCenterY - tSize.y * 0.5f);

		if (isSelected)
		{
			// 選択中ハイライト帯（項目のY座標に追従）
			float barHalfH = 22.0f * scale;
			float barLeft = pTL.x + 18.0f * scale;
			float yRatio = std::clamp((itemCenterY - viewPos.y) / screenH, 0.0f, 1.0f);
			float barRight = (pTR.x + (pBR.x - pTR.x) * yRatio) - 22.0f * scale;
			float skew = 10.0f * scale;

			ImU32 bgCol = isSubFocused ? kColorGoldBg : IM_COL32(0, 225, 240, static_cast<int>(36 + 18 * pulse));
			ImU32 accentCol = isSubFocused ? kColorGold : kColorNeonCyan;

			ImVec2 qTL(barLeft + skew, itemCenterY - barHalfH);
			ImVec2 qTR(barRight + skew, itemCenterY - barHalfH);
			ImVec2 qBR(barRight - skew, itemCenterY + barHalfH);
			ImVec2 qBL(barLeft - skew, itemCenterY + barHalfH);
			drawList->AddQuadFilled(qTL, qTR, qBR, qBL, bgCol);
			drawList->AddLine(qTL, qBL, accentCol, 4.0f * scale);
			drawList->AddLine(ImVec2(qTL.x, qTL.y), ImVec2(qTR.x, qTR.y), IM_COL32(0, 235, 245, 110), 1.0f * scale);
			drawList->AddLine(ImVec2(qBL.x, qBL.y), ImVec2(qBR.x, qBR.y), IM_COL32(0, 235, 245, 110), 1.0f * scale);

			ImU32 textCol = isSubFocused ? kColorGold : itemRt.color;
			DrawTextWithShadow(drawList, itemRt.font, fontSize, textPos, textCol, itemRt.text, scale);
		}
		else
		{
			ImU32 textCol = isSubFocused ? kColorMutedText : kColorSilver;
			DrawTextWithShadow(drawList, itemRt.font, fontSize, textPos, textCol, itemRt.text, scale);
		}
	}

	// 6. 左下ミニ操作ガイド（エディタ座標連動）
	ResolvedText guideRt = ResolvePauseText("PauseGuideMain", "決定: SPACE / A   戻る: ESC / B", jpFont, 12.5f, kColorMutedText, 204.0f, 678.0f, scale);
	float guideX = viewPos.x + guideRt.position.x * scaleX + slideOffset;
	float guideY = viewPos.y + guideRt.position.y * scaleY;
	DrawAlignedText(drawList, guideRt.font, guideRt.fontSize, guideX, guideY, guideRt.align, guideRt.color, guideRt.text, scale, false);
}

void PauseMenu::DrawRightSubPanel(ImDrawList* drawList, const ImVec2& viewPos, float screenW, float screenH, float scale, float subSlideT, ImFont* jpFont, ImFont* jpLargeFont, ImFont* enFont) const
{
	float slideShift = (1.0f - subSlideT) * 70.0f * scale;
	ImVec2 panelMin(viewPos.x + screenW * 0.43f + slideShift, viewPos.y + screenH * 0.14f);
	ImVec2 panelMax(viewPos.x + screenW * 0.94f + slideShift, viewPos.y + screenH * 0.84f);

	// 半透明サイバーパネル＋ネオン枠＋コーナーブラケット
	drawList->AddRectFilled(panelMin, panelMax, kColorSubPanelFill, 6.0f * scale);
	drawList->AddRect(panelMin, panelMax, kColorNeonCyanSoft, 6.0f * scale, 0, 1.8f * scale);
	DrawCornerBrackets(drawList, panelMin, panelMax, 16.0f * scale, 3.0f * scale, kColorNeonCyan);

	// タイトルヘッダー
	const char* headerTitle = "";
	const char* headerSub = "";
	switch (displaySubPanel_)
	{
	case SubPanel::kControls:
		headerTitle = "操作説明";
		headerSub = "// CONTROLS";
		break;
	case SubPanel::kSettings:
		headerTitle = "設定";
		headerSub = "// AUDIO SETTINGS";
		break;
	case SubPanel::kTitleConfirm:
		headerTitle = "タイトルへ戻る";
		headerSub = "// CONFIRMATION";
		break;
	default:
		break;
	}

	float padX = 32.0f * scale;
	float headerY = panelMin.y + 22.0f * scale;
	DrawTextWithShadow(drawList, jpLargeFont, 30.0f * scale, ImVec2(panelMin.x + padX, headerY), kColorWhite, headerTitle, scale);
	drawList->AddText(enFont, 13.0f * scale, ImVec2(panelMin.x + padX + 4.0f * scale, headerY + 34.0f * scale), kColorNeonCyanSoft, headerSub);

	float divY = headerY + 56.0f * scale;
	drawList->AddLine(ImVec2(panelMin.x + padX, divY), ImVec2(panelMax.x - padX, divY), kColorNeonCyanSoft, 1.4f * scale);

	ImVec2 contentMin(panelMin.x + padX, divY + 18.0f * scale);
	ImVec2 contentMax(panelMax.x - padX, panelMax.y - 46.0f * scale);

	switch (displaySubPanel_)
	{
	case SubPanel::kControls:
		DrawControlsContent(drawList, contentMin, contentMax, scale, jpFont, enFont);
		break;
	case SubPanel::kSettings:
		DrawSettingsContent(drawList, contentMin, contentMax, scale, jpFont, enFont);
		break;
	case SubPanel::kTitleConfirm:
		DrawTitleConfirmContent(drawList, contentMin, contentMax, scale, jpFont, enFont);
		break;
	default:
		break;
	}

	// 下部操作ヒント（エディタ座標 + スライドオフセット連動）
	float scaleX = screenW / 1280.0f;
	float scaleY = screenH / 720.0f;
	ResolvedText footerRt = (displaySubPanel_ == SubPanel::kSettings)
		? ResolvePauseText("PauseGuideSettings", "[上下] 項目選択   [左右] 音量調整   [SPACE / A] ミュート切替   [ESC / B] 戻る", jpFont, 13.0f, kColorMutedText, 877.0f, 575.0f, scale)
		: ResolvePauseText("PauseGuideBack", "[ESC / B] 戻る", jpFont, 13.0f, kColorMutedText, 877.0f, 575.0f, scale);
	float footerX = viewPos.x + footerRt.position.x * scaleX + slideShift;
	float footerY = viewPos.y + footerRt.position.y * scaleY;
	DrawAlignedText(drawList, footerRt.font, footerRt.fontSize, footerX, footerY, footerRt.align, footerRt.color, footerRt.text, scale, false);
}

void PauseMenu::DrawControlsContent(ImDrawList* drawList, const ImVec2& panelMin, const ImVec2& panelMax, float scale, ImFont* jpFont, ImFont* enFont) const
{
	struct ControlRow
	{
		const char* action;
		const char* keyText;
		const char* padText;
	};

	const ControlRow rows[] = {
		{ "自機の移動・照準",   "W A S D / 矢印", "左スティック" },
		{ "射撃・武器攻撃",     "SPACE",          "B ボタン" },
		{ "回避・バレルロール", "Q / E",          "LB / RB" },
		{ "ブースト加速",       "SHIFT",          "LT / Lトリガー" },
		{ "武器を捨てる",       "R",              "X / Y ボタン" },
		{ "ポーズメニュー",     "ESC / P",        "START" },
	};

	float width = panelMax.x - panelMin.x;
	float colKeyX = panelMin.x + width * 0.42f;
	float colPadX = panelMin.x + width * 0.72f;

	// 列ヘッダー
	drawList->AddText(enFont, 13.0f * scale, ImVec2(panelMin.x, panelMin.y), kColorNeonCyanSoft, "ACTION");
	drawList->AddText(enFont, 13.0f * scale, ImVec2(colKeyX, panelMin.y), kColorNeonCyanSoft, "KEYBOARD");
	drawList->AddText(enFont, 13.0f * scale, ImVec2(colPadX, panelMin.y), kColorNeonCyanSoft, "CONTROLLER");

	float rowStartY = panelMin.y + 28.0f * scale;
	float rowHeight = 46.0f * scale;
	float badgeH = 26.0f * scale;
	float keyBadgeW = width * 0.27f;
	float padBadgeW = width * 0.27f;

	for (size_t i = 0; i < std::size(rows); ++i)
	{
		float y = rowStartY + static_cast<float>(i) * rowHeight;
		if (i % 2 == 0)
		{
			drawList->AddRectFilled(
				ImVec2(panelMin.x - 6.0f * scale, y - 4.0f * scale),
				ImVec2(panelMax.x + 6.0f * scale, y + rowHeight - 10.0f * scale),
				IM_COL32(0, 180, 210, 16), 3.0f * scale
			);
		}

		// アクション名
		DrawTextWithShadow(drawList, jpFont, 18.0f * scale, ImVec2(panelMin.x + 4.0f * scale, y + 4.0f * scale), kColorWhite, rows[i].action, scale);

		// キーボードバッジ
		ImVec2 kbMin(colKeyX, y + 2.0f * scale);
		ImVec2 kbMax(colKeyX + keyBadgeW, y + 2.0f * scale + badgeH);
		drawList->AddRectFilled(kbMin, kbMax, kColorBadgeBg, 4.0f * scale);
		drawList->AddRect(kbMin, kbMax, kColorNeonCyanSoft, 4.0f * scale, 0, 1.0f * scale);
		DrawCenteredText(drawList, jpFont, 15.0f * scale, (kbMin.x + kbMax.x) * 0.5f, kbMin.y + 4.0f * scale, kColorWhite, rows[i].keyText, scale, false);

		// コントローラーバッジ
		ImVec2 pdMin(colPadX, y + 2.0f * scale);
		ImVec2 pdMax(colPadX + padBadgeW, y + 2.0f * scale + badgeH);
		drawList->AddRectFilled(pdMin, pdMax, kColorBadgeBg, 4.0f * scale);
		drawList->AddRect(pdMin, pdMax, kColorGold, 4.0f * scale, 0, 1.0f * scale);
		DrawCenteredText(drawList, jpFont, 15.0f * scale, (pdMin.x + pdMax.x) * 0.5f, pdMin.y + 4.0f * scale, kColorGold, rows[i].padText, scale, false);
	}
}

void PauseMenu::DrawSettingsContent(ImDrawList* drawList, const ImVec2& panelMin, const ImVec2& panelMax, float scale, ImFont* jpFont, ImFont* enFont) const
{
	auto* sm = SoundManager::GetInstance();
	float masterRatio = sm ? std::clamp(sm->GetMasterVolume(), 0.0f, 1.0f) : 1.0f;
	float bgmRatio = sm ? std::clamp(sm->GetBGMVolume() / kBgmMaxVolume, 0.0f, 1.0f) : 0.5f;
	float seRatio = sm ? std::clamp(sm->GetSEVolume(), 0.0f, 1.0f) : 1.0f;
	bool masterMute = sm ? sm->IsMasterMuted() : false;
	bool bgmMute = sm ? sm->IsBGMMuted() : false;
	bool seMute = sm ? sm->IsSEMuted() : false;

	struct AudioRowInfo
	{
		const char* label;
		float ratio;
		bool muted;
	};

	const AudioRowInfo rows[static_cast<size_t>(SettingsRow::kCount)] = {
		{ "マスター音量", masterRatio, masterMute },
		{ "BGM 音量",     bgmRatio,    bgmMute },
		{ "SE 音量",      seRatio,     seMute },
	};

	float width = panelMax.x - panelMin.x;
	float rowStartY = panelMin.y + 24.0f * scale;
	float rowSpacing = 88.0f * scale;

	for (size_t i = 0; i < static_cast<size_t>(SettingsRow::kCount); ++i)
	{
		bool isSelected = (static_cast<size_t>(selectedSettingsRow_) == i);
		float y = rowStartY + static_cast<float>(i) * rowSpacing;

		if (isSelected)
		{
			drawList->AddRectFilled(
				ImVec2(panelMin.x - 10.0f * scale, y - 10.0f * scale),
				ImVec2(panelMax.x + 10.0f * scale, y + 60.0f * scale),
				IM_COL32(0, 225, 240, 28), 4.0f * scale
			);
			drawList->AddRect(
				ImVec2(panelMin.x - 10.0f * scale, y - 10.0f * scale),
				ImVec2(panelMax.x + 10.0f * scale, y + 60.0f * scale),
				kColorNeonCyan, 4.0f * scale, 0, 1.6f * scale
			);
		}

		ImU32 labelCol = isSelected ? kColorWhite : kColorSilver;
		DrawTextWithShadow(drawList, jpFont, 21.0f * scale, ImVec2(panelMin.x + 4.0f * scale, y), labelCol, rows[i].label, scale);

		// 右上にパーセント or MUTE 表示
		char valBuf[32] = "";
		if (rows[i].muted)
		{
			std::snprintf(valBuf, sizeof(valBuf), "MUTE");
		}
		else
		{
			int pct = static_cast<int>(std::round(rows[i].ratio * 100.0f));
			std::snprintf(valBuf, sizeof(valBuf), "%d%%", pct);
		}
		ImVec2 valSize = enFont->CalcTextSizeA(20.0f * scale, FLT_MAX, -1.0f, valBuf);
		ImU32 valCol = rows[i].muted ? IM_COL32(255, 95, 95, 255) : (isSelected ? kColorGold : kColorNeonCyan);
		drawList->AddText(enFont, 20.0f * scale, ImVec2(panelMax.x - valSize.x - 4.0f * scale, y + 2.0f * scale), valCol, valBuf);

		// 10セグメントのサイバー音量バー
		float barY = y + 32.0f * scale;
		float barH = 16.0f * scale;
		float gap = 6.0f * scale;
		float segW = (width - gap * static_cast<float>(kVolumeSegments - 1)) / static_cast<float>(kVolumeSegments);
		int filledSegs = rows[i].muted ? 0 : static_cast<int>(std::round(rows[i].ratio * static_cast<float>(kVolumeSegments)));

		for (int s = 0; s < kVolumeSegments; ++s)
		{
			float sx = panelMin.x + static_cast<float>(s) * (segW + gap);
			ImVec2 sMin(sx, barY);
			ImVec2 sMax(sx + segW, barY + barH);
			if (s < filledSegs)
			{
				ImU32 segCol = isSelected ? kColorNeonCyan : IM_COL32(0, 180, 200, 210);
				drawList->AddRectFilled(sMin, sMax, segCol, 2.0f * scale);
			}
			else
			{
				drawList->AddRectFilled(sMin, sMax, IM_COL32(25, 50, 65, 160), 2.0f * scale);
				drawList->AddRect(sMin, sMax, IM_COL32(0, 160, 180, 80), 2.0f * scale, 0, 1.0f);
			}
		}
	}
}

void PauseMenu::DrawTitleConfirmContent(ImDrawList* drawList, const ImVec2& panelMin, const ImVec2& panelMax, float scale, ImFont* jpFont, ImFont* /*enFont*/) const
{
	// 右パネルの基準枠（877, 378 付近）からの相対オフセットでエディタ座標を反映しつつスライド追従
	float panelCenterX = (panelMin.x + panelMax.x) * 0.5f;
	float panelCenterY = (panelMin.y + panelMax.y) * 0.5f;

	ResolvedText cTitle = ResolvePauseText("PauseConfirmTitle", "タイトル画面へ戻りますか？", jpFont, 24.0f, kColorWhite, 877.0f, 314.0f, scale);
	ResolvedText cSub = ResolvePauseText("PauseConfirmSub", "現在の進行状況はリセットされます", jpFont, 15.0f, kColorMutedText, 877.0f, 352.0f, scale);
	DrawAlignedText(drawList, cTitle.font, cTitle.fontSize, panelCenterX + (cTitle.position.x - 877.0f) * scale, panelCenterY + (cTitle.position.y - 378.0f) * scale, cTitle.align, cTitle.color, cTitle.text, scale, true);
	DrawAlignedText(drawList, cSub.font, cSub.fontSize, panelCenterX + (cSub.position.x - 877.0f) * scale, panelCenterY + (cSub.position.y - 378.0f) * scale, cSub.align, cSub.color, cSub.text, scale, false);

	float btnW = 150.0f * scale;
	float btnH = 48.0f * scale;

	auto DrawChoiceBtn = [&](const char* id, const char* fallbackLabel, float fallbackX, float fallbackY, bool selected, ImU32 activeCol) {
		ResolvedText rt = ResolvePauseText(id, fallbackLabel, jpFont, 22.0f, activeCol, fallbackX, fallbackY, scale);
		float bxCenter = panelCenterX + (rt.position.x - 877.0f) * scale;
		float byCenter = panelCenterY + (rt.position.y - 378.0f) * scale;
		ImVec2 bMin(bxCenter - btnW * 0.5f, byCenter - btnH * 0.5f);
		ImVec2 bMax(bxCenter + btnW * 0.5f, byCenter + btnH * 0.5f);
		if (selected)
		{
			drawList->AddRectFilled(bMin, bMax, IM_COL32(0, 225, 240, 42), 4.0f * scale);
			drawList->AddRect(bMin, bMax, activeCol, 4.0f * scale, 0, 2.2f * scale);
			DrawAlignedText(drawList, rt.font, rt.fontSize, bxCenter, bMin.y + 11.0f * scale, rt.align, rt.color, rt.text, scale, true);
		}
		else
		{
			drawList->AddRectFilled(bMin, bMax, kColorBadgeBg, 4.0f * scale);
			drawList->AddRect(bMin, bMax, kColorNeonCyanSoft, 4.0f * scale, 0, 1.0f * scale);
			DrawAlignedText(drawList, rt.font, rt.fontSize * 0.86f, bxCenter, bMin.y + 13.0f * scale, rt.align, kColorSilver, rt.text, scale, false);
		}
	};

	DrawChoiceBtn("PauseConfirmNo", "いいえ", 784.0f, 428.0f, !confirmTitleYes_, kColorNeonCyan);
	DrawChoiceBtn("PauseConfirmYes", "はい", 970.0f, 428.0f, confirmTitleYes_, kColorGold);
}

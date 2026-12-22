#pragma once
#include "Game/Actor/Weapon/MemoryType.h"
#include "externals/imgui/imgui.h"

/// <summary>
/// 装備中の武器種別（MemoryType）に応じて照準（手前・奥ダブルレティクル）を描画する専用レンダラー
/// GamePlayHUD から照準の形状切替・切替アニメーション責務を分離する
/// </summary>
class ReticleHUDRenderer
{
public:
	/// <summary>
	/// 照準描画に必要なフレームごとの入力パラメータ
	/// </summary>
	struct DrawParams
	{
		ImDrawList* drawList = nullptr;
		MemoryType weaponType = MemoryType::kNone;
		bool isLocked = false;
		float scale = 1.0f;

		bool hasFrontPos = false;
		ImVec2 frontPos = { 0.0f, 0.0f };
		float rollAngle = 0.0f;

		bool hasFarPos = false;
		ImVec2 farPos = { 0.0f, 0.0f };
	};

	/// <summary>
	/// アニメーション・切替検知状態を初期化する
	/// </summary>
	void Reset();

	/// <summary>
	/// 武器切替検知および継続アニメーションタイマーを更新する
	/// </summary>
	/// <param name="dt">経過時間（秒）</param>
	/// <param name="currentWeaponType">現在装備中の武器種別</param>
	void Update(float dt, MemoryType currentWeaponType);

	/// <summary>
	/// 現在の武器種別に応じた手前照準・奥照準を描画する
	/// </summary>
	/// <param name="params">描画パラメータ</param>
	void Draw(const DrawParams& params) const;

private:
	/// <summary>
	/// 手前照準（自機ロール連動インナーレティクル）を描画する
	/// </summary>
	void DrawFrontReticle(const DrawParams& params, ImU32 mainColor, ImU32 shadowColor, float switchScale) const;

	/// <summary>
	/// 奥照準（ターゲット捕捉アウターレティクル）を描画する
	/// </summary>
	void DrawFarReticle(const DrawParams& params, ImU32 mainColor, ImU32 shadowColor, float switchScale) const;

	// 各武器種別の奥照準描画ヘルパー
	void DrawNormalFar(ImDrawList* drawList, const ImVec2& center, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const;
	void DrawBombFar(ImDrawList* drawList, const ImVec2& center, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const;
	void DrawSpreadFar(ImDrawList* drawList, const ImVec2& center, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const;
	void DrawCyberBitFar(ImDrawList* drawList, const ImVec2& center, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const;

	// 各武器種別の手前照準描画ヘルパー（自機ロール基底ベクトル対応）
	void DrawNormalFront(ImDrawList* drawList, const ImVec2& center, const ImVec2& axisU, const ImVec2& axisV, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const;
	void DrawBombFront(ImDrawList* drawList, const ImVec2& center, const ImVec2& axisU, const ImVec2& axisV, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const;
	void DrawSpreadFront(ImDrawList* drawList, const ImVec2& center, const ImVec2& axisU, const ImVec2& axisV, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const;
	void DrawCyberBitFront(ImDrawList* drawList, const ImVec2& center, const ImVec2& axisU, const ImVec2& axisV, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const;

	bool hasInitializedType_ = false;
	MemoryType prevWeaponType_ = MemoryType::kNone;
	float switchAnimTimer_ = 0.0f;
	float continuousTimer_ = 0.0f;
};

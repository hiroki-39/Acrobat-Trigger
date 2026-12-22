#include "ReticleHUDRenderer.h"
#include <algorithm>
#include <cmath>

namespace
{
	// 数学・アニメーション定数
	constexpr float kPi = 3.14159265f;
	constexpr float kTwoPi = kPi * 2.0f;
	constexpr float kSwitchAnimDuration = 0.24f;      // 武器切替スナップ演出の長さ（秒）
	constexpr float kSwitchExtraScale = 0.45f;        // 切替直後の拡大倍率オフセット（1.45倍→1.0倍）
	constexpr float kSwitchRingMaxRadiusMul = 1.85f;  // 切替フラッシュリングの最大半径倍率
	constexpr float kTimerWrapPeriod = 1000.0f;       // 継続タイマーの折り返し周期

	// 共通サイズ・線幅定数（1280x720基準）
	constexpr float kFrontBaseSize = 21.0f;
	constexpr float kFarBaseSize = 28.0f;
	constexpr float kLockedSizeScale = 0.88f;
	constexpr float kLockedRingRadiusMul = 1.35f;
	constexpr float kBaseStroke = 2.4f;
	constexpr float kFrontShadowOutlineAdd = 2.6f;
	constexpr float kFarShadowOutlineAdd = 2.4f;
	constexpr float kCrossShadowAdd = 2.0f;

	// 通常弾（デュアル・スクエア）定数
	constexpr float kNormalFrontCornerLen = 8.5f;
	constexpr float kNormalFrontCrossLen = 4.0f;
	constexpr float kNormalFrontDotShadowRadius = 2.5f;
	constexpr float kNormalFrontDotRadius = 1.4f;
	constexpr float kNormalFarCornerLen = 10.0f;
	constexpr float kNormalFarCrossLen = 5.0f;

	// ボム（広範囲爆破エリア）定数
	constexpr float kBombFrontSizeScale = 0.82f;
	constexpr float kBombFarRadiusScale = 1.28f;
	constexpr float kBombInnerRingScale = 0.62f;
	constexpr float kBombTriangleTipOffset = 0.92f;
	constexpr float kBombTriangleBaseOffset = 1.22f;
	constexpr float kBombTriangleHalfWidth = 5.5f;
	constexpr int kBombOctagonSegments = 8;
	constexpr int kBombDashCount = 12;

	// 拡散弾（ワイドスプレッド）定数
	constexpr float kSpreadFrontWidthScale = 1.38f;
	constexpr float kSpreadFrontHeightScale = 0.72f;
	constexpr float kSpreadFrontBracketTip = 6.0f;
	constexpr float kSpreadFarRadiusScale = 1.35f;
	constexpr float kSpreadArcHalfAngle = 0.68f;      // 約39度（左右の広がり角）
	constexpr int kSpreadArcSegments = 14;
	constexpr float kSpreadPelletOffsetX = 0.62f;
	constexpr float kSpreadPelletOuterX = 0.95f;
	constexpr float kSpreadPelletRadius = 2.2f;

	// ファンネル（マルチロック・サイバーヘキサゴン）定数
	constexpr float kBitFrontDiamondScale = 0.92f;
	constexpr float kBitFrontTickOffset = 0.68f;
	constexpr float kBitFrontTickLen = 5.5f;
	constexpr float kBitFarRadiusScale = 1.12f;
	constexpr float kBitOuterArcScale = 1.34f;
	constexpr float kBitHexRotateSpeed = 0.65f;       // 六角形の回転速度（rad/s）
	constexpr float kBitArcRotateSpeed = -1.35f;      // 外周3アークの逆回転速度（rad/s）
	constexpr int kBitHexSides = 6;
	constexpr int kBitScanArcCount = 3;
	constexpr float kBitScanArcSpan = 0.62f;
	constexpr int kBitScanArcSegments = 10;

	// カラー定数
	const ImU32 kColorShadow = IM_COL32(0, 0, 0, 230);
	const ImU32 kColorLockedGold = IM_COL32(255, 230, 45, 255);
	const ImU32 kColorLockedRing = IM_COL32(255, 210, 35, 120);
	const ImU32 kColorNormal = IM_COL32(255, 255, 255, 255);
	const ImU32 kColorBomb = IM_COL32(255, 72, 72, 255);
	const ImU32 kColorSpread = IM_COL32(20, 75, 235, 255);     // 濃い青（ロイヤルブルー）
	const ImU32 kColorCyberBit = IM_COL32(255, 175, 45, 255);

	/// <summary>
	/// 武器種別とロック状態から照準のメインカラーを決定する
	/// </summary>
	ImU32 ResolveReticleColor(MemoryType weaponType, bool isLocked)
	{
		if (isLocked)
		{
			return kColorLockedGold;
		}
		switch (weaponType)
		{
		case MemoryType::kBomb:
			return kColorBomb;
		case MemoryType::kSpread:
			return kColorSpread;
		case MemoryType::kCyberBit:
			return kColorCyberBit;
		case MemoryType::kNone:
		default:
			return kColorNormal;
		}
	}

	/// <summary>
	/// 武器種別に応じた切替フラッシュリングのベースカラー（RGB）をアルファ付きで返す
	/// </summary>
	ImU32 ResolveSwitchRingColor(MemoryType weaponType, uint8_t alpha)
	{
		switch (weaponType)
		{
		case MemoryType::kBomb:
			return IM_COL32(255, 90, 90, alpha);
		case MemoryType::kSpread:
			return IM_COL32(55, 125, 255, alpha);
		case MemoryType::kCyberBit:
			return IM_COL32(255, 185, 60, alpha);
		case MemoryType::kNone:
		default:
			return IM_COL32(140, 235, 255, alpha);
		}
	}

	/// <summary>
	/// 2D円弧をポリラインで描画するヘルパー
	/// </summary>
	void DrawArcPolyline(ImDrawList* drawList, const ImVec2& center, float radius, float startAngle, float endAngle, int segments, ImU32 col, float thickness)
	{
		if (segments <= 0)
		{
			return;
		}
		float step = (endAngle - startAngle) / static_cast<float>(segments);
		ImVec2 prev(center.x + std::cos(startAngle) * radius, center.y + std::sin(startAngle) * radius);
		for (int i = 1; i <= segments; ++i)
		{
			float ang = startAngle + step * static_cast<float>(i);
			ImVec2 next(center.x + std::cos(ang) * radius, center.y + std::sin(ang) * radius);
			drawList->AddLine(prev, next, col, thickness);
			prev = next;
		}
	}

	/// <summary>
	/// 回転対応の正多角形フレームを描画するヘルパー
	/// </summary>
	void DrawPolygonOutline(ImDrawList* drawList, const ImVec2& center, float radius, int sides, float angleOffset, ImU32 col, float thickness)
	{
		if (sides < 3)
		{
			return;
		}
		float step = kTwoPi / static_cast<float>(sides);
		ImVec2 first(center.x + std::cos(angleOffset) * radius, center.y + std::sin(angleOffset) * radius);
		ImVec2 prev = first;
		for (int i = 1; i < sides; ++i)
		{
			float ang = angleOffset + step * static_cast<float>(i);
			ImVec2 next(center.x + std::cos(ang) * radius, center.y + std::sin(ang) * radius);
			drawList->AddLine(prev, next, col, thickness);
			prev = next;
		}
		drawList->AddLine(prev, first, col, thickness);
	}
}

void ReticleHUDRenderer::Reset()
{
	hasInitializedType_ = false;
	prevWeaponType_ = MemoryType::kNone;
	switchAnimTimer_ = 0.0f;
	continuousTimer_ = 0.0f;
}

void ReticleHUDRenderer::Update(float dt, MemoryType currentWeaponType)
{
	if (dt < 0.0f)
	{
		dt = 0.0f;
	}

	continuousTimer_ += dt;
	if (continuousTimer_ > kTimerWrapPeriod)
	{
		continuousTimer_ -= kTimerWrapPeriod;
	}

	if (!hasInitializedType_)
	{
		hasInitializedType_ = true;
		prevWeaponType_ = currentWeaponType;
		switchAnimTimer_ = 0.0f;
		return;
	}

	if (currentWeaponType != prevWeaponType_)
	{
		prevWeaponType_ = currentWeaponType;
		switchAnimTimer_ = kSwitchAnimDuration;
	}

	if (switchAnimTimer_ > 0.0f)
	{
		switchAnimTimer_ = (std::max)(0.0f, switchAnimTimer_ - dt);
	}
}

void ReticleHUDRenderer::Draw(const DrawParams& params) const
{
	if (!params.drawList)
	{
		return;
	}

	// 武器切替スナップ倍率（easeOutCubicで 1.45 -> 1.0 へ収束）
	float switchProgress = (kSwitchAnimDuration > 0.0f) ? (switchAnimTimer_ / kSwitchAnimDuration) : 0.0f;
	float eased = switchProgress * switchProgress * switchProgress;
	float switchScale = 1.0f + kSwitchExtraScale * eased;

	ImU32 mainColor = ResolveReticleColor(params.weaponType, params.isLocked);

	if (params.hasFrontPos)
	{
		DrawFrontReticle(params, mainColor, kColorShadow, switchScale);
	}

	if (params.hasFarPos)
	{
		DrawFarReticle(params, mainColor, kColorShadow, switchScale);
	}
}

void ReticleHUDRenderer::DrawFrontReticle(const DrawParams& params, ImU32 mainColor, ImU32 shadowColor, float switchScale) const
{
	float cosR = std::cos(params.rollAngle);
	float sinR = std::sin(params.rollAngle);
	ImVec2 axisU(cosR, sinR);
	ImVec2 axisV(-sinR, cosR);

	float size = kFrontBaseSize * params.scale * switchScale;

	switch (params.weaponType)
	{
	case MemoryType::kBomb:
		DrawBombFront(params.drawList, params.frontPos, axisU, axisV, size, params.scale, mainColor, shadowColor);
		break;
	case MemoryType::kSpread:
		DrawSpreadFront(params.drawList, params.frontPos, axisU, axisV, size, params.scale, mainColor, shadowColor);
		break;
	case MemoryType::kCyberBit:
		DrawCyberBitFront(params.drawList, params.frontPos, axisU, axisV, size, params.scale, mainColor, shadowColor);
		break;
	case MemoryType::kNone:
	default:
		DrawNormalFront(params.drawList, params.frontPos, axisU, axisV, size, params.scale, mainColor, shadowColor);
		break;
	}
}

void ReticleHUDRenderer::DrawFarReticle(const DrawParams& params, ImU32 mainColor, ImU32 shadowColor, float switchScale) const
{
	float size = kFarBaseSize * params.scale * switchScale;
	if (params.isLocked)
	{
		size *= kLockedSizeScale;
	}

	switch (params.weaponType)
	{
	case MemoryType::kBomb:
		DrawBombFar(params.drawList, params.farPos, size, params.scale, mainColor, shadowColor);
		break;
	case MemoryType::kSpread:
		DrawSpreadFar(params.drawList, params.farPos, size, params.scale, mainColor, shadowColor);
		break;
	case MemoryType::kCyberBit:
		DrawCyberBitFar(params.drawList, params.farPos, size, params.scale, mainColor, shadowColor);
		break;
	case MemoryType::kNone:
	default:
		DrawNormalFar(params.drawList, params.farPos, size, params.scale, mainColor, shadowColor);
		break;
	}

	// 敵ロックオン時のサークルインジケーター演出
	if (params.isLocked)
	{
		float ringRadius = size * kLockedRingRadiusMul;
		params.drawList->AddCircle(params.farPos, ringRadius, kColorLockedRing, 24, 1.8f * params.scale);
	}

	// 武器切替直後のフラッシュリング演出
	if (switchAnimTimer_ > 0.0f && kSwitchAnimDuration > 0.0f)
	{
		float t = 1.0f - (switchAnimTimer_ / kSwitchAnimDuration); // 0 -> 1
		float ringRadius = size * (0.95f + (kSwitchRingMaxRadiusMul - 0.95f) * t);
		uint8_t alpha = static_cast<uint8_t>(std::clamp((1.0f - t) * 210.0f, 0.0f, 255.0f));
		ImU32 ringCol = ResolveSwitchRingColor(params.weaponType, alpha);
		params.drawList->AddCircle(params.farPos, ringRadius, ringCol, 28, (2.6f - 1.2f * t) * params.scale);
	}
}

// =========================================================================
// 手前照準（インナー：自機ロール角連動）各武器デザイン
// =========================================================================

void ReticleHUDRenderer::DrawNormalFront(ImDrawList* drawList, const ImVec2& center, const ImVec2& axisU, const ImVec2& axisV, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const
{
	float cornerLen = kNormalFrontCornerLen * scale;
	float stroke = kBaseStroke * scale;
	float shadowStroke = stroke + kFrontShadowOutlineAdd;

	auto DrawRotatedCorner = [&](float uDist, float vDist, float du, float dv, ImU32 col, float th) {
		ImVec2 cornerPos(center.x + axisU.x * uDist + axisV.x * vDist, center.y + axisU.y * uDist + axisV.y * vDist);
		ImVec2 armU(cornerPos.x + axisU.x * du, cornerPos.y + axisU.y * du);
		ImVec2 armV(cornerPos.x + axisV.x * dv, cornerPos.y + axisV.y * dv);
		drawList->AddLine(cornerPos, armU, col, th);
		drawList->AddLine(cornerPos, armV, col, th);
	};

	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? shadowStroke : stroke;

		DrawRotatedCorner(-size, -size, cornerLen, cornerLen, col, th);
		DrawRotatedCorner(size, -size, -cornerLen, cornerLen, col, th);
		DrawRotatedCorner(-size, size, cornerLen, -cornerLen, col, th);
		DrawRotatedCorner(size, size, -cornerLen, -cornerLen, col, th);
	}

	float crossLen = kNormalFrontCrossLen * scale;
	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? (stroke + kCrossShadowAdd) : (stroke * 0.85f);

		ImVec2 uA(center.x - axisU.x * crossLen, center.y - axisU.y * crossLen);
		ImVec2 uB(center.x + axisU.x * crossLen, center.y + axisU.y * crossLen);
		ImVec2 vA(center.x - axisV.x * crossLen, center.y - axisV.y * crossLen);
		ImVec2 vB(center.x + axisV.x * crossLen, center.y + axisV.y * crossLen);
		drawList->AddLine(uA, uB, col, th);
		drawList->AddLine(vA, vB, col, th);
	}

	drawList->AddCircleFilled(center, kNormalFrontDotShadowRadius * scale, shadowColor);
	drawList->AddCircleFilled(center, kNormalFrontDotRadius * scale, mainColor);
}

void ReticleHUDRenderer::DrawBombFront(ImDrawList* drawList, const ImVec2& center, const ImVec2& axisU, const ImVec2& axisV, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const
{
	// ボム用インナー：ロール連動のひし形（ハザードダイヤ）＋中央ドット
	float r = size * kBombFrontSizeScale;
	float stroke = kBaseStroke * scale;
	float shadowStroke = stroke + kFrontShadowOutlineAdd;

	ImVec2 pts[4] = {
		ImVec2(center.x + axisU.x * r, center.y + axisU.y * r),
		ImVec2(center.x + axisV.x * r, center.y + axisV.y * r),
		ImVec2(center.x - axisU.x * r, center.y - axisU.y * r),
		ImVec2(center.x - axisV.x * r, center.y - axisV.y * r)
	};

	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? shadowStroke : stroke;

		for (int i = 0; i < 4; ++i)
		{
			drawList->AddLine(pts[i], pts[(i + 1) % 4], col, th);
		}
	}

	drawList->AddCircleFilled(center, (kNormalFrontDotShadowRadius + 0.8f) * scale, shadowColor);
	drawList->AddCircleFilled(center, (kNormalFrontDotRadius + 0.6f) * scale, mainColor);
}

void ReticleHUDRenderer::DrawSpreadFront(ImDrawList* drawList, const ImVec2& center, const ImVec2& axisU, const ImVec2& axisV, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const
{
	// 拡散弾用インナー：ロール連動のワイド横長括弧 [   +   ]
	float halfW = size * kSpreadFrontWidthScale;
	float halfH = size * kSpreadFrontHeightScale;
	float tip = kSpreadFrontBracketTip * scale;
	float stroke = kBaseStroke * scale;
	float shadowStroke = stroke + kFrontShadowOutlineAdd;

	auto ToLocal = [&](float u, float v) -> ImVec2 {
		return ImVec2(center.x + axisU.x * u + axisV.x * v, center.y + axisU.y * u + axisV.y * v);
	};

	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? shadowStroke : stroke;

		// 左括弧 [
		drawList->AddLine(ToLocal(-halfW, -halfH), ToLocal(-halfW, halfH), col, th);
		drawList->AddLine(ToLocal(-halfW, -halfH), ToLocal(-halfW + tip, -halfH), col, th);
		drawList->AddLine(ToLocal(-halfW, halfH), ToLocal(-halfW + tip, halfH), col, th);

		// 右括弧 ]
		drawList->AddLine(ToLocal(halfW, -halfH), ToLocal(halfW, halfH), col, th);
		drawList->AddLine(ToLocal(halfW, -halfH), ToLocal(halfW - tip, -halfH), col, th);
		drawList->AddLine(ToLocal(halfW, halfH), ToLocal(halfW - tip, halfH), col, th);
	}

	// 中央＋左右の3ドットで拡散方向を暗示
	float dotOffset = halfW * 0.45f;
	ImVec2 dots[3] = { ToLocal(-dotOffset, 0.0f), center, ToLocal(dotOffset, 0.0f) };
	for (const ImVec2& pt : dots)
	{
		drawList->AddCircleFilled(pt, kNormalFrontDotShadowRadius * scale, shadowColor);
		drawList->AddCircleFilled(pt, kNormalFrontDotRadius * scale, mainColor);
	}
}

void ReticleHUDRenderer::DrawCyberBitFront(ImDrawList* drawList, const ImVec2& center, const ImVec2& axisU, const ImVec2& axisV, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const
{
	// ファンネル用インナー：ロール連動の斜め4方向ティック＋中央リング
	float innerDist = size * kBitFrontTickOffset;
	float outerDist = innerDist + kBitFrontTickLen * scale;
	float stroke = kBaseStroke * scale;
	float shadowStroke = stroke + kFrontShadowOutlineAdd;

	constexpr float kDiag = 0.70710678f;
	const float dirs[4][2] = {
		{  kDiag,  kDiag },
		{ -kDiag,  kDiag },
		{  kDiag, -kDiag },
		{ -kDiag, -kDiag }
	};

	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? shadowStroke : stroke;

		for (const auto& d : dirs)
		{
			ImVec2 dir(axisU.x * d[0] + axisV.x * d[1], axisU.y * d[0] + axisV.y * d[1]);
			ImVec2 pA(center.x + dir.x * innerDist, center.y + dir.y * innerDist);
			ImVec2 pB(center.x + dir.x * outerDist, center.y + dir.y * outerDist);
			drawList->AddLine(pA, pB, col, th);
		}

		// 中央の小型リング
		drawList->AddCircle(center, size * 0.28f * kBitFrontDiamondScale, col, 16, th * 0.85f);
	}
}

// =========================================================================
// 奥照準（アウター：ターゲット捕捉枠）各武器デザイン
// =========================================================================

void ReticleHUDRenderer::DrawNormalFar(ImDrawList* drawList, const ImVec2& center, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const
{
	float cornerLen = kNormalFarCornerLen * scale;
	float stroke = kBaseStroke * scale;
	float shadowStroke = stroke + kFarShadowOutlineAdd;

	auto DrawCorner = [&](float x, float y, float dx, float dy, ImU32 col, float th) {
		drawList->AddLine(ImVec2(x, y), ImVec2(x + dx, y), col, th);
		drawList->AddLine(ImVec2(x, y), ImVec2(x, y + dy), col, th);
	};

	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? shadowStroke : stroke;

		DrawCorner(center.x - size, center.y - size, cornerLen, cornerLen, col, th);
		DrawCorner(center.x + size, center.y - size, -cornerLen, cornerLen, col, th);
		DrawCorner(center.x - size, center.y + size, cornerLen, -cornerLen, col, th);
		DrawCorner(center.x + size, center.y + size, -cornerLen, -cornerLen, col, th);
	}

	float crossSize = kNormalFarCrossLen * scale;
	drawList->AddLine(ImVec2(center.x - crossSize, center.y), ImVec2(center.x + crossSize, center.y), shadowColor, stroke + kCrossShadowAdd);
	drawList->AddLine(ImVec2(center.x, center.y - crossSize), ImVec2(center.x, center.y + crossSize), shadowColor, stroke + kCrossShadowAdd);
	drawList->AddLine(ImVec2(center.x - crossSize, center.y), ImVec2(center.x + crossSize, center.y), mainColor, stroke);
	drawList->AddLine(ImVec2(center.x, center.y - crossSize), ImVec2(center.x, center.y + crossSize), mainColor, stroke);
}

void ReticleHUDRenderer::DrawBombFar(ImDrawList* drawList, const ImVec2& center, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const
{
	// ボム用アウター：大きめの八角形ブラストエリア＋破線内円＋4方向三角マーカー
	float outerRadius = size * kBombFarRadiusScale;
	float innerRadius = outerRadius * kBombInnerRingScale;
	float stroke = kBaseStroke * scale;
	float shadowStroke = stroke + kFarShadowOutlineAdd;
	float triHalf = kBombTriangleHalfWidth * scale;

	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? shadowStroke : stroke;

		// 外周八角形（22.5度オフセットで水平・垂直辺を作る）
		DrawPolygonOutline(drawList, center, outerRadius, kBombOctagonSegments, kPi / static_cast<float>(kBombOctagonSegments), col, th);

		// 内周破線サークル
		float dashStep = kTwoPi / static_cast<float>(kBombDashCount);
		for (int i = 0; i < kBombDashCount; ++i)
		{
			float a0 = dashStep * static_cast<float>(i);
			float a1 = a0 + dashStep * 0.5f;
			DrawArcPolyline(drawList, center, innerRadius, a0, a1, 3, col, th * 0.85f);
		}

		// 上下左右から中心を向く4つの三角インジケーター
		const float tipR = outerRadius * kBombTriangleTipOffset;
		const float baseR = outerRadius * kBombTriangleBaseOffset;
		const float dirs[4][2] = { { 1.0f, 0.0f }, { -1.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f } };
		for (const auto& d : dirs)
		{
			float px = -d[1];
			float py = d[0];
			ImVec2 tip(center.x + d[0] * tipR, center.y + d[1] * tipR);
			ImVec2 b1(center.x + d[0] * baseR + px * triHalf, center.y + d[1] * baseR + py * triHalf);
			ImVec2 b2(center.x + d[0] * baseR - px * triHalf, center.y + d[1] * baseR - py * triHalf);
			drawList->AddLine(tip, b1, col, th);
			drawList->AddLine(tip, b2, col, th);
			drawList->AddLine(b1, b2, col, th * 0.85f);
		}
	}

	// 中心の小型クロス
	float crossSize = (kNormalFarCrossLen - 0.5f) * scale;
	drawList->AddLine(ImVec2(center.x - crossSize, center.y), ImVec2(center.x + crossSize, center.y), shadowColor, stroke + kCrossShadowAdd);
	drawList->AddLine(ImVec2(center.x, center.y - crossSize), ImVec2(center.x, center.y + crossSize), shadowColor, stroke + kCrossShadowAdd);
	drawList->AddLine(ImVec2(center.x - crossSize, center.y), ImVec2(center.x + crossSize, center.y), mainColor, stroke);
	drawList->AddLine(ImVec2(center.x, center.y - crossSize), ImVec2(center.x, center.y + crossSize), mainColor, stroke);
}

void ReticleHUDRenderer::DrawSpreadFar(ImDrawList* drawList, const ImVec2& center, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const
{
	// 拡散弾用アウター：左右に大きく開いたワイド円弧＋拡散弾道ドット群
	float radius = size * kSpreadFarRadiusScale;
	float stroke = kBaseStroke * scale;
	float shadowStroke = stroke + kFarShadowOutlineAdd;

	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? shadowStroke : stroke;

		// 右側の円弧
		DrawArcPolyline(drawList, center, radius, -kSpreadArcHalfAngle, kSpreadArcHalfAngle, kSpreadArcSegments, col, th);
		// 左側の円弧
		DrawArcPolyline(drawList, center, radius, kPi - kSpreadArcHalfAngle, kPi + kSpreadArcHalfAngle, kSpreadArcSegments, col, th);

		// 上下に短い中央目盛り
		float tickR0 = size * 0.62f;
		float tickR1 = size * 0.88f;
		drawList->AddLine(ImVec2(center.x, center.y - tickR0), ImVec2(center.x, center.y - tickR1), col, th * 0.9f);
		drawList->AddLine(ImVec2(center.x, center.y + tickR0), ImVec2(center.x, center.y + tickR1), col, th * 0.9f);
	}

	// 横方向の拡散範囲を示す5点ドット（中央＋左右2段）
	float innerX = size * kSpreadPelletOffsetX;
	float outerX = size * kSpreadPelletOuterX;
	float dotR = kSpreadPelletRadius * scale;
	float dotShadowR = dotR + 1.4f * scale;

	const ImVec2 pellets[5] = {
		ImVec2(center.x - outerX, center.y),
		ImVec2(center.x - innerX, center.y),
		center,
		ImVec2(center.x + innerX, center.y),
		ImVec2(center.x + outerX, center.y)
	};

	for (const ImVec2& pt : pellets)
	{
		drawList->AddCircleFilled(pt, dotShadowR, shadowColor);
		drawList->AddCircleFilled(pt, dotR, mainColor);
	}
}

void ReticleHUDRenderer::DrawCyberBitFar(ImDrawList* drawList, const ImVec2& center, float size, float scale, ImU32 mainColor, ImU32 shadowColor) const
{
	// ファンネル用アウター：回転する六角形フレーム＋逆回転する3本の外周スキャンアーク
	float hexRadius = size * kBitFarRadiusScale;
	float arcRadius = size * kBitOuterArcScale;
	float stroke = kBaseStroke * scale;
	float shadowStroke = stroke + kFarShadowOutlineAdd;

	float hexAngle = continuousTimer_ * kBitHexRotateSpeed;
	float arcBaseAngle = continuousTimer_ * kBitArcRotateSpeed;

	for (int pass = 0; pass < 2; ++pass)
	{
		ImU32 col = (pass == 0) ? shadowColor : mainColor;
		float th = (pass == 0) ? shadowStroke : stroke;

		// 回転六角形
		DrawPolygonOutline(drawList, center, hexRadius, kBitHexSides, hexAngle, col, th);

		// 3本の外周スキャンアーク（ファンネルの自動追尾スキャンをイメージ）
		float sector = kTwoPi / static_cast<float>(kBitScanArcCount);
		for (int i = 0; i < kBitScanArcCount; ++i)
		{
			float a0 = arcBaseAngle + sector * static_cast<float>(i);
			float a1 = a0 + kBitScanArcSpan;
			DrawArcPolyline(drawList, center, arcRadius, a0, a1, kBitScanArcSegments, col, th * 0.9f);
		}
	}

	// 中央精密ドット
	drawList->AddCircleFilled(center, (kNormalFrontDotShadowRadius + 0.6f) * scale, shadowColor);
	drawList->AddCircleFilled(center, (kNormalFrontDotRadius + 0.5f) * scale, mainColor);
}

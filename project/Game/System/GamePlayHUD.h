#pragma once
#include "Game/System/ReticleHUDRenderer.h"
#include "KHEngine/Graphics/2d/Sprite.h"
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include <array>
#include <vector>
#include <memory>

class Player;
namespace KHEngine { class Camera; }
namespace KHEngine { class SpriteCommon; }
class BossFinisherSequence;

/// <summary>
/// ゲーム中の通常HUD（HPバー・ブーストバー・強化リングアイコン・残弾/スコアテキスト・レティクル・3Dスコアポップアップ）を管理するクラス
/// </summary>
class GamePlayHUD
{
public:
	static constexpr int kMaxEnhanceRingIcons = 2;

	/// <summary>
	/// HUD用スプライト群の初期化
	/// </summary>
	void Initialize(KHEngine::SpriteCommon* spriteCommon, uint32_t whiteTexIndex, uint32_t ringIconTex, uint32_t ringIconOutlineTex);

	/// <summary>
	/// ゲームプレイ用UIテキスト項目の初期登録
	/// </summary>
	void RegisterDefaultTexts();

	/// <summary>
	/// 3Dスコア加算ポップアップを追加
	/// </summary>
	void AddScorePopup(const KHEngine::Vector3& worldPos, int score, float duration = 0.65f);

	/// <summary>
	/// ポップアップを全消去
	/// </summary>
	void ClearScorePopups() { scorePopups_.clear(); }

	/// <summary>
	/// 3Dスコアポップアップの経過時間更新
	/// </summary>
	void UpdateScorePopups(float dt);

	/// <summary>
	/// HPバー・ブーストゲージの更新
	/// </summary>
	void UpdateBars(float dt, Player* player);

	/// <summary>
	/// HUDテキスト（スコア・残弾・HP）およびフェードアルファの更新
	/// </summary>
	void UpdateHudTexts(Player* player, BossFinisherSequence* finisher, int score, bool isCutscene, bool isGameOver, bool isClear, float cutsceneTimer);

	/// <summary>
	/// HUDスプライト（強化リングアイコン・ブーストバー・HPバー）の描画
	/// </summary>
	void DrawSprites();

	/// <summary>
	/// オーバーレイUI（レティクル・ロックオンマーカー・3Dスコアポップアップ）の描画
	/// </summary>
	void DrawOverlayUI(bool isPlayingPhase, bool isFinisherMovie, Player* player, KHEngine::Camera* activeCamera);

	/// <summary>
	/// AcquiredEnhanceリング個数を取得する。
	/// </summary>
	/// <returns>取得したAcquiredEnhanceリング個数。</returns>
	int GetAcquiredEnhanceRingCount() const { return acquiredEnhanceRingCount_; }

	/// <summary>
	/// AcquiredEnhanceリング個数を設定する。
	/// </summary>
	/// <param name="acquiredEnhanceRingCount_">acquiredEnhanceリング個数</param>
	void SetAcquiredEnhanceRingCount(int count) { acquiredEnhanceRingCount_ = std::clamp(count, 0, kMaxEnhanceRingIcons); }

	/// <summary>
	/// IncrementEnhanceリング個数処理を行う。
	/// </summary>
	/// <param name="acquiredEnhanceRingCount_">acquiredEnhanceリング個数</param>
	void IncrementEnhanceRingCount() { acquiredEnhanceRingCount_ = std::min(kMaxEnhanceRingIcons, acquiredEnhanceRingCount_ + 1); }

	/// <summary>
	/// リングアイコン色を取得する。
	/// </summary>
	/// <returns>取得したリングアイコン色。</returns>
	const KHEngine::Vector4& GetRingIconColor() const { return ringIconColor_; }

	/// <summary>
	/// リングアイコン色を設定する。
	/// </summary>
	/// <param name="color">色（RGBA）</param>
	void SetRingIconColor(const KHEngine::Vector4& color) { ringIconColor_ = color; }

	/// <summary>
	/// リングOutline色を取得する。
	/// </summary>
	/// <returns>取得したリングOutline色。</returns>
	const KHEngine::Vector4& GetRingOutlineColor() const { return ringOutlineColor_; }

	/// <summary>
	/// リングOutline色を設定する。
	/// </summary>
	/// <param name="color">色（RGBA）</param>
	void SetRingOutlineColor(const KHEngine::Vector4& color) { ringOutlineColor_ = color; }

private:
	struct ScorePopup
	{
		KHEngine::Vector3 worldPos;
		int score;
		float timer;
		float duration;
	};

	std::unique_ptr<KHEngine::Sprite> hpBarBgSprite_;
	std::unique_ptr<KHEngine::Sprite> hpBarSprite_;
	std::unique_ptr<KHEngine::Sprite> boostBarBgSprite_;
	std::unique_ptr<KHEngine::Sprite> boostBarSprite_;

	std::array<std::unique_ptr<KHEngine::Sprite>, kMaxEnhanceRingIcons> ringGetOutlineSprites_;
	std::array<std::unique_ptr<KHEngine::Sprite>, kMaxEnhanceRingIcons> ringGetIconSprites_;
	int acquiredEnhanceRingCount_ = 0;
	KHEngine::Vector4 ringIconColor_ = { 1.0f, 0.85f, 0.2f, 1.0f };
	KHEngine::Vector4 ringOutlineColor_ = { 1.0f, 1.0f, 1.0f, 0.9f };

	std::vector<ScorePopup> scorePopups_;
	float overheatBlinkTimer_ = 0.0f;
	ReticleHUDRenderer reticleRenderer_;
};

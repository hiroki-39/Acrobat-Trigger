#pragma once
#include <list>
#include <memory>
#include <functional>

namespace KHEngine { class EngineServices; }
class Player;
class BossFinisherSequence;
class BossBattleController;
class ArmoredTrainBoss;
class PlayerBullet;

/// <summary>
/// デモプレイ時の自動操作・自動進行・自動射撃を管理するクラス
/// </summary>
class DemoPlayController
{
public:
	/// <summary>
	/// 全デモ状態のリセット（Initialize時用）
	/// </summary>
	void ResetAll();

	/// <summary>
	/// 1サイクル分のタイマー・フラグをリセット（リトライ・リロード時用）
	/// </summary>
	void ResetCycle();

	/// <summary>
	/// デモプレイの毎フレーム更新
	/// </summary>
	void Update(
		KHEngine::EngineServices* services,
		float dt,
		bool isPlayingPhase,
		Player* player,
		BossFinisherSequence* finisher,
		BossBattleController* bossBattle,
		ArmoredTrainBoss* boss,
		std::list<std::unique_ptr<PlayerBullet>>& bullets,
		const std::function<void()>& onStartBossWarning
	);

	/// <summary>
	/// タイマーを取得する。
	/// </summary>
	/// <returns>取得したタイマー。</returns>
	float GetTimer() const { return demoTimer_; }

	/// <summary>
	/// タイマーを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetTimer(float v) { demoTimer_ = v; }

	/// <summary>
	/// ポストIntro継続時間を取得する。
	/// </summary>
	/// <returns>取得したポストIntro継続時間。</returns>
	float GetPostIntroDuration() const { return demoPostIntroDuration_; }

	/// <summary>
	/// ポストIntro継続時間を設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetPostIntroDuration(float v) { demoPostIntroDuration_ = v; }

	/// <summary>
	/// DeathLoop個数を取得する。
	/// </summary>
	/// <returns>取得したDeathLoop個数。</returns>
	int GetDeathLoopCount() const { return demoDeathLoopCount_; }

	/// <summary>
	/// DeathLoop個数を設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetDeathLoopCount(int v) { demoDeathLoopCount_ = v; }

	/// <summary>
	/// Survivalタイマーを取得する。
	/// </summary>
	/// <returns>取得したSurvivalタイマー。</returns>
	float GetSurvivalTimer() const { return demoSurvivalTimer_; }

	/// <summary>
	/// Survivalタイマーを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetSurvivalTimer(float v) { demoSurvivalTimer_ = v; }

	/// <summary>
	/// 弾Spawnedかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsBulletSpawned() const { return demoBulletSpawned_; }

	/// <summary>
	/// 弾Spawnedを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetBulletSpawned(bool v) { demoBulletSpawned_ = v; }

	/// <summary>
	/// ヒットTriggeredかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsHitTriggered() const { return demoHitTriggered_; }

	/// <summary>
	/// ヒットTriggeredを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetHitTriggered(bool v) { demoHitTriggered_ = v; }

	/// <summary>
	/// ゲームオーバーWaitタイマーを取得する。
	/// </summary>
	/// <returns>取得したゲームオーバーWaitタイマー。</returns>
	float GetGameOverWaitTimer() const { return demoGameOverWaitTimer_; }

	/// <summary>
	/// ゲームオーバーWaitタイマーを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetGameOverWaitTimer(float v) { demoGameOverWaitTimer_ = v; }

	/// <summary>
	/// ゲームオーバーWaitタイマーの追加を行う。
	/// </summary>
	/// <param name="dt">フレーム経過時間（秒）</param>
	void AddGameOverWaitTimer(float dt) { demoGameOverWaitTimer_ += dt; }

	/// <summary>
	/// Menu選択ステップ進行を取得する。
	/// </summary>
	/// <returns>取得したMenu選択ステップ進行。</returns>
	int GetMenuSelectStep() const { return demoMenuSelectStep_; }

	/// <summary>
	/// Menu選択ステップ進行を設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetMenuSelectStep(int v) { demoMenuSelectStep_ = v; }

private:
	float demoTimer_ = 0.0f;
	float demoPostIntroDuration_ = 2.0f;
	int demoDeathLoopCount_ = 0;
	float demoSurvivalTimer_ = 0.0f;
	bool demoBulletSpawned_ = false;
	bool demoHitTriggered_ = false;
	float demoGameOverWaitTimer_ = 0.0f;
	int demoMenuSelectStep_ = 0;
};

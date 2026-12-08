#include "SceneManager.h"
#include <cassert>
#include <algorithm>
#include "KHEngine/Graphics/Transition/TransitionRenderer.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include "KHEngine/Graphics/Resource/Texture/TextureManager.h"
#include "KHEngine/Core/OS/WinApp.h"
#include "KHEngine/UI/UITextManager.h"
#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

namespace KHEngine {


namespace
{
	// スムーズステップ (3t^2 - 2t^3): 加減速が滑らかで映画のような美しいトランジションを実現
	inline float SmoothStep(float t)
	{
		t = std::clamp(t, 0.0f, 1.0f);
		return t * t * (3.0f - 2.0f * t);
	}
}

/// <summary>
/// シーン遷移を行っていない通常実行ステート。
/// </summary>
class SceneManager::NoneTransitionState final : public ITransitionState
{
public:
	void Update(SceneManager& mgr, float dt) override;
	int GetStateIndex() const override { return static_cast<int>(SceneManager::TransitionState::kNone); }
	bool IsTransitioning() const override { return false; }
};

/// <summary>
/// シーン切替時のフェードアウト演出ステート。
/// </summary>
class SceneManager::FadeOutTransitionState final : public ITransitionState
{
public:
	void Update(SceneManager& mgr, float dt) override;
	int GetStateIndex() const override { return static_cast<int>(SceneManager::TransitionState::kFadeOut); }
};

/// <summary>
/// フェードアウト完了後の暗転維持ステート。
/// </summary>
class SceneManager::FadeOutHoldTransitionState final : public ITransitionState
{
public:
	void Update(SceneManager& mgr, float dt) override;
	int GetStateIndex() const override { return static_cast<int>(SceneManager::TransitionState::kFadeOutHold); }
	bool ShouldHoldFullBlack() const override { return true; }
};

/// <summary>
/// 次シーンの生成・初期化を行うロードステート。
/// </summary>
class SceneManager::LoadingTransitionState final : public ITransitionState
{
public:
	void Update(SceneManager& mgr, float dt) override;
	int GetStateIndex() const override { return static_cast<int>(SceneManager::TransitionState::kLoading); }
	bool ShouldHoldFullBlack() const override { return true; }
};

/// <summary>
/// フェードイン開始前の待機ステート。
/// </summary>
class SceneManager::FadeInWaitTransitionState final : public ITransitionState
{
public:
	void Update(SceneManager& mgr, float dt) override;
	int GetStateIndex() const override { return static_cast<int>(SceneManager::TransitionState::kFadeInWait); }
	bool IsOpening() const override { return true; }
};

/// <summary>
/// 新シーンへのフェードイン演出ステート。
/// </summary>
class SceneManager::FadeInTransitionState final : public ITransitionState
{
public:
	void Update(SceneManager& mgr, float dt) override;
	int GetStateIndex() const override { return static_cast<int>(SceneManager::TransitionState::kFadeIn); }
	bool IsOpening() const override { return true; }
};

void SceneManager::NoneTransitionState::Update(SceneManager& mgr, float /*dt*/)
{
	mgr.UpdateCurrentScene();
}

void SceneManager::FadeOutTransitionState::Update(SceneManager& mgr, float dt)
{
	mgr.UpdateCurrentScene();

	mgr.fadeTimer_ += dt;
	float t = std::clamp(mgr.fadeTimer_ / mgr.fadeDuration_, 0.0f, 1.0f);
	mgr.transitionProgress_ = SmoothStep(t);

	if (mgr.fadeTimer_ >= mgr.fadeDuration_)
	{
		mgr.transitionProgress_ = 1.0f;
		mgr.holdFrames_ = 0;
		mgr.ChangeTransitionState(std::make_unique<FadeOutHoldTransitionState>());
	}
}

void SceneManager::FadeOutHoldTransitionState::Update(SceneManager& mgr, float /*dt*/)
{
	mgr.transitionProgress_ = 1.0f;
	mgr.holdFrames_++;
	if (mgr.holdFrames_ >= 2)
	{
		mgr.ChangeTransitionState(std::make_unique<LoadingTransitionState>());
	}
}

void SceneManager::LoadingTransitionState::Update(SceneManager& mgr, float /*dt*/)
{
	mgr.transitionProgress_ = 1.0f;
	mgr.PerformSceneLoad();
	mgr.holdFrames_ = 0;
	mgr.ChangeTransitionState(std::make_unique<FadeInWaitTransitionState>());
}

void SceneManager::FadeInWaitTransitionState::Update(SceneManager& mgr, float /*dt*/)
{
	mgr.transitionProgress_ = 0.0f;
	mgr.UpdateCurrentScene();

	mgr.holdFrames_++;
	if (mgr.holdFrames_ >= 2)
	{
		mgr.fadeTimer_ = 0.0f;
		mgr.transitionProgress_ = 0.0f;
		mgr.ChangeTransitionState(std::make_unique<FadeInTransitionState>());
	}
}

void SceneManager::FadeInTransitionState::Update(SceneManager& mgr, float dt)
{
	mgr.UpdateCurrentScene();

	mgr.fadeTimer_ += dt;
	float t = std::clamp(mgr.fadeTimer_ / mgr.fadeDuration_, 0.0f, 1.0f);
	mgr.transitionProgress_ = SmoothStep(t);

	if (mgr.fadeTimer_ >= mgr.fadeDuration_)
	{
		mgr.ResetTransitionParamsAfterComplete();
		mgr.ChangeTransitionState(std::make_unique<NoneTransitionState>());
	}
}

SceneManager::SceneManager()
{
	state_ = std::make_unique<NoneTransitionState>();
}

SceneManager::~SceneManager()
{
	if (scene_)
	{
		scene_->Finalize();
		scene_.reset();
	}
	if (nextScene_)
	{
		nextScene_->Finalize();
		nextScene_.reset();
	}
	transitionRenderer_.reset();
}

void SceneManager::InitTransition()
{
	if (transitionRenderer_) return;

	auto dxCommon = EngineServices::GetInstance()->GetDirectXCommon();
	if (!dxCommon) return;

	transitionRenderer_ = std::make_unique<TransitionRenderer>();
	transitionRenderer_->Initialize(dxCommon);

	// ルールテクスチャのインデックス取得
	const std::string rulePath = "resources/textures/rules/rule_horizontal.png";
	auto texManager = TextureManager::GetInstance();
	ruleTextureIndex_ = texManager->GetTextureIndexByFilePath(rulePath);
	if (ruleTextureIndex_ == UINT32_MAX || ruleTextureIndex_ == 0)
	{
		texManager->LoadTexture(rulePath);
		ruleTextureIndex_ = texManager->GetTextureIndexByFilePath(rulePath);
	}
}

void SceneManager::ChangeTransitionState(std::unique_ptr<ITransitionState> nextState)
{
	state_ = std::move(nextState);
}

void SceneManager::UpdateCurrentScene()
{
	if (scene_)
	{
		scene_->Update();
	}
}

void SceneManager::PerformSceneLoad()
{
	if (scene_)
	{
		scene_->Finalize();
		scene_.reset();
	}

	assert(sceneFactory_);
	scene_ = sceneFactory_->CreateScene(nextSceneName_);
	if (scene_)
	{
		currentSceneName_ = nextSceneName_;
		scene_->SetSceneManager(this);

#ifdef ENABLE_EDITOR
		// エディタモード時は新シーン移行時に停止状態にし、再生ボタンが押されるまでBGM/SEを待機
		if (EngineServices::GetInstance()->GetEditorMode())
		{
			EngineServices::GetInstance()->SetGamePlaying(false);
		}
#endif

		scene_->Initialize();
		UITextManager::GetInstance()->SetCurrentScene(currentSceneName_);
	}
}

void SceneManager::ResetTransitionParamsAfterComplete()
{
	transitionProgress_ = 0.0f;
	transitionType_ = defaultTransitionType_;
}

void SceneManager::Update()
{
	float dt = EngineServices::GetInstance()->GetDeltaTime();
	if (dt <= 0.0f)
	{
		dt = 1.0f / 60.0f;
	}

	if (state_)
	{
		state_->Update(*this, dt);
	}
}

void SceneManager::Draw()
{
	if (scene_)
	{
		scene_->Draw();
	}
}

void SceneManager::DrawUI()
{
	if (scene_)
	{
		scene_->DrawUI();
	}

#ifdef USE_IMGUI
	// GAMEPLAYおよびTITLE以外のシーンでもエディタモード時にシーン移動できるようにする
	if (currentSceneName_ != "GAMEPLAY" && currentSceneName_ != "TITLE" && EngineServices::GetInstance()->GetEditorMode())
	{
		ImGui::SetNextWindowSize(ImVec2(380, 260), ImGuiCond_FirstUseEver);
		if (ImGui::Begin("Scene Debug (F1: Toggle)", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
		{
			DrawSceneSelectorUI();
			ImGui::Spacing();
			if (ImGui::CollapsingHeader("トランジション設定"))
			{
				DrawTransitionSettingsUI();
			}
		}
		ImGui::End();
	}
#endif

}

void SceneManager::DrawTransition()
{
// ルール画像トランジション（最前面）描画
	if (state_ && state_->IsTransitioning() && transitionRenderer_ && ruleTextureIndex_ != UINT32_MAX)
	{
		bool isOpening = state_->IsOpening();
		float prog = transitionProgress_;

		// 完全暗転ホールド中またはロード中は確実に全閉（prog = 1.0f, isOpening = false）
		if (state_->ShouldHoldFullBlack())
		{
			prog = 1.0f;
			isOpening = false;
		}

		transitionRenderer_->Draw(ruleTextureIndex_, prog, isOpening,
			transitionType_, fadeColor_, edgeSoftness_, edgeColor_,
			hexOrigin_, hexTileScale_, hexBorderWidth_, hexGlitchIntensity_);
	}
}

void SceneManager::ChangeScene(const std::string& sceneName, float fadeDuration, const Vector4& fadeColor, TransitionType type)
{
	assert(sceneFactory_);

	// 既に遷移中の場合は二重リクエストを無視
	if (IsTransitioning())
	{
		return;
	}

	// 初回読み込み（起動時等、まだシーンが存在しない場合）
	if (!scene_)
	{
		scene_ = sceneFactory_->CreateScene(sceneName);
		if (scene_)
		{
			currentSceneName_ = sceneName;
			scene_->SetSceneManager(this);
			scene_->Initialize();
			UITextManager::GetInstance()->SetCurrentScene(currentSceneName_);
		}
		ChangeTransitionState(std::make_unique<NoneTransitionState>());
		transitionProgress_ = 0.0f;
		return;
	}

	// 即時切り替え（フェード時間0以下）
	if (fadeDuration <= 0.0f)
	{
		if (scene_)
		{
			scene_->Finalize();
			scene_.reset();
		}
		scene_ = sceneFactory_->CreateScene(sceneName);
		if (scene_)
		{
			currentSceneName_ = sceneName;
			scene_->SetSceneManager(this);
			scene_->Initialize();
			UITextManager::GetInstance()->SetCurrentScene(currentSceneName_);
		}
		ChangeTransitionState(std::make_unique<NoneTransitionState>());
		transitionProgress_ = 0.0f;
		return;
	}

	// イン（トランジション）開始
	nextSceneName_ = sceneName;
	fadeDuration_ = fadeDuration;
	transitionType_ = type;
	if (transitionType_ == TransitionType::kHexagon)
	{
		fadeColor_ = hexFadeColor_;
		edgeColor_ = hexGlowColor_;
	}
	else if (transitionType_ == TransitionType::kCrtOff)
	{
		fadeColor_ = { 0.0f, 0.0f, 0.0f, 1.0f };
		edgeColor_ = { 0.35f, 0.90f, 1.0f, 1.0f };
	}
	else
	{
		fadeColor_ = fadeColor;
	}
	fadeTimer_ = 0.0f;
	transitionProgress_ = 0.0f;
	holdFrames_ = 0;
	ChangeTransitionState(std::make_unique<FadeOutTransitionState>());

	InitTransition();
}

void SceneManager::DrawSceneSelectorUI()
{
#ifdef USE_IMGUI
	ImGui::Text("現在のシーン: ");
	ImGui::SameLine();
	ImGui::TextColored(ImVec4(0.2f, 0.8f, 1.0f, 1.0f), "%s", currentSceneName_.c_str());

	static bool immediateChange = false;
	ImGui::Checkbox("即時切り替え (トランジション省略)", &immediateChange);

	float dur = immediateChange ? 0.0f : fadeDuration_;

	const char* scenes[] = { "TITLE", "GAMEPLAY", "GAMEOVER", "GAMECLEAR" };
	const char* sceneLabels[] = { "タイトル (TITLE)", "ゲームプレイ (GAMEPLAY)", "ゲームオーバー (GAMEOVER)", "ゲームクリア (GAMECLEAR)" };

	for (int i = 0; i < 4; ++i)
	{
		bool isCurrent = (currentSceneName_ == scenes[i]);
		if (isCurrent)
		{
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.45f, 0.25f, 0.9f));
		}

		if (ImGui::Button(sceneLabels[i], ImVec2(160, 32)))
		{
			ChangeScene(scenes[i], dur, fadeColor_);
		}

		if (isCurrent)
		{
			ImGui::PopStyleColor();
		}

		if (i % 2 == 0)
		{
			ImGui::SameLine();
		}
	}
#endif
}

void SceneManager::DrawTransitionSettingsUI()
{
#ifdef USE_IMGUI
	ImGui::TextColored(ImVec4(0.2f, 0.9f, 1.0f, 1.0f), "■ 画面遷移演出（トランジション）設定");
	
	// トランジション方式の切り替え
	int currentType = static_cast<int>(transitionType_);
	ImGui::Text("方式切り替え:");
	if (ImGui::RadioButton("ヘキサゴン (Hexagon)", &currentType, 1))
	{
		transitionType_ = TransitionType::kHexagon;
		fadeDuration_ = 0.9f;
		fadeColor_ = hexFadeColor_;
		edgeColor_ = hexGlowColor_;
	}
	ImGui::SameLine();
	if (ImGui::RadioButton("四角形グリッド (Square Grid)", &currentType, 0))
	{
		transitionType_ = TransitionType::kSquareGrid;
		fadeDuration_ = 0.5f;
		fadeColor_ = squareFadeColor_;
		edgeColor_ = squareEdgeColor_;
	}
	ImGui::SameLine();
	if (ImGui::RadioButton("CRT 電源オフ (CRT TV Off)", &currentType, 2))
	{
		transitionType_ = TransitionType::kCrtOff;
		fadeDuration_ = 0.5f;
		fadeColor_ = { 0.0f, 0.0f, 0.0f, 1.0f };
		edgeColor_ = { 0.35f, 0.90f, 1.0f, 1.0f };
	}

	ImGui::Separator();
	ImGui::SliderFloat("遷移時間 (秒)", &fadeDuration_, 0.2f, 3.0f, "%.2f s");

	if (transitionType_ == TransitionType::kHexagon)
	{
		ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.5f, 1.0f), "【ヘキサゴン・トランジション パラメータ】");
		
		float origin[2] = { hexOrigin_.x, hexOrigin_.y };
		if (ImGui::SliderFloat2("波紋起点 (OriginCoord)", origin, 0.0f, 1.0f, "%.2f"))
		{
			hexOrigin_ = { origin[0], origin[1] };
		}
		ImGui::SliderFloat("六角形サイズ (HexTileScale: 小さいほど巨大)", &hexTileScale_, 4.0f, 40.0f, "%.1f");
		ImGui::SliderFloat("輪郭線太さ (BorderWidth)", &hexBorderWidth_, 0.02f, 0.25f, "%.3f");
		ImGui::SliderFloat("グリッチ明滅 (GlitchIntensity)", &hexGlitchIntensity_, 0.0f, 1.0f, "%.2f");

		float ec[4] = { edgeColor_.x, edgeColor_.y, edgeColor_.z, edgeColor_.w };
		if (ImGui::ColorEdit4("ネオン発光色 (GlowColorHex)", ec))
		{
			edgeColor_ = { ec[0], ec[1], ec[2], ec[3] };
			hexGlowColor_ = edgeColor_;
		}

		float fc[4] = { fadeColor_.x, fadeColor_.y, fadeColor_.z, fadeColor_.w };
		if (ImGui::ColorEdit4("背景ベース色 (FadeColor)", fc))
		{
			fadeColor_ = { fc[0], fc[1], fc[2], fc[3] };
			hexFadeColor_ = fadeColor_;
		}
	}
	else
	{
		ImGui::TextColored(ImVec4(0.2f, 0.8f, 0.9f, 1.0f), "【四角形グリッド パラメータ】");
		ImGui::SliderFloat("境界ぼかし (Softness)", &edgeSoftness_, 0.001f, 0.3f, "%.3f");

		float fc[4] = { fadeColor_.x, fadeColor_.y, fadeColor_.z, fadeColor_.w };
		if (ImGui::ColorEdit4("トランジション色", fc))
		{
			fadeColor_ = { fc[0], fc[1], fc[2], fc[3] };
			squareFadeColor_ = fadeColor_;
		}

		float ec[4] = { edgeColor_.x, edgeColor_.y, edgeColor_.z, edgeColor_.w };
		if (ImGui::ColorEdit4("エッジ発光色", ec))
		{
			edgeColor_ = { ec[0], ec[1], ec[2], ec[3] };
			squareEdgeColor_ = edgeColor_;
		}
	}

	ImGui::Spacing();
	if (ImGui::Button("テスト再生 (現シーン再読込)", ImVec2(220, 32)))
	{
		ChangeScene(currentSceneName_, fadeDuration_, fadeColor_);
	}
#endif
}

} // namespace KHEngine

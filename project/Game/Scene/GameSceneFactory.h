#pragma once
#include "KHEngine/Scene/AbstractSceneFactory.h"
#include "TitleScene.h"
#include "GamePlayScene.h"
#include "GameOverScene.h"
#include "GameClearScene.h"

class GameSceneFactory : public KHEngine::AbstractSceneFactory
{
public:
    /// <summary>
    /// シーンの生成を行う。
    /// </summary>
    /// <param name="sceneName">scene名前</param>
    /// <returns>処理結果の戻り値。</returns>
    std::unique_ptr<KHEngine::BaseScene> CreateScene(const std::string& sceneName) override
    {
        if (sceneName == "TITLE") return std::make_unique<TitleScene>();
        if (sceneName == "GAMEPLAY") return std::make_unique<GamePlayScene>();
        if (sceneName == "GAMEOVER") return std::make_unique<GameOverScene>();
        if (sceneName == "GAMECLEAR") return std::make_unique<GameClearScene>();
        return nullptr;
    }
};
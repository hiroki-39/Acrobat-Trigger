#pragma once
#include <vector>
#include "KHEngine/Graphics/2d/Sprite.h"
#include "KHEngine/Core/Framework/BaseScene.h"

/// <summary>
/// ゲームオーバー時の演出表示とリトライ・タイトル遷移を管理するシーンクラス。
/// </summary>
class GameOverScene : public KHEngine::BaseScene
{
public:
    void Initialize();
    void Update();
    void Draw();
    void Finalize();

private:
};

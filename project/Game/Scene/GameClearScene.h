#pragma once
#include <vector>
#include "KHEngine/Graphics/2d/Sprite.h"
#include "KHEngine/Core/Framework/BaseScene.h"

class GameClearScene : public KHEngine::BaseScene
{
public:
    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize();

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    void Update();

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Draw();

    /// <summary>
    /// 終了処理とリソース解放を行う。
    /// </summary>
    void Finalize();

private:
};

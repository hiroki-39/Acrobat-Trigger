#pragma once
#include <vector>
#include <memory>
#include "KHEngine/Graphics/2d/Sprite.h"
#include "KHEngine/Core/Services/EngineServices.h"

namespace KHEngine {


class SceneManager;

class BaseScene
{
public:
    /// <summary>
    /// BaseSceneのデストラクタ。
    /// </summary>
    virtual ~BaseScene() = default;

    
    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    virtual void Initialize() {}

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    virtual void Update() {}

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    virtual void Draw() {}

    /// <summary>
    /// UI要素の描画処理を行う。
    /// </summary>
    virtual void DrawUI() { DrawSprites(); }

    /// <summary>
    /// 終了処理とリソース解放を行う。
    /// </summary>
    virtual void Finalize()
    {
        ClearSprites();
    }

    /// <summary>
    /// シーンManagerを設定する。
    /// </summary>
    /// <param name="sceneManager">sceneManager</param>
    virtual void SetSceneManager(SceneManager* sceneManager) { sceneManager_ = sceneManager; }

private:
    SceneManager* sceneManager_ = nullptr;
    std::vector<std::unique_ptr<Sprite>> sprites_;
    bool isDisplaySprite_ = true;

protected:
    
    /// <summary>
    /// スプライトの追加を行う。
    /// </summary>
    /// <param name="s">s</param>
    void AddSprite(std::unique_ptr<Sprite> s)
    {
        if (s) sprites_.emplace_back(std::move(s));
    }

    /// <summary>
    /// Spritesの更新を行う。
    /// </summary>
    void UpdateSprites()
    {
        for (auto& s : sprites_) if (s) s->Update();
    }

    /// <summary>
    /// Spritesの描画を行う。
    /// </summary>
    void DrawSprites()
    {
        auto services = EngineServices::GetInstance();
        auto spriteCommon = services->GetSpriteCommon();
        if (spriteCommon) spriteCommon->SetCommonDrawSetting();

        if (isDisplaySprite_)
        {
            for (auto& s : sprites_) if (s) s->Draw();
        }
    }

    /// <summary>
    /// Spritesのクリアを行う。
    /// </summary>
    void ClearSprites()
    {
        sprites_.clear();
    }

    /// <summary>
    /// Displayスプライトを設定する。
    /// </summary>
    /// <param name="display">display</param>
    void SetDisplaySprite(bool display) { isDisplaySprite_ = display; }

    /// <summary>
    /// Displayスプライトかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsDisplaySprite() const { return isDisplaySprite_; }

    /// <summary>
    /// Spritesを取得する。
    /// </summary>
    /// <returns>取得したSprites。</returns>
    const std::vector<std::unique_ptr<Sprite>>& GetSprites() const { return sprites_; }

    
    /// <summary>
    /// Services処理を行う。
    /// </summary>
    /// <returns>処理結果の戻り値。</returns>
    EngineServices* Services() const
    {
        return EngineServices::GetInstance();
    }

    
    /// <summary>
    /// シーンManagerを取得する。
    /// </summary>
    /// <returns>取得したシーンManager。</returns>
    SceneManager* GetSceneManager() const { return sceneManager_; }
};

} // namespace KHEngine

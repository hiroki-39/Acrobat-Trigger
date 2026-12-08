#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class GrayscaleEffect : public IPostProcess {
public:
    /// <summary>
    /// GrayscaleEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    GrayscaleEffect(PostProcessData* data) : IPostProcess("Grayscale"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        // 初期化処理があればここに
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableGrayscale = 1;
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        // グレースケールは特に調整パラメータがないのでテキストのみ
        ImGui::Text("Grayscale is Active.");
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

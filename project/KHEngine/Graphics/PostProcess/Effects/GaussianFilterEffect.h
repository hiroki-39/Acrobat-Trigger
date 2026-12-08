#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class GaussianFilterEffect : public IPostProcess {
public:
    /// <summary>
    /// GaussianFilterEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    GaussianFilterEffect(PostProcessData* data) : IPostProcess("GaussianFilter"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        data_->gaussianSigma = 2.0f;
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableGaussian = 1;
    }

    /// <summary>
    /// ToJSONの保存を行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void SaveToJson(nlohmann::json& effectJson) const override {
        effectJson["sigma"] = data_->gaussianSigma;
    }

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void LoadFromJson(const nlohmann::json& effectJson) override {
        if (effectJson.contains("sigma")) data_->gaussianSigma = effectJson["sigma"];
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        ImGui::SliderFloat("Sigma (Blur Strength)", &data_->gaussianSigma, 0.1f, 10.0f);
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class RadialBlurEffect : public IPostProcess {
public:
    /// <summary>
    /// RadialBlurEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    RadialBlurEffect(PostProcessData* data) : IPostProcess("RadialBlur"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        data_->radialBlurCenterX = 0.5f;
        data_->radialBlurCenterY = 0.5f;
        data_->radialBlurIntensity = 0.02f;
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableRadialBlur = 1;
    }

    /// <summary>
    /// ToJSONの保存を行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void SaveToJson(nlohmann::json& effectJson) const override {
        effectJson["centerX"] = data_->radialBlurCenterX;
        effectJson["centerY"] = data_->radialBlurCenterY;
        effectJson["intensity"] = data_->radialBlurIntensity;
    }

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void LoadFromJson(const nlohmann::json& effectJson) override {
        if (effectJson.contains("centerX")) data_->radialBlurCenterX = effectJson["centerX"];
        if (effectJson.contains("centerY")) data_->radialBlurCenterY = effectJson["centerY"];
        if (effectJson.contains("intensity")) data_->radialBlurIntensity = effectJson["intensity"];
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        ImGui::SliderFloat("Center X", &data_->radialBlurCenterX, 0.0f, 1.0f);
        ImGui::SliderFloat("Center Y", &data_->radialBlurCenterY, 0.0f, 1.0f);
        ImGui::SliderFloat("Intensity", &data_->radialBlurIntensity, 0.0f, 0.1f);
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

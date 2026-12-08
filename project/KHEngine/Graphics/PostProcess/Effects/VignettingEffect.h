#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class VignettingEffect : public IPostProcess {
public:
    /// <summary>
    /// VignettingEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    VignettingEffect(PostProcessData* data) : IPostProcess("Vignetting"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        data_->vignetteIntensity = 1.0f;
        data_->vignettePower = 1.5f;
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableVignette = 1;
    }

    /// <summary>
    /// ToJSONの保存を行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void SaveToJson(nlohmann::json& effectJson) const override {
        effectJson["intensity"] = data_->vignetteIntensity;
        effectJson["power"] = data_->vignettePower;
    }

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void LoadFromJson(const nlohmann::json& effectJson) override {
        if (effectJson.contains("intensity")) data_->vignetteIntensity = effectJson["intensity"];
        if (effectJson.contains("power")) data_->vignettePower = effectJson["power"];
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        ImGui::SliderFloat("Intensity", &data_->vignetteIntensity, 0.0f, 5.0f);
        ImGui::SliderFloat("Power", &data_->vignettePower, 0.1f, 5.0f);
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

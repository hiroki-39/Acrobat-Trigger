#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class RandomEffect : public IPostProcess {
public:
    /// <summary>
    /// RandomEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    RandomEffect(PostProcessData* data) : IPostProcess("Random(Glitch)"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        data_->glitchStrength = 0.05f;
        data_->noiseStrength = 0.1f;
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableRandom = 1;
    }

    /// <summary>
    /// ToJSONの保存を行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void SaveToJson(nlohmann::json& effectJson) const override {
        effectJson["glitchStrength"] = data_->glitchStrength;
        effectJson["noiseStrength"] = data_->noiseStrength;
    }

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void LoadFromJson(const nlohmann::json& effectJson) override {
        if (effectJson.contains("glitchStrength")) data_->glitchStrength = effectJson["glitchStrength"];
        if (effectJson.contains("noiseStrength")) data_->noiseStrength = effectJson["noiseStrength"];
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        ImGui::SliderFloat("Glitch Strength", &data_->glitchStrength, 0.0f, 0.2f);
        ImGui::SliderFloat("Noise Strength (Sandstorm)", &data_->noiseStrength, 0.0f, 1.0f);
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class SepiaEffect : public IPostProcess {
public:
    /// <summary>
    /// SepiaEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    SepiaEffect(PostProcessData* data) : IPostProcess("Sepia"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        data_->sepiaStrength = 0.8f; // 初期値
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableSepia = 1;
    }

    /// <summary>
    /// ToJSONの保存を行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void SaveToJson(nlohmann::json& effectJson) const override {
        effectJson["strength"] = data_->sepiaStrength;
    }

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void LoadFromJson(const nlohmann::json& effectJson) override {
        if (effectJson.contains("strength")) data_->sepiaStrength = effectJson["strength"];
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        ImGui::SliderFloat("Sepia Strength", &data_->sepiaStrength, 0.0f, 1.0f);
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

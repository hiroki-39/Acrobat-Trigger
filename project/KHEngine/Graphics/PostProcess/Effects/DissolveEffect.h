#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class DissolveEffect : public IPostProcess {
public:
    /// <summary>
    /// DissolveEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    DissolveEffect(PostProcessData* data) : IPostProcess("Dissolve"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        data_->dissolveThreshold = 0.5f;
        data_->dissolveEdgeWidth = 0.05f;
        data_->dissolveEdgeColor[0] = 0.0f;
        data_->dissolveEdgeColor[1] = 1.0f;
        data_->dissolveEdgeColor[2] = 0.0f;
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableDissolve = 1;
    }

    /// <summary>
    /// ToJSONの保存を行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void SaveToJson(nlohmann::json& effectJson) const override {
        effectJson["threshold"] = data_->dissolveThreshold;
        effectJson["edgeWidth"] = data_->dissolveEdgeWidth;
        effectJson["edgeColor"] = { data_->dissolveEdgeColor[0], data_->dissolveEdgeColor[1], data_->dissolveEdgeColor[2] };
    }

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void LoadFromJson(const nlohmann::json& effectJson) override {
        if (effectJson.contains("threshold")) data_->dissolveThreshold = effectJson["threshold"];
        if (effectJson.contains("edgeWidth")) data_->dissolveEdgeWidth = effectJson["edgeWidth"];
        if (effectJson.contains("edgeColor")) {
            data_->dissolveEdgeColor[0] = effectJson["edgeColor"][0];
            data_->dissolveEdgeColor[1] = effectJson["edgeColor"][1];
            data_->dissolveEdgeColor[2] = effectJson["edgeColor"][2];
        }
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        ImGui::SliderFloat("Threshold", &data_->dissolveThreshold, 0.0f, 1.0f);
        ImGui::SliderFloat("Edge Width", &data_->dissolveEdgeWidth, 0.0f, 0.2f);
        ImGui::ColorEdit3("Edge Color", data_->dissolveEdgeColor);
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class OutlineEffect : public IPostProcess {
public:
    /// <summary>
    /// OutlineEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    OutlineEffect(PostProcessData* data) : IPostProcess("Outline"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        data_->outlineThreshold = 0.5f;
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableOutline = 1;
    }

    /// <summary>
    /// ToJSONの保存を行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void SaveToJson(nlohmann::json& effectJson) const override {
        effectJson["threshold"] = data_->outlineThreshold;
    }

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void LoadFromJson(const nlohmann::json& effectJson) override {
        if (effectJson.contains("threshold")) data_->outlineThreshold = effectJson["threshold"];
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        ImGui::SliderFloat("Threshold", &data_->outlineThreshold, 0.0f, 2.0f);
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

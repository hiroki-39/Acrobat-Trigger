#pragma once
#include "KHEngine/Graphics/PostProcess/IPostProcess.h"
#include "externals/imgui/imgui.h"

namespace KHEngine {


class SmoothingEffect : public IPostProcess {
public:
    /// <summary>
    /// SmoothingEffectのコンストラクタ。
    /// </summary>
    /// <param name="data">data</param>
    SmoothingEffect(PostProcessData* data) : IPostProcess("Smoothing"), data_(data) {}

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override {
        data_->smoothingKernelSize = 2.0f;
    }

    /// <summary>
    /// Toデータの適用を行う。
    /// </summary>
    /// <param name="data">data</param>
    void ApplyToData(PostProcessData& data) const override {
        data.enableSmoothing = 1;
    }

    /// <summary>
    /// ToJSONの保存を行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void SaveToJson(nlohmann::json& effectJson) const override {
        effectJson["kernelSize"] = data_->smoothingKernelSize;
    }

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="effectJson">effectJSON</param>
    void LoadFromJson(const nlohmann::json& effectJson) override {
        if (effectJson.contains("kernelSize")) data_->smoothingKernelSize = effectJson["kernelSize"];
    }

    /// <summary>
    /// デバッグ用ImGuiウィンドウを描画する。
    /// </summary>
    void DrawImGui() override {
#ifdef USE_IMGUI
        ImGui::SliderFloat("Kernel Size", &data_->smoothingKernelSize, 1.0f, 10.0f);
#endif
    }

private:
    PostProcessData* data_;
};

} // namespace KHEngine

#pragma once
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/3d/Camera/Camera.h"

namespace KHEngine {


/// <summary>
/// 3Dオブジェクト描画用の共通ルートシグネチャ・パイプラインステートを管理するクラス。
/// </summary>
class Object3dCommon
{
public://メンバ関数

	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(DirectXCommon* dxCommon);

	/// <summary>
	/// 共通描画設定
	/// </summary>
	void SetCommonDrawSetting();
	void SetWireframeDrawSetting(); // ワイヤーフレーム用の描画設定

	// --- Getter ---
	DirectXCommon* GetDirectXCommon() const { return dxCommon_; }
	Camera* GetDefaultCamera() const { return defaultCamera_; }

	// --- Setter ---
	void SetDefaultCamera(Camera* camera) { this->defaultCamera_ = camera; }

private:

	/// <summary>
	/// ルートシグネチャの作成
	/// </summary>
	void CreateRootSignature();


	/// <summary>
	/// グラフィックスパイプライン生成
	/// </summary>
	void CreateGraphicsPipeline();

private:

	DirectXCommon* dxCommon_;

	Camera* defaultCamera_ = nullptr;

	//ルートシグネチャ
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;

	//グラフィックスパイプラインステート
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;
	Microsoft::WRL::ComPtr<ID3D12PipelineState> wireframePipelineState_; // ワイヤーフレーム用
};

} // namespace KHEngine

#pragma once

#include "KHEngine/Graphics/3d/Model/Model.h"
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/3d/Camera/Camera.h"
#include <memory>
#include <string>

namespace KHEngine {




class Skybox
{
public:// 構造体

	struct TransformationMatrix
	{
		Matrix4x4 WVP;
		Matrix4x4 World;
		Matrix4x4 WorldInverseTranspose;
		int32_t isVirtualSpace = 0;
		float padding[3] = { 0.0f, 0.0f, 0.0f };
	};

	struct SkyboxVertexData
	{
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;
	};

public:
	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="dxCommon">dxCommon</param>
	/// <param name="cubemapTexturePath">ファイルパス</param>
	void Initialize(DirectXCommon* dxCommon, const std::string& cubemapTexturePath);
	
	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();
	
	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw();


	/// <summary>
	/// カメラを設定する。
	/// </summary>
	/// <param name="camera">使用するカメラ</param>
	void SetCamera(Camera* camera) { this->camera_ = camera; }

	/// <summary>
	/// CubemapSRVインデックスを取得する。
	/// </summary>
	/// <returns>取得したCubemapSRVインデックス。</returns>
	uint32_t GetCubemapSrvIndex() const { return cubemapSrvIndex_; }

	/// <summary>
	/// VirtualSpaceを設定する。
	/// </summary>
	/// <param name="enable">有効化フラグ</param>
	void SetVirtualSpace(bool enable) { isVirtualSpace_ = enable; }

	/// <summary>
	/// VirtualSpaceかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsVirtualSpace() const { return isVirtualSpace_; }

private:
	
	/// <summary>
	/// バッファリソースの作成
	/// </summary>
	void CreateBufferResource();

	/// <summary>
	/// 座標変換行列リソースの作成
	/// </summary>
	void CreateTransformationResource();

	/// <summary>
	/// ルートシグネチャの作成
	/// </summary>
	void CreateRootSignature();

	/// <summary>
	/// グラフィックスパイプライン生成
	/// </summary>
	void CreateGraphicsPipeline();

private:

	DirectXCommon* dxCommon_ = nullptr;

	Camera* camera_ = nullptr;

	uint32_t cubemapSrvIndex_ = 0;
	bool isVirtualSpace_ = false;

	// 頂点バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	// 頂点バッファビュー
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};

	// インデックスバッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	// インデックスバッファビュー
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};

	Microsoft::WRL::ComPtr<ID3D12Resource> transformationResource_;

	TransformationMatrix* transformationMatrixData_ = nullptr;

	//ルートシグネチャ
	Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;

	//グラフィックスパイプラインステート
	Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_;
};

} // namespace KHEngine

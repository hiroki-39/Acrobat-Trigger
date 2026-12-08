#pragma once
#include "KHEngine/Graphics/3d/Model/ModelCommon.h"
#include "KHEngine/Math/MathCommon.h"
#include "KHEngine/Math/CollisionMath.h"
#include <assimp/scene.h>

namespace KHEngine {


class DirectXCommon;

class Model
{
public: //構造体

	struct VertexData
	{
		Vector4 position;
		Vector2 texcoord;
		Vector3 normal;

		/// <summary>
		/// 等価比較演算子。
		/// </summary>
		/// <param name="other">other</param>
		/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
		bool operator==(const VertexData& other) const
		{
			return position.x == other.position.x && position.y == other.position.y && position.z == other.position.z &&
				texcoord.x == other.texcoord.x && texcoord.y == other.texcoord.y &&
				normal.x == other.normal.x && normal.y == other.normal.y && normal.z == other.normal.z;
		}
	};

	struct Material
	{
		Vector4 color;
		int32_t enableLighting;
		uint32_t padding0[3];
		Matrix4x4 uvTransform;
		int32_t selectLightings;
		float shininess;
		float environmentCoefficient;
		float fresnelF0; // padding1から変更
		Vector3 specularColor;
	};

	struct MaterialData
	{
		std::string name;
		std::string textureFilePath;
		uint32_t textureIndex = 0;
		Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
		Material* materialData = nullptr;
	};

	struct SubMesh
	{
		uint32_t indexCount = 0;
		uint32_t startIndex = 0;
		uint32_t materialIndex = 0;
	};

	struct Node
	{
		Matrix4x4 localMatrix;
		std::string name;
		std::vector<Node> children;
	};

	struct ModelData
	{
		std::vector<VertexData> vertices;
		std::vector<uint32_t> indices;
		std::vector<SubMesh> subMeshes;
		std::vector<MaterialData> materials;
		MaterialData material; // 互換性のための単一マテリアル（materials[0]）
		Node rootNode;
		Vector3 boundingCenter = { 0.0f, 0.0f, 0.0f };
		float boundingRadius = 0.0f;
	};

public: //メンバ関数

	/// <summary>
	/// バウンディング中心と半径を取得
	/// </summary>
	const Vector3& GetBoundingCenter() const { return modelData_.boundingCenter; }

	/// <summary>
	/// Bounding半径を取得する。
	/// </summary>
	/// <returns>取得したBounding半径。</returns>
	float GetBoundingRadius() const { return modelData_.boundingRadius; }

	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(ModelCommon* modelCommon, const std::string& directoryPath, const std::string& filename);

	/// <summary>
	/// データから初期化（今回追加）
	/// </summary>
	void Initialize(DirectXCommon* dxCommon, const ModelData& data);


	/// <summary>
	/// 描画処理（materialCBVを指定した場合はモデル共有の代わりに指定CBVをバインド）
	/// </summary>
	void Draw(D3D12_GPU_VIRTUAL_ADDRESS materialCBV = 0);

	/// <summary>
	/// マテリアルデータの取得
	/// </summary>
	const Material* GetMaterialData() const { return materialData_; }

	/// <summary>
	/// スカイボックス用のモデルデータを作成（今回追加）
	/// </summary>
	static ModelData CreateSkyboxModelData();

	/// <summary>
	/// モデルの色を設定
	/// </summary>
	void SetColor(const Vector4& color);

	/// <summary>
	/// テクスチャのインデックスを上書き設定
	/// </summary>
	inline void SetTextureIndex(uint32_t index) { 
		modelData_.material.textureIndex = index; 
		if (!modelData_.materials.empty()) {
			modelData_.materials[0].textureIndex = index;
		}
	}

	/// <summary>
	/// ライティングの有効/無効を設定（全マテリアルに反映）
	/// </summary>
	void SetEnableLighting(bool enable);

	/// <summary>
	/// 選択Lightingsを取得する。
	/// </summary>
	/// <returns>取得した選択Lightings。</returns>
	int32_t GetSelectLightings() const;

	/// <summary>
	/// EnvironmentCoefficientを取得する。
	/// </summary>
	/// <returns>取得したEnvironmentCoefficient。</returns>
	float GetEnvironmentCoefficient() const;

	/// <summary>
	/// 選択Lightingsを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetSelectLightings(int32_t v);

	/// <summary>
	/// EnvironmentCoefficientを設定する。
	/// </summary>
	/// <param name="v">設定値</param>
	void SetEnvironmentCoefficient(float v);

	// コリジョン用データ取得
	const ModelData& GetModelData() const { return modelData_; }

	/// <summary>
	/// ワールドTrianglesを取得する。
	/// </summary>
	/// <param name="worldMat">worldMat</param>
	/// <returns>取得したワールドTriangles。</returns>
	std::vector<Triangle> GetWorldTriangles(const Matrix4x4& worldMat) const;

private: //メンバ関数

	/// <summary>
	///　頂点バッファ・インデックスバッファの作成
	/// </summary>
	void CreateBufferResource();

	/// <summary>
	/// マテリアルの作成
	/// </summary>
	void CreateMaterialResource();

	/// <summary>
	/// objファイルの読み込み
	/// </summary>
	static ModelData LoadObjFile(const std::string& directoryPath, const std::string& filename);

	/// <summary>
	/// mtlファイルの読み込み
	/// </summary>
	static MaterialData LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);

private:

	/// <summary>
	/// ReadNode処理を行う。
	/// </summary>
	/// <param name="node">node</param>
	/// <returns>処理結果の戻り値。</returns>
	Node ReadNode(aiNode* node);

private: //メンバ変数

	// DirectXCommon取得
	DirectXCommon* dxCommon_ = nullptr;

	//ModelCommonのポインタ
	ModelCommon* modelCommon_ = nullptr;

	// objファイルのデータ
	ModelData modelData_;

	// ---- バッファリソース ----

	// 頂点バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	// 頂点データの仮想アドレス
	VertexData* vertexData_ = nullptr;
	// 頂点バッファビュー
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};


	// インデックスバッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
	// インデックスデータの仮想アドレス
	uint32_t* indexData_ = nullptr;
	// インデックスバッファビュー
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};


	// マテリアルリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

	// マテリアルデータの仮想アドレス
	Material* materialData_ = nullptr;

};


} // namespace KHEngine

namespace std
{
	template <>
	struct hash<KHEngine::Model::VertexData>
	{
		size_t operator()(const KHEngine::Model::VertexData& v) const
		{
			size_t h1 = hash<float>()(v.position.x) ^ hash<float>()(v.position.y) ^ hash<float>()(v.position.z);
			size_t h2 = hash<float>()(v.texcoord.x) ^ hash<float>()(v.texcoord.y);
			size_t h3 = hash<float>()(v.normal.x) ^ hash<float>()(v.normal.y) ^ hash<float>()(v.normal.z);
			return h1 ^ (h2 << 1) ^ (h3 << 2);
		}
	};
}
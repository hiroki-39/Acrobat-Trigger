#pragma once
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/Resource/Texture/TextureManager.h"
#include "KHEngine/Math/MathCommon.h"
#include "KHEngine/Core/OS/WinApp.h"
#include <wrl.h>
#include <d3d12.h>
#include <cstdint>

namespace KHEngine {


class SpriteCommon;



// スプライト
class Sprite
{
private:

	// 頂点データ
	struct VertexData
	{
		Vector4 position;  //xyz：座標　w：画面外判定用
		Vector2 texcoord;  //uv：テクスチャ座標
		Vector3 normal;	   //xyz：法線
	};

	// マテリアルデータ
	struct Material
	{
		Vector4 color;		     // 色RGBA
		int32_t enableLighting; // ライティング有効化フラグ
		uint32_t padding0[3];	 // パディング
		Matrix4x4 uvTransform;   // UV変換行列
		int32_t selectLightings; // ライティング種類選択
		float shininess;         // 光沢度
		float environmentCoefficient; // 環境マップ係数
		float padding1;          // パディング
		Vector3 specularColor;   // 鏡面反射色
	};

	// 座標変換行列データ
	struct TransformationMatrix
	{
		Matrix4x4 WVP;		// ワールドビュー射影変換行列
		Matrix4x4 World;	// ワールド変換行列
	};

public://メンバ関数

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="spriteCommon">スプライト共通部分</param>
	/// <param name="textureIndex">テクスチャインデックス</param>
	void Initialize(SpriteCommon* spriteCommon, uint32_t textureIndex);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// 描画処理
	///	</summary>
	void Draw();

	/// <summary>
	/// テクスチャの設定
	/// </summary>
	/// <param name="textureIndex">テクスチャインデックス</param>
	void SetTexture(uint32_t textureIndex);

	// --- Getter ---
	Vector2 GetPosition() const { return position_; }

	/// <summary>
	/// 回転を取得する。
	/// </summary>
	/// <returns>取得した回転。</returns>
	float GetRotation() const { return rotation_; }

	/// <summary>
	/// サイズを取得する。
	/// </summary>
	/// <returns>取得したサイズ。</returns>
	const Vector2& GetSize() const { return size_; }

	/// <summary>
	/// 色を取得する。
	/// </summary>
	/// <returns>取得した色。</returns>
	const Vector4& GetColor() const { return materialData_->color; }

	/// <summary>
	/// AnchorPointを取得する。
	/// </summary>
	/// <returns>取得したAnchorPoint。</returns>
	const Vector2& GetAnchorPoint() const { return anchorPoint_; }

	/// <summary>
	/// FlipXかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsFlipX() const { return isFlipX_; }

	/// <summary>
	/// FlipYかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsFlipY() const { return isFlipY_; }

	/// <summary>
	/// テクスチャ左上を取得する。
	/// </summary>
	/// <returns>取得したテクスチャ左上。</returns>
	Vector2 GetTextureLeftTop() const { return textureLeftTop_; }

	/// <summary>
	/// テクスチャサイズを取得する。
	/// </summary>
	/// <returns>取得したテクスチャサイズ。</returns>
	Vector2 GetTextureSize() const { return textureSize_; }

	// --- Setter ---
	void SetPosition(const Vector2& position) { this->position_ = position; }

	/// <summary>
	/// 回転を設定する。
	/// </summary>
	/// <param name="rotation">回転角</param>
	void SetRotation(float rotation) { this->rotation_ = rotation; }

	/// <summary>
	/// サイズを設定する。
	/// </summary>
	/// <param name="size">サイズ</param>
	void SetSize(const Vector2& size) { this->size_ = size; }

	/// <summary>
	/// 色を設定する。
	/// </summary>
	/// <param name="color">色（RGBA）</param>
	void SetColor(const Vector4& color) { materialData_->color = color; }

	/// <summary>
	/// AnchorPointを設定する。
	/// </summary>
	/// <param name="anchorPoint">anchorPoint</param>
	void SetAnchorPoint(const Vector2& anchorPoint) { this->anchorPoint_ = anchorPoint; }

	/// <summary>
	/// FlipXを設定する。
	/// </summary>
	/// <param name="isFlipX">isFlipX</param>
	void SetFlipX(bool isFlipX) { this->isFlipX_ = isFlipX; }

	/// <summary>
	/// FlipYを設定する。
	/// </summary>
	/// <param name="isFlipY">isFlipY</param>
	void SetFlipY(bool isFlipY) { this->isFlipY_ = isFlipY; }

	/// <summary>
	/// テクスチャ左上を設定する。
	/// </summary>
	/// <param name="textureLeftTop">texture左上</param>
	void SetTextureLeftTop(const Vector2& textureLeftTop) { this->textureLeftTop_ = textureLeftTop; }

	/// <summary>
	/// テクスチャサイズを設定する。
	/// </summary>
	/// <param name="textureSize">textureサイズ</param>
	void SetTextureSize(const Vector2& textureSize) { this->textureSize_ = textureSize; }

private://メンバ関数

	/// <summary>
	///　頂点バッファ・インデックスバッファの作成
	/// </summary>
	void CreateBufferResource();

	/// <summary>
	/// マテリアルの作成
	/// </summary>
	void CreateMaterialResource();

	/// <summary>
	/// 座標変換行列データの作成
	///	</summary>
	void CreateTransformationMatrixResource();

	/// <summary>
	/// テクスチャサイズをイメージに合わせる
	/// </summary>
	void AdjustTextureSize();

private://メンバ変数

	// ---- スプライト情報 ----

	// スプライトの位置
	Vector2 position_ = { 0.0f,0.0f };

	// スプライトの回転角
	float rotation_ = 0.0f;

	// サイズ
	Vector2 size_ = { 64.0f,64.0f };

	// アンカーポイント
	Vector2 anchorPoint_ = { 0.0f,0.0f };

	// 左右フリップ
	bool isFlipX_ = false;

	// 上下フリップ
	bool isFlipY_ = false;

	// テクスチャ左上座標
	Vector2 textureLeftTop_ = { 0.0f,0.0f };

	// テクスチャ切り出しサイズ
	Vector2 textureSize_ = { 100.0f,100.0f };

	// ---- バッファリソース ----

	// 頂点バッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
	// インデックスバッファリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;


	// 頂点データの仮想アドレス
	VertexData* vertexData_ = nullptr;
	// インデックスデータの仮想アドレス
	uint32_t* indexData_ = nullptr;


	// 頂点バッファビュー
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
	// インデックスバッファビュー
	D3D12_INDEX_BUFFER_VIEW indexBufferView_{};


	// マテリアルリソース
	Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

	// マテリアルデータの仮想アドレス
	Material* materialData_ = nullptr;


	//スプライト共通部分
	SpriteCommon* spriteCommon_ = nullptr;

	// 変換行列リソース
	Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

	// 変換行列データの仮想アドレス
	TransformationMatrix* transformationMatrixData_ = nullptr;

	// テクスチャハンドル
	D3D12_GPU_DESCRIPTOR_HANDLE textureHandle_{};

	// テクスチャ番号
	uint32_t textureIndex_ = 0;

	// DirectXCommon取得
	DirectXCommon* dxCommon_ = nullptr;

	WinApp* winApp_ = nullptr;
};


} // namespace KHEngine

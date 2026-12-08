#include "Sprite.h"
#include "KHEngine/Graphics/2d/SpriteCommon.h"
#include "KHEngine/Graphics/Resource/Descriptor/SrvManager.h"

namespace KHEngine {


void Sprite::Initialize(SpriteCommon* spriteCommon, uint32_t textureIndex)
{
	// 引数で受け取ってメンバ変数に記録する
	this->spriteCommon_ = spriteCommon;

	// dxCommon を確実に初期化（NULLチェック含む）
	assert(spriteCommon_ != nullptr);

	this->dxCommon_ = spriteCommon->GetDirectXCommon();

	assert(this->dxCommon_ != nullptr);

	// 受け取ったテクスチャインデックスを保存する
	this->textureIndex_ = textureIndex;

	// 頂点バッファ・インデックスバッファの作成
	CreateBufferResource();
	CreateMaterialResource();
	CreateTransformationMatrixResource();

	AdjustTextureSize();
}

void Sprite::Update()
{
	// 頂点リソースにデータを書き込む(4点分)

	float left = 0.0f - anchorPoint_.x;
	float right = 1.0f - anchorPoint_.x;
	float top = 0.0f - anchorPoint_.y;
	float bottom = 1.0f - anchorPoint_.y;

	//左右反転
	if (isFlipX_)
	{
		left = -left;
		right = -right;
	}

	//上下反転
	if (isFlipY_)
	{
		top = -top;
		bottom = -bottom;
	}

	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex_);

	float tex_left = textureLeftTop_.x / static_cast<float>(metadata.width);
	float tex_right = (textureLeftTop_.x + textureSize_.x) / static_cast<float>(metadata.width);
	float tex_top = textureLeftTop_.y / static_cast<float>(metadata.height);
	float tex_bottom = (textureLeftTop_.y + textureSize_.y) / static_cast<float>(metadata.height);
	
	
	// 左下
	vertexData_[0].position = { left, bottom, 0.0f, 1.0f };
	vertexData_[0].texcoord = { tex_left, tex_bottom };
	vertexData_[0].normal = { 0.0f, 0.0f, -1.0f };

	// 左上
	vertexData_[1].position = { left, top, 0.0f, 1.0f };
	vertexData_[1].texcoord = { tex_left, tex_top };
	vertexData_[1].normal = { 0.0f, 0.0f, -1.0f };

	// 右下
	vertexData_[2].position = { right, bottom, 0.0f, 1.0f };
	vertexData_[2].texcoord = { tex_right, tex_bottom };
	vertexData_[2].normal = { 0.0f, 0.0f, -1.0f };

	// 右上
	vertexData_[3].position = { right, top, 0.0f, 1.0f };
	vertexData_[3].texcoord = { tex_right, tex_top };
	vertexData_[3].normal = { 0.0f, 0.0f, -1.0f };

	// インデックスリソースにデータを書き込む(6点分)
	indexData_[0] = 0; indexData_[1] = 1; indexData_[2] = 2;
	indexData_[3] = 1; indexData_[4] = 3; indexData_[5] = 2;

	//　Transform情報を作る

	Transform transform;
	transform.translate = { position_.x,position_.y,0.0f };
	transform.rotation = { 0.0f, 0.0f, rotation_ };
	transform.scale = { size_.x, size_.y, 1.0f };

	// TransformからWorldMatrixを作る
	Matrix4x4 worldMatrix = transform.GetWorldMatrix();

	// ViewMatrixを作って単位行列を代入
	Matrix4x4 viewMatrix = Matrix4x4::Identity();

	// ProjectionMatrixを作って平行投影行列を書き込む
	Matrix4x4 projectionMatrix = Matrix4x4::Orthographic(0.0f, 0.0f, float(winApp_->kClientWidth), float(winApp_->kClientHeight), 0.0f, 100.0f);


	transformationMatrixData_->WVP = Matrix4x4::Multiply(worldMatrix, Matrix4x4::Multiply(viewMatrix, projectionMatrix));
	transformationMatrixData_->World = worldMatrix;
}

void Sprite::Draw()
{
	// VertexBufferViewを設定
	dxCommon_->GetCommandList()->IASetVertexBuffers(0, 1, &vertexBufferView_);

	// IndexBufferViewを設定
	dxCommon_->GetCommandList()->IASetIndexBuffer(&indexBufferView_);

	// MaterialCBufferの場所の設定
	dxCommon_->GetCommandList()->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());

	// TransformationMatrixCBufferの場所の設定
	dxCommon_->GetCommandList()->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());

	// SRVのDescriptorTableの先頭の設定
	SrvManager::GetInstance()->SetGraphicsRootDescriptorTable(2, textureIndex_);

	// 描画
	dxCommon_->GetCommandList()->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

void Sprite::SetTexture(uint32_t textureIndex)
{
	this->textureIndex_ = textureIndex;
}

void Sprite::CreateBufferResource()
{
	assert(spriteCommon_ != nullptr);

	assert(dxCommon_ != nullptr);

	// --- VertexResourceを作る ---

	//　頂点リソースを作る
	vertexResource_ = dxCommon_->CreateBufferResource(sizeof(VertexData) * 4);

	//　リソースの先頭アドレスから使う
	vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();

	//　リソースの先頭アドレスから使う
	vertexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(VertexData) * 4);

	//　1頂点あたりのサイズ
	vertexBufferView_.StrideInBytes = static_cast<UINT>(sizeof(VertexData));

	// VertexResourceにデータを書き込むためのアドレスを取得してvertexData_に割り当てる
	vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));

	// --- IndexResourceを作る ---

	//　インデックスリソースを作る
	indexResource_ = dxCommon_->CreateBufferResource(sizeof(uint32_t) * 6);

	// リソースの先頭アドレスから使う
	indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();

	// 使用するリソースのサイズはインデックス6つ分のサイズ
	indexBufferView_.SizeInBytes = static_cast<UINT>(sizeof(uint32_t) * 6);

	// インデックスはuint32_tとする
	indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

	// IndexResourceにデータを書き込むためのアドレスを取得してindexData_に割り当てる
	indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));
}

void Sprite::CreateMaterialResource()
{
	// --- マテリアルリソースを作る ---

	//Sprite用のリソースを作る
	materialResource_ = dxCommon_->CreateBufferResource(sizeof(Material));

	//書き込む為のアドレスを取得
	materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

	//色の設定
	materialData_->color = { 1.0f,1.0f,1.0f,1.0f };

	//Lightingを有効化
	materialData_->enableLighting = false;

	//Lightingの種類の設定
	materialData_->selectLightings = 0;

	//単位行列を書き込む
	materialData_->uvTransform = Matrix4x4::Identity();

	// 鏡面反射の強さ
	materialData_->shininess = 1.0f;
	materialData_->environmentCoefficient = 0.0f;
	materialData_->padding1 = 0.0f;
	materialData_->specularColor = { 1.0f, 1.0f, 1.0f };
}


void Sprite::CreateTransformationMatrixResource()
{
	//Sprite用のTransformationMatrix用のリソースを作る
	transformationMatrixResource_ = dxCommon_->CreateBufferResource(sizeof(TransformationMatrix));

	//書き込むためのアドレスを取得
	transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));

	//単位行列を書き込んでおく
	transformationMatrixData_->WVP = Matrix4x4::Identity();

	transformationMatrixData_->World = Matrix4x4::Identity();
}

void Sprite::AdjustTextureSize()
{
	// テクスチャメタデータを取得
	const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetaData(textureIndex_);

	textureSize_.x = static_cast<float>(metadata.width);
	textureSize_.y = static_cast<float>(metadata.height);

	// 画像サイズをテクスチャサイズに合わせる
	size_ = textureSize_;
}

} // namespace KHEngine

#include "ModelManager.h"
#include "KHEngine/Core/Resource/ResourceLocator.h"
#include <filesystem>
#include <cassert>
#include <chrono>
#include <Windows.h>

namespace KHEngine {


// シングルトンインスタンスの取得（Meyers singleton で new を排除）
ModelManager* ModelManager::GetInstance()
{
	static ModelManager instance;
	return &instance;
}

// 終了: シングルトン自体は破棄しない。内部リソースのみ解放する。
void ModelManager::Finalize()
{
	// 保持しているモデルを解放（unique_ptr により自動解放）
	models_.clear();

	// ModelCommon を解放
	modelCommon_.reset();
}

// 初期化
void ModelManager::Initialize(DirectXCommon* dxCommon)
{
	// ModelCommon をスマートポインタで生成（new は使わない）
	modelCommon_ = std::make_unique<ModelCommon>();
	modelCommon_->Initialize(dxCommon);
}

void ModelManager::LoadModel(const std::string& filePath)
{
	// 既に読み込み済みか（論理名で管理）
	if (models_.contains(filePath))
	{
		return;
	}

	auto start = std::chrono::high_resolution_clock::now();

	// 論理名から実パスを解決
	std::string resolved = ResourceLocator::Resolve(filePath, ResourceLocator::AssetType::kModel3D);
	if (resolved.empty())
	{
		// ファイルが見つからない場合は読み込みをスキップする
		return;
	}

	// 実パスをディレクトリとファイル名に分割して Model::Initialize に渡す
	std::filesystem::path rp(reinterpret_cast<const char8_t*>(resolved.c_str()));
	std::string directory = rp.parent_path().string();
	std::string filename = rp.filename().string();

	// モデルの生成とファイル読み込み、初期化
	std::unique_ptr<Model> model = std::make_unique<Model>();
	model->Initialize(modelCommon_.get(), directory, filename);

	// モデルをマップに格納（キーは呼び出し元が使っている論理名を維持）
	models_.insert(std::make_pair(filePath, std::move(model)));

	auto end = std::chrono::high_resolution_clock::now();
	float ms = std::chrono::duration<float, std::milli>(end - start).count();
	char buf[256];
	snprintf(buf, sizeof(buf), "[Model Profiler] Loaded '%s' in %.2f ms\n", filePath.c_str(), ms);
	OutputDebugStringA(buf);
}

Model* ModelManager::FindModel(const std::string& filePath)
{
	// 読み込み済みのモデル検索（論理名で検索）
	if (models_.contains(filePath))
	{
		return models_.at(filePath).get();
	}
	return nullptr;
}

} // namespace KHEngine

#include "KHEngine/Core/Resource/ResourceLocator.h"
#include <filesystem>
#include <vector>
#include <algorithm>
#include <cassert>

namespace KHEngine {


namespace fs = std::filesystem;

std::string ResourceLocator::Resolve(const std::string& logicalName, ResourceLocator::AssetType type)
{
	// そのまま存在するパスならそれを返す
	try
	{
		fs::path p(reinterpret_cast<const char8_t*>(logicalName.c_str()));
		if (p.is_absolute() || logicalName.rfind("resources", 0) == 0 || logicalName.find('/') != std::string::npos || logicalName.find('\\') != std::string::npos)
		{
			if (fs::exists(p) && !fs::is_directory(p))
			{
				return p.string();
			}
		}
	}
	catch (...)
	{
		// 無視して探索へ（存在チェックで例外が起きたら後続で探す）
	}

	// 型ごとの探索パス（必要に応じて調整）
	std::vector<std::string> candidates;
	switch (type)
	{
	case AssetType::kModel3D:
		candidates = {
			"resources/3dModels",
			"resources"
		};
		break;
	case AssetType::kTexture:
		candidates = {
			"resources/sprites/effect",
			"resources/sprites/effects",
			"resources/sprites",
			"resources/textures/effect",
			"resources/textures/effects",
			"resources/textures",
			"resources/ui",
			"resources"
		};
		break;
	case AssetType::kAudio:
		candidates = {
			"resources/audio/BGM",
			"resources/audio/SE",
			"resources/audio",
			"resources/sounds",
			"resources",
		};
		break;
	case AssetType::kSprite:
		candidates = {
			"resources/sprites/effect",
			"resources/sprites/effects",
			"resources/sprites",
			"resources/textures",
			"resources"
		};
		break;
	default:
		candidates = { "resources" };
		break;
	}

	// 拡張子が無ければワイルドカードとして一般的な拡張子も試す（テクスチャ/音声で有用）
	std::vector<std::string> tryNames;
	tryNames.push_back(logicalName);

	// ディレクトリ区切り文字が含まれる場合、ファイル名単体も候補に追加（フォルダ移動への追従）
	fs::path logicalPath(reinterpret_cast<const char8_t*>(logicalName.c_str()));
	std::string fileName = reinterpret_cast<const char*>(logicalPath.filename().u8string().c_str());
	if (!fileName.empty() && fileName != logicalName)
	{
		tryNames.push_back(fileName);
	}

	// もし拡張子がない場合は典型的な候補を追加
	auto hasExt = fs::path(reinterpret_cast<const char8_t*>(logicalName.c_str())).has_extension();
	if (!hasExt)
	{
		// テクスチャ候補
		if (type == AssetType::kTexture || type == AssetType::kSprite)
		{
			tryNames.push_back(logicalName + ".png");
			tryNames.push_back(logicalName + ".jpg");
			tryNames.push_back(logicalName + ".jpeg");
			tryNames.push_back(logicalName + ".bmp");
		}
		// モデル候補
		if (type == AssetType::kModel3D)
		{
			tryNames.push_back(logicalName + ".obj");
			tryNames.push_back(logicalName + ".gltf");
			tryNames.push_back(logicalName + ".fbx");
		}
		// 音声候補
		if (type == AssetType::kAudio)
		{
			tryNames.push_back(logicalName + ".mp3");
			tryNames.push_back(logicalName + ".wav");
			tryNames.push_back(logicalName + ".ogg");
		}
	}

	// basename（例: "plane.obj" -> "plane"）を用意
	// u8string()でUTF-8として取得し、再度char8_t*経由で扱えるようにする
	std::string baseName = reinterpret_cast<const char*>(fs::path(reinterpret_cast<const char8_t*>(logicalName.c_str())).stem().u8string().c_str());

	// 探索
	for (const auto& dir : candidates)
	{
		for (const auto& name : tryNames)
		{
			fs::path cand = fs::path(dir) / reinterpret_cast<const char8_t*>(name.c_str());
			if (fs::exists(cand) && !fs::is_directory(cand))
			{
				return cand.string();
			}
		}

		// モデルは「ディレクトリ/モデル名/ファイル名」の構造で置くことが多いので試す
		if (type == AssetType::kModel3D)
		{
			for (const auto& name : tryNames)
			{
				fs::path nested = fs::path(dir) / reinterpret_cast<const char8_t*>(baseName.c_str()) / reinterpret_cast<const char8_t*>(name.c_str());
				if (fs::exists(nested) && !fs::is_directory(nested))
				{
					return nested.string();
				}
			}
		}
	}

	// 見つからなかったら空文字
	return std::string();
}

} // namespace KHEngine

#pragma once
#include <string>

namespace KHEngine {


/// <summary>
/// モデル・テクスチャ・音声などのアセットファイルパスを解決するロケータークラス。
/// </summary>
class ResourceLocator
{
public:
	
	enum class AssetType
	{
		kModel3D,
		kTexture,
		kAudio,
		kSprite,
		kUnknown
	};

	// 論理名（または相対/絶対パス）を受け取り、実ファイルパスを返す。見つからなければ空文字を返す
	static std::string Resolve(const std::string& logicalName, AssetType type = AssetType::kUnknown);
};


} // namespace KHEngine

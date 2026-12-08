#pragma once
#include <memory>
#include <string>
#include "KHEngine/Core/Framework/BaseScene.h"

namespace KHEngine {


/// <summary>
/// シーン生成ファクトリの抽象基底クラス。
/// </summary>
class AbstractSceneFactory
{
public:
	virtual ~AbstractSceneFactory() = default;
	virtual std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) = 0;
};


} // namespace KHEngine

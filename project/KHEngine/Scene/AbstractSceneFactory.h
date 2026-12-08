#pragma once
#include <memory>
#include <string>
#include "KHEngine/Core/Framework/BaseScene.h"

namespace KHEngine {


class AbstractSceneFactory
{
public:
	virtual ~AbstractSceneFactory() = default;
	virtual std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) = 0;
};


} // namespace KHEngine

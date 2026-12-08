#pragma once
#include <memory>
#include <string>
#include "KHEngine/Core/Framework/BaseScene.h"

namespace KHEngine {


class AbstractSceneFactory
{
public:
	/// <summary>
	/// AbstractSceneFactoryのデストラクタ。
	/// </summary>
	virtual ~AbstractSceneFactory() = default;

	/// <summary>
	/// シーンの生成を行う。
	/// </summary>
	/// <param name="sceneName">scene名前</param>
	/// <returns>処理結果の戻り値。</returns>
	virtual std::unique_ptr<BaseScene> CreateScene(const std::string& sceneName) = 0;
};


} // namespace KHEngine

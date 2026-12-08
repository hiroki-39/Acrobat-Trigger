#pragma once
#include "KHEngine/Core/Graphics/DirectXCommon.h"

namespace KHEngine {


/// <summary>
/// Modelクラス群で共有するDirectXCommon参照などの共通情報を管理するクラス。
/// </summary>
class ModelCommon
{
public://　メンバ関数

	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize(DirectXCommon* dxCommon);

	// --- Getter ---
	DirectXCommon* GetDirectXCommon() const { return dxCommon_; }

private://　メンバ変数
	
	// 明示的に nullptr で初期化して安全にする
	DirectXCommon* dxCommon_ = nullptr;

};


} // namespace KHEngine

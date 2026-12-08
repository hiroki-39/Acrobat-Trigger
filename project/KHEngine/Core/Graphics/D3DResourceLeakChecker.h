#pragma once

namespace KHEngine {

/// <summary>
/// 終了時にDirect3Dリソースの解放漏れを検出・報告するチェッカークラス。
/// </summary>
class D3DResourceLeakChecker
{
public:

	/// <summary>
	/// デストラクタ
	/// </summary>
	~D3DResourceLeakChecker();
};


} // namespace KHEngine

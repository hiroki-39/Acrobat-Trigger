#pragma once
#include <chrono>

namespace KHEngine {


/// <summary>
/// 高精度タイマーによるデルタタイム計測およびフレームレート制御を行うクラス。
/// </summary>
class Timer
{
public://メンバ関数

	/// <summary>
	/// 固定FPS制御の初期化
	/// </summary>
	void InitalizeFixFPS();

	/// <summary>
	/// 固定FPS制御の更新
	/// </summary>
	void UpdateFixFPS();

private://メンバ変数

	// 記録時間(FPS固定用)
	std::chrono::steady_clock::time_point reference_;

};


} // namespace KHEngine

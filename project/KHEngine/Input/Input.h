#pragma once
#include<Windows.h>
#include<assert.h>
#include<wrl.h>
#ifndef DIRECTINPUT_VERSION
#define DIRECTINPUT_VERSION 0x0800
#endif
#include<dinput.h>
#include<Xinput.h>

#include "KHEngine/Core/OS/WinApp.h"

#pragma comment(lib,"dinput8.lib")
#pragma comment(lib,"dxguid.lib")
#pragma comment(lib,"xinput.lib")

namespace KHEngine {


//入力
class Input
{
public:
	//namespaceの省略
	template <class T> using ComPtr = Microsoft::WRL::ComPtr<T>;

	/// <summary>
	/// 全体の初期化
	/// </summary>
	/// <param name="WinApp"></param>
	void Initialize(WinApp* winApp);

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// キーの押下をチェック
	/// </summary>
	/// <param name="keyNumber">キーの番号</param>
	/// <returns>押されているかどうか</returns>
	bool PushKey(BYTE keyNumber);

	/// <summary>
	/// キーのトリガーをチェック
	/// </summary>
	/// <param name="keyNumber">キーの番号</param>
	/// <returns>トリガーかどうか</returns>
	bool TriggerKey(BYTE keyNumber);

	/* --- マウス --- */

	/// <summary>
	/// マウスボタンの押下チェック（button: 0～3）
	/// </summary>
	bool PushMouseButton(int button);

	/// <summary>
	/// マウスボタンのトリガー（押し始め）チェック
	/// </summary>
	bool TriggerMouseButton(int button);

	/// <summary>
	/// マウスの移動量（前フレームとの差分）
	/// </summary>
	LONG GetMouseMoveX() const;

	/// <summary>
	/// マウス移動Yを取得する。
	/// </summary>
	/// <returns>取得したマウス移動Y。</returns>
	LONG GetMouseMoveY() const;

	/// <summary>
	/// マウスWheelを取得する。
	/// </summary>
	/// <returns>取得したマウスWheel。</returns>
	LONG GetMouseWheel() const;

	/* --- コントローラー（XInput） --- */

	/// <summary>
	/// コントローラボタンの押下チェック（マスク：XINPUT_GAMEPAD_*）
	/// </summary>
	bool PushPadButton(WORD buttonMask);

	/// <summary>
	/// コントローラボタンのトリガー（押し始め）チェック
	/// </summary>
	bool TriggerPadButton(WORD buttonMask);

	/// <summary>
	/// 左スティックのX軸入力値（-1.0f ～ 1.0f、デッドゾーン処理済み）
	/// </summary>
	float GetPadLeftStickX() const;

	/// <summary>
	/// 左スティックのY軸入力値（-1.0f ～ 1.0f、デッドゾーン処理済み）
	/// </summary>
	float GetPadLeftStickY() const;

	/// <summary>
	/// コントローラーが接続されているか
	/// </summary>
	bool IsPadConnected() const { return padConnected_; }

	/// <summary>
	/// 直近の操作デバイスがコントローラー（XInput）かどうか
	/// （コントローラー入力で true、キーボード入力または切断で false に自動切替）
	/// </summary>
	bool IsUsingGamepad() const { return isUsingGamepad_; }


private:

	//DirectInputのインスタンス
	ComPtr<IDirectInput8> directInput_;

	//キーボード
	ComPtr<IDirectInputDevice8> keyboard_;

	//マウス
	ComPtr<IDirectInputDevice8> mouse_;

	//キーの入力状態保存用配列
	BYTE key_[256] = {};

	//前回のキーの入力状態保存用配列
	BYTE keyPre_[256] = {};

	//マウス状態（DIMOUSESTATE2）
	DIMOUSESTATE2 mouseState_ = {};
	DIMOUSESTATE2 mouseStatePre_ = {};

	//XInputの状態
	XINPUT_STATE padState_ = {};
	XINPUT_STATE padStatePre_ = {};
	bool padConnected_ = false;
	bool isUsingGamepad_ = false; // 直近入力がゲームパッドか（UI表示切替用）

private:
	//WindowAPI
	WinApp* winApp_ = nullptr;
};


} // namespace KHEngine

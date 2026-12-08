#include "Input.h"
#include "KHEngine/Core/Services/EngineServices.h"
#include <cstdlib>

namespace KHEngine {


using namespace Microsoft::WRL;

void Input::Initialize(WinApp* winApp)
{
	/*--- 共通初期化 ---*/

	//WindowAPIのポインタを受け取る
	winApp_ = winApp;

	HRESULT result;

	//DirecctInputの初期化
	result = DirectInput8Create(winApp_->GetHInstance(), DIRECTINPUT_VERSION, IID_IDirectInput8, (void**)&directInput_, nullptr);
	assert(SUCCEEDED(result));

#pragma region "キーボード操作"

	//キーボードデバイスの生成
	result = directInput_->CreateDevice(GUID_SysKeyboard, &keyboard_, NULL);
	assert(SUCCEEDED(result));

	//入力データ形式のセット
	result = keyboard_->SetDataFormat(&c_dfDIKeyboard);
	assert(SUCCEEDED(result));

	//排他制御レベルのセット
	result = keyboard_->SetCooperativeLevel(winApp_->GetHwnd(), DISCL_FOREGROUND | DISCL_NONEXCLUSIVE | DISCL_NOWINKEY);
	assert(SUCCEEDED(result));

#pragma endregion

#pragma region "マウス操作"

	//マウスデバイスの生成
	result = directInput_->CreateDevice(GUID_SysMouse, &mouse_, nullptr);
	assert(SUCCEEDED(result));

	//入力データ形式のセット（拡張マウス）
	result = mouse_->SetDataFormat(&c_dfDIMouse2);
	assert(SUCCEEDED(result));

	//排他制御レベルのセット（マウスは通常NONEXCLUSIVE）
	result = mouse_->SetCooperativeLevel(winApp_->GetHwnd(), DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	assert(SUCCEEDED(result));

#pragma endregion

#pragma region "コントローラ初期化（XInput）"

	// XInput は特別な初期化不要。接続確認だけ行う（0番コントローラを想定）
	DWORD dwResult = XInputGetState(0, &padState_);
	padConnected_ = (dwResult == ERROR_SUCCESS);
	// padStatePre は 0 で初期化済み

#pragma endregion
}

void Input::Update()
{
	//前回のキーの入力状態を保存
	memcpy(keyPre_, key_, sizeof(key_));

	//キーボードの入力情報取得
	keyboard_->Acquire();

	//全キーの入力情報を取得（失敗しても継続）
	keyboard_->GetDeviceState(sizeof(key_), key_);

	//マウスの前回状態を保存
	mouseStatePre_ = mouseState_;

	//マウス取得
	if (mouse_)
	{
		mouse_->Acquire();
		// 取得に失敗しても zero-clear しないと未初期化参照になることを防ぐ
		if (FAILED(mouse_->GetDeviceState(sizeof(DIMOUSESTATE2), &mouseState_)))
		{
			// 切断や一時的に取得できない場合はゼロにする
			memset(&mouseState_, 0, sizeof(mouseState_));
		}
	}

	//コントローラの状態更新（0番を確認）
	XINPUT_STATE newPadState = {};
	DWORD dwResult = XInputGetState(0, &newPadState);
	if (dwResult == ERROR_SUCCESS)
	{
		padConnected_ = true;
		padStatePre_ = padState_;
		padState_ = newPadState;
	}
	else
	{
		// 非接続時は状態をクリア
		padConnected_ = false;
		isUsingGamepad_ = false;
		padStatePre_ = padState_;
		memset(&padState_, 0, sizeof(padState_));
	}

	// 直近の操作デバイス（キーボード vs コントローラー）を自動判定
	bool anyKeyPressed = false;
	for (int i = 0; i < 256; ++i)
	{
		if (key_[i] & 0x80)
		{
			anyKeyPressed = true;
			break;
		}
	}

	bool anyPadInput = false;
	if (padConnected_)
	{
		const XINPUT_GAMEPAD& gp = padState_.Gamepad;
		const bool hasButtons = (gp.wButtons != 0);
		const bool hasTrigger = (gp.bLeftTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD) ||
		                        (gp.bRightTrigger > XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
		const bool hasLeftStick = (std::abs(static_cast<int>(gp.sThumbLX)) > XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) ||
		                          (std::abs(static_cast<int>(gp.sThumbLY)) > XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
		const bool hasRightStick = (std::abs(static_cast<int>(gp.sThumbRX)) > XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) ||
		                           (std::abs(static_cast<int>(gp.sThumbRY)) > XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
		anyPadInput = hasButtons || hasTrigger || hasLeftStick || hasRightStick;
	}

	if (anyPadInput && !anyKeyPressed)
	{
		isUsingGamepad_ = true;
	}
	else if (anyKeyPressed)
	{
		isUsingGamepad_ = false;
	}

	// 1のキーでデモプレイモードの解除・トグル切り替え（キーボードのみ）
	if (key_[DIK_1] && !keyPre_[DIK_1])
	{
		auto services = EngineServices::GetInstance();
		if (services)
		{
			services->ToggleDemoMode();
		}
	}
}

bool Input::PushKey(BYTE keyNumber)
{
	// デモプレイ中は1キー以外のキー入力を受け付けない
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode())
	{
		if (keyNumber != DIK_1)
		{
			return false;
		}
	}

	//キーが押されている場合はtrueを返す
	if (key_[keyNumber])
	{
		return true;
	}

	//押されていない場合はfalseを返す
	return false;
}

bool Input::TriggerKey(BYTE keyNumber)
{
	// デモプレイ中は1キー以外のキー入力を受け付けない
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode())
	{
		if (keyNumber != DIK_1)
		{
			return false;
		}
	}

	//キーが押されていて、前回の状態が押されていない場合はトリガーと判断する
	if (key_[keyNumber] && !keyPre_[keyNumber])
	{
		return true;
	}

	//トリガーの条件を満たさないものはすべてfalseを返す
	return false;
}

/* --- マウス --- */
bool Input::PushMouseButton(int button)
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return false;

	if (button < 0 || button >= 4) return false;
	return (mouseState_.rgbButtons[button] & 0x80) != 0;
}

bool Input::TriggerMouseButton(int button)
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return false;

	if (button < 0 || button >= 4) return false;
	bool now = (mouseState_.rgbButtons[button] & 0x80) != 0;
	bool prev = (mouseStatePre_.rgbButtons[button] & 0x80) != 0;
	return (now && !prev);
}

LONG Input::GetMouseMoveX() const
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return 0;

	return mouseState_.lX;
}

LONG Input::GetMouseMoveY() const
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return 0;

	return mouseState_.lY;
}

LONG Input::GetMouseWheel() const
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return 0;

	return mouseState_.lZ;
}

/* --- コントローラ（XInput） --- */
bool Input::PushPadButton(WORD buttonMask)
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return false;

	if (!padConnected_) return false;
	return (padState_.Gamepad.wButtons & buttonMask) != 0;
}

bool Input::TriggerPadButton(WORD buttonMask)
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return false;

	if (!padConnected_) return false;
	bool now = (padState_.Gamepad.wButtons & buttonMask) != 0;
	bool prev = (padStatePre_.Gamepad.wButtons & buttonMask) != 0;
	return (now && !prev);
}

float Input::GetPadLeftStickX() const
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return 0.0f;
	if (!padConnected_) return 0.0f;

	SHORT lx = padState_.Gamepad.sThumbLX;
	const float deadZone = static_cast<float>(XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
	if (lx > -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE && lx < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
	{
		return 0.0f;
	}
	float normalized = (lx >= 0)
		? (static_cast<float>(lx) - deadZone) / (32767.0f - deadZone)
		: (static_cast<float>(lx) + deadZone) / (32768.0f - deadZone);
	if (normalized > 1.0f) normalized = 1.0f;
	if (normalized < -1.0f) normalized = -1.0f;
	return normalized;
}

float Input::GetPadLeftStickY() const
{
	auto services = EngineServices::GetInstance();
	if (services && services->IsDemoMode()) return 0.0f;
	if (!padConnected_) return 0.0f;

	SHORT ly = padState_.Gamepad.sThumbLY;
	const float deadZone = static_cast<float>(XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
	if (ly > -XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE && ly < XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)
	{
		return 0.0f;
	}
	float normalized = (ly >= 0)
		? (static_cast<float>(ly) - deadZone) / (32767.0f - deadZone)
		: (static_cast<float>(ly) + deadZone) / (32768.0f - deadZone);
	if (normalized > 1.0f) normalized = 1.0f;
	if (normalized < -1.0f) normalized = -1.0f;
	return normalized;
}

} // namespace KHEngine

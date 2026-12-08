#pragma once
#include "KHEngine/Math/MathCommon.h"
#include "KHEngine/Core/OS/WinApp.h"

namespace KHEngine {



/// <summary>
/// 3D空間のカメラ姿勢およびビュー・プロジェクション行列を管理するクラス。
/// </summary>
class Camera
{
public:

	// デフォルトコンストラクタ
	Camera();

	/// <summary>
	/// 更新
	/// </summary>
	void Update();

	// --- Getter ---
	const Matrix4x4& GetWorldMatrix() const { return worldMatrix_; }
	const Matrix4x4& GetViewMatrix() const { return viewMatrix_; }
	const Matrix4x4& GetProjectionMatrix() const { return projectionMatrix_; }
	const Matrix4x4 GetViewProjectionMatrix() const
	{
		return Matrix4x4::Multiply(viewMatrix_, projectionMatrix_);
	}
	const Vector3& GetTranslate() const { return transform_.translate; }
	const Vector3& GetRotation() const { return transform_.rotation; }


	// --- Setter ---
	void SetRotation(const Vector3& rotation) { transform_.rotation = rotation; }
	void SetTranslate(const Vector3& translate) { transform_.translate = translate; }
	void SetFovY(float fovY) { this->fovY_ = fovY; }
	void SetAspectRatio(float aspectRatio) { this->aspectRatio_ = aspectRatio; }
	void SetNearClip(float nearClip) { this->nearClip_ = nearClip; }
	void SetFarClip(float farClip) { this->farClip_ = farClip; }

	// --- getter ---
	float GetFovY() const { return fovY_; }
	float GetAspectRatio() const { return aspectRatio_; }
	float GetNearClip() const { return nearClip_; }
	float GetFarClip() const { return farClip_; }

private:
	Transform transform_;
	Matrix4x4 worldMatrix_;
	Matrix4x4 viewMatrix_;
	Matrix4x4 projectionMatrix_;
	Matrix4x4 viewProjectionMatrix_;
	// 水平方向視野角
	float fovY_;
	// アスペクト比
	float aspectRatio_;
	// ニアクリップ距離
	float nearClip_;
	// ファークリップ距離
	float farClip_;
};

} // namespace KHEngine

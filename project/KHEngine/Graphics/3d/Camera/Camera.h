#pragma once
#include "KHEngine/Math/MathCommon.h"
#include "KHEngine/Core/OS/WinApp.h"

namespace KHEngine {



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

	/// <summary>
	/// ビュー行列を取得する。
	/// </summary>
	/// <returns>取得したビュー行列。</returns>
	const Matrix4x4& GetViewMatrix() const { return viewMatrix_; }

	/// <summary>
	/// プロジェクション行列を取得する。
	/// </summary>
	/// <returns>取得したプロジェクション行列。</returns>
	const Matrix4x4& GetProjectionMatrix() const { return projectionMatrix_; }

	/// <summary>
	/// ビュープロジェクション行列を取得する。
	/// </summary>
	/// <returns>取得したビュープロジェクション行列。</returns>
	const Matrix4x4 GetViewProjectionMatrix() const
	{
		return Matrix4x4::Multiply(viewMatrix_, projectionMatrix_);
	}

	/// <summary>
	/// Translateを取得する。
	/// </summary>
	/// <returns>取得したTranslate。</returns>
	const Vector3& GetTranslate() const { return transform_.translate; }

	/// <summary>
	/// 回転を取得する。
	/// </summary>
	/// <returns>取得した回転。</returns>
	const Vector3& GetRotation() const { return transform_.rotation; }


	// --- Setter ---
	void SetRotation(const Vector3& rotation) { transform_.rotation = rotation; }

	/// <summary>
	/// Translateを設定する。
	/// </summary>
	/// <param name="translate">translate</param>
	void SetTranslate(const Vector3& translate) { transform_.translate = translate; }

	/// <summary>
	/// FovYを設定する。
	/// </summary>
	/// <param name="fovY">fovY</param>
	void SetFovY(float fovY) { this->fovY_ = fovY; }

	/// <summary>
	/// Aspect割合を設定する。
	/// </summary>
	/// <param name="aspectRatio">aspect割合</param>
	void SetAspectRatio(float aspectRatio) { this->aspectRatio_ = aspectRatio; }

	/// <summary>
	/// NearClipを設定する。
	/// </summary>
	/// <param name="nearClip">nearClip</param>
	void SetNearClip(float nearClip) { this->nearClip_ = nearClip; }

	/// <summary>
	/// FarClipを設定する。
	/// </summary>
	/// <param name="farClip">farClip</param>
	void SetFarClip(float farClip) { this->farClip_ = farClip; }

	// --- getter ---
	float GetFovY() const { return fovY_; }

	/// <summary>
	/// Aspect割合を取得する。
	/// </summary>
	/// <returns>取得したAspect割合。</returns>
	float GetAspectRatio() const { return aspectRatio_; }

	/// <summary>
	/// NearClipを取得する。
	/// </summary>
	/// <returns>取得したNearClip。</returns>
	float GetNearClip() const { return nearClip_; }

	/// <summary>
	/// FarClipを取得する。
	/// </summary>
	/// <returns>取得したFarClip。</returns>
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

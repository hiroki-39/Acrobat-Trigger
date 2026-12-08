#include "Camera.h"

namespace KHEngine {


Camera::Camera()
	: transform_({ {0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f},{1.0f,1.0f,1.0f} })
	, fovY_(1.15f)
	, aspectRatio_(static_cast<float>(WinApp::kClientWidth) / static_cast<float>(WinApp::kClientHeight))
	, nearClip_(0.1f)
	, farClip_(100000.0f)
	, worldMatrix_(transform_.GetWorldMatrix())
	, viewMatrix_(Matrix4x4::Inverse(worldMatrix_))
	, projectionMatrix_(Matrix4x4::Perspective(fovY_, aspectRatio_, nearClip_, farClip_))
	, viewProjectionMatrix_(Matrix4x4::Multiply(viewMatrix_, projectionMatrix_))
{}

void Camera::Update()
{
	//Transformの更新
	worldMatrix_ = transform_.GetWorldMatrix();

	viewMatrix_ = Matrix4x4::Inverse(worldMatrix_);

	projectionMatrix_ = Matrix4x4::Perspective(fovY_, aspectRatio_, nearClip_, farClip_);
}

} // namespace KHEngine

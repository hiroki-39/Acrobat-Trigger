#define NOMINMAX
#include "WeaponPurgeVfx.h"
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/Resource/Texture/TextureManager.h"
#include "KHEngine/Graphics/3d/Model/ModelManager.h"
#include "externals/nlohmann/json.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>

using namespace KHEngine;

namespace {
float Rand01() {
	return static_cast<float>(std::rand() % 1000) * 0.001f;
}

float RandSigned() {
	return Rand01() * 2.0f - 1.0f;
}

nlohmann::json Vec4ToJson(const Vector4& v) {
	return nlohmann::json::array({ v.x, v.y, v.z, v.w });
}

void JsonToVec4(const nlohmann::json& j, const char* key, Vector4& out) {
	if (j.contains(key) && j[key].is_array() && j[key].size() == 4) {
		out.x = j[key][0].get<float>();
		out.y = j[key][1].get<float>();
		out.z = j[key][2].get<float>();
		out.w = j[key][3].get<float>();
	}
}

template <typename T>
void JsonToVal(const nlohmann::json& j, const char* key, T& out) {
	if (j.contains(key)) {
		out = j[key].get<T>();
	}
}

void ReadModeParams(const nlohmann::json& j, WeaponPurgeVfx::ModeParams& p) {
	JsonToVal(j, "partLife", p.partLife);
	JsonToVal(j, "outwardSpeed", p.outwardSpeed);
	JsonToVal(j, "bodyUpSpeed", p.bodyUpSpeed);
	JsonToVal(j, "wingUpSpeed", p.wingUpSpeed);
	JsonToVal(j, "backwardSpeed", p.backwardSpeed);
	JsonToVal(j, "initialFollowRate", p.initialFollowRate);
	JsonToVal(j, "followDecayRate", p.followDecayRate);
	JsonToVal(j, "particleFollowRate", p.particleFollowRate);
	JsonToVal(j, "gravity", p.gravity);
	JsonToVal(j, "drag", p.drag);
	JsonToVal(j, "spinSpeedMin", p.spinSpeedMin);
	JsonToVal(j, "spinSpeedMax", p.spinSpeedMax);
	JsonToVal(j, "fadeStartRatio", p.fadeStartRatio);
	JsonToVal(j, "flashDuration", p.flashDuration);
	JsonToVal(j, "flickerSpeed", p.flickerSpeed);
	JsonToVal(j, "endColorScale", p.endColorScale);
	JsonToVal(j, "burstPrismCount", p.burstPrismCount);
	JsonToVal(j, "burstSparkCount", p.burstSparkCount);
	JsonToVal(j, "trailEmitInterval", p.trailEmitInterval);
	JsonToVal(j, "prismScaleMin", p.prismScaleMin);
	JsonToVal(j, "prismScaleMax", p.prismScaleMax);
	JsonToVal(j, "prismLifeMin", p.prismLifeMin);
	JsonToVal(j, "prismLifeMax", p.prismLifeMax);
	JsonToVal(j, "sparkLength", p.sparkLength);
	JsonToVal(j, "sparkLife", p.sparkLife);
	JsonToVec4(j, "accentColor", p.accentColor);
}

nlohmann::json WriteModeParams(const WeaponPurgeVfx::ModeParams& p) {
	return nlohmann::json{
		{ "partLife", p.partLife },
		{ "outwardSpeed", p.outwardSpeed },
		{ "bodyUpSpeed", p.bodyUpSpeed },
		{ "wingUpSpeed", p.wingUpSpeed },
		{ "backwardSpeed", p.backwardSpeed },
		{ "initialFollowRate", p.initialFollowRate },
		{ "followDecayRate", p.followDecayRate },
		{ "particleFollowRate", p.particleFollowRate },
		{ "gravity", p.gravity },
		{ "drag", p.drag },
		{ "spinSpeedMin", p.spinSpeedMin },
		{ "spinSpeedMax", p.spinSpeedMax },
		{ "fadeStartRatio", p.fadeStartRatio },
		{ "flashDuration", p.flashDuration },
		{ "flickerSpeed", p.flickerSpeed },
		{ "endColorScale", p.endColorScale },
		{ "burstPrismCount", p.burstPrismCount },
		{ "burstSparkCount", p.burstSparkCount },
		{ "trailEmitInterval", p.trailEmitInterval },
		{ "prismScaleMin", p.prismScaleMin },
		{ "prismScaleMax", p.prismScaleMax },
		{ "prismLifeMin", p.prismLifeMin },
		{ "prismLifeMax", p.prismLifeMax },
		{ "sparkLength", p.sparkLength },
		{ "sparkLife", p.sparkLife },
		{ "accentColor", Vec4ToJson(p.accentColor) }
	};
}
} // namespace

void WeaponPurgeVfx::InitDefaults()
{
	// 手動パージ：自機の前進慣性を引き継ぎつつパカッと外れ、短い放物線を描いてしっかり重力落下・消滅
	config_.manual.partLife = 0.85f;
	config_.manual.outwardSpeed = 5.8f;
	config_.manual.bodyUpSpeed = 4.2f;
	config_.manual.wingUpSpeed = 2.4f;
	config_.manual.backwardSpeed = 2.6f;
	config_.manual.initialFollowRate = 0.94f;
	config_.manual.followDecayRate = 0.60f;
	config_.manual.particleFollowRate = 0.78f;
	config_.manual.gravity = 28.0f;
	config_.manual.drag = 1.4f;
	config_.manual.spinSpeedMin = 5.5f;
	config_.manual.spinSpeedMax = 10.5f;
	config_.manual.fadeStartRatio = 0.62f;
	config_.manual.flashDuration = 0.12f;
	config_.manual.flickerSpeed = 0.0f;
	config_.manual.endColorScale = 0.85f;
	config_.manual.burstPrismCount = 10;
	config_.manual.burstSparkCount = 4;
	config_.manual.trailEmitInterval = 0.045f;
	config_.manual.prismScaleMin = 0.08f;
	config_.manual.prismScaleMax = 0.15f;
	config_.manual.prismLifeMin = 0.22f;
	config_.manual.prismLifeMax = 0.40f;
	config_.manual.sparkLength = 1.25f;
	config_.manual.sparkLife = 0.19f;
	config_.manual.accentColor = { 1.45f, 1.50f, 1.60f, 1.0f }; // 純白フラッシュ

	// 弾切れ復帰：エネルギー枯渇でロックが外れ、ほぼ浮き上がらずズシッと重力で落下しながら明滅消滅
	config_.depleted.partLife = 0.95f;
	config_.depleted.outwardSpeed = 3.2f;
	config_.depleted.bodyUpSpeed = 1.8f;
	config_.depleted.wingUpSpeed = 0.6f;
	config_.depleted.backwardSpeed = 1.5f;
	config_.depleted.initialFollowRate = 0.96f;
	config_.depleted.followDecayRate = 0.48f;
	config_.depleted.particleFollowRate = 0.80f;
	config_.depleted.gravity = 32.0f;
	config_.depleted.drag = 1.6f;
	config_.depleted.spinSpeedMin = 3.2f;
	config_.depleted.spinSpeedMax = 7.0f;
	config_.depleted.fadeStartRatio = 0.58f;
	config_.depleted.flashDuration = 0.14f;
	config_.depleted.flickerSpeed = 34.0f;
	config_.depleted.endColorScale = 0.35f;
	config_.depleted.burstPrismCount = 12;
	config_.depleted.burstSparkCount = 6;
	config_.depleted.trailEmitInterval = 0.055f;
	config_.depleted.prismScaleMin = 0.07f;
	config_.depleted.prismScaleMax = 0.14f;
	config_.depleted.prismLifeMin = 0.18f;
	config_.depleted.prismLifeMax = 0.36f;
	config_.depleted.sparkLength = 1.05f;
	config_.depleted.sparkLife = 0.16f;
	config_.depleted.accentColor = { 1.55f, 0.42f, 0.10f, 1.0f }; // 枯渇ショートオレンジ
}

void WeaponPurgeVfx::Initialize(DirectXCommon* dxCommon, SrvManager* srvManager)
{
	InitDefaults();
	LoadConfig();

	if (!dxCommon || !srvManager) return;

	TextureManager::GetInstance()->LoadTexture("sprites/white.png");
	TextureManager::GetInstance()->LoadTexture("line_glow.png");

	struct VertexData { Vector4 position; Vector2 texcoord; Vector3 normal; };
	/// <summary>
	/// 武器パージVFX描画用のマテリアル定数バッファ構造体。
	/// </summary>
	struct MatCB {
		Vector4 color;
		int32_t selectLightings;
		int32_t enableLightingAsInt;
		float padding;
		float alphaReference;
		Matrix4x4 uvTransform;
	};
	MatCB mat{};
	mat.color = { 1.0f, 1.0f, 1.0f, 1.0f };
	mat.selectLightings = 2;
	mat.enableLightingAsInt = 0;
	mat.alphaReference = 0.0f;
	mat.uvTransform = Matrix4x4::Identity();

	// 正四面体3Dプリズム頂点
	const Vector3 v0 = {  0.000f,  1.000f,  0.000f };
	const Vector3 v1 = {  0.943f, -0.333f,  0.000f };
	const Vector3 v2 = { -0.471f, -0.333f,  0.816f };
	const Vector3 v3 = { -0.471f, -0.333f, -0.816f };
	auto addTri = [](std::vector<VertexData>& out, const Vector3& a, const Vector3& b, const Vector3& c) {
		Vector3 n = Vector3::Cross(b - a, c - a);
		float len = n.Length();
		if (len > 1e-4f) n = n / len;
		else n = { 0.0f, 1.0f, 0.0f };
		out.push_back({ { a.x, a.y, a.z, 1.0f }, { 0.5f, 0.0f }, n });
		out.push_back({ { b.x, b.y, b.z, 1.0f }, { 1.0f, 1.0f }, n });
		out.push_back({ { c.x, c.y, c.z, 1.0f }, { 0.0f, 1.0f }, n });
	};
	std::vector<VertexData> prismVerts;
	prismVerts.reserve(12);
	addTri(prismVerts, v0, v1, v2);
	addTri(prismVerts, v0, v2, v3);
	addTri(prismVerts, v0, v3, v1);
	addTri(prismVerts, v1, v3, v2);

	prismRenderer_.Initialize(dxCommon, srvManager, kMaxPrisms);
	prismRenderer_.CreateVertexBuffer(prismVerts.data(), static_cast<uint32_t>(prismVerts.size()), sizeof(VertexData));
	prismRenderer_.CreateMaterialBuffer(sizeof(MatCB), &mat);

	// ビルボード用横長スパーククワッド
	std::vector<VertexData> quadVerts = {
		{ { -1.0f,  1.0f, 0.0f, 1.0f }, { 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
		{ {  1.0f,  1.0f, 0.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
		{ { -1.0f, -1.0f, 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f } },
		{ {  1.0f,  1.0f, 0.0f, 1.0f }, { 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
		{ {  1.0f, -1.0f, 0.0f, 1.0f }, { 1.0f, 1.0f }, { 0.0f, 0.0f, 1.0f } },
		{ { -1.0f, -1.0f, 0.0f, 1.0f }, { 0.0f, 1.0f }, { 0.0f, 0.0f, 1.0f } },
	};
	sparkRenderer_.Initialize(dxCommon, srvManager, kMaxSparks);
	sparkRenderer_.CreateVertexBuffer(quadVerts.data(), static_cast<uint32_t>(quadVerts.size()), sizeof(VertexData));
	sparkRenderer_.CreateMaterialBuffer(sizeof(MatCB), &mat);

	isInitialized_ = true;
}

void WeaponPurgeVfx::Clear()
{
	purgedParts_.clear();
	prisms_.clear();
	sparks_.clear();
	prismCount_ = 0;
	sparkCount_ = 0;
}

bool WeaponPurgeVfx::LoadConfig(const std::string& filepath)
{
	std::ifstream ifs(filepath);
	if (!ifs.is_open()) {
		return false;
	}
	try {
		nlohmann::json root;
		ifs >> root;
		if (root.contains("manual")) {
			ReadModeParams(root["manual"], config_.manual);
		}
		if (root.contains("depleted")) {
			ReadModeParams(root["depleted"], config_.depleted);
		}
		return true;
	} catch (...) {
		return false;
	}
}

bool WeaponPurgeVfx::SaveConfig(const std::string& filepath) const
{
	try {
		std::filesystem::path p(filepath);
		if (p.has_parent_path()) {
			std::filesystem::create_directories(p.parent_path());
		}
		nlohmann::json root;
		root["manual"] = WriteModeParams(config_.manual);
		root["depleted"] = WriteModeParams(config_.depleted);
		std::ofstream ofs(filepath);
		if (!ofs.is_open()) return false;
		ofs << root.dump(4);
		return true;
	} catch (...) {
		return false;
	}
}

void WeaponPurgeVfx::DecomposeWorldMatrix(const Matrix4x4& mat, Vector3& outPos, Quaternion& outRot, Vector3& outScale)
{
	outPos = { mat.m[3][0], mat.m[3][1], mat.m[3][2] };

	Vector3 rx = { mat.m[0][0], mat.m[0][1], mat.m[0][2] };
	Vector3 ry = { mat.m[1][0], mat.m[1][1], mat.m[1][2] };
	Vector3 rz = { mat.m[2][0], mat.m[2][1], mat.m[2][2] };

	float sx = rx.Length();
	float sy = ry.Length();
	float sz = rz.Length();
	outScale = {
		(sx > 1e-4f) ? sx : 1.0f,
		(sy > 1e-4f) ? sy : 1.0f,
		(sz > 1e-4f) ? sz : 1.0f
	};

	if (sx > 1e-4f) rx = rx / sx; else rx = { 1.0f, 0.0f, 0.0f };
	if (sy > 1e-4f) ry = ry / sy; else ry = { 0.0f, 1.0f, 0.0f };
	if (sz > 1e-4f) rz = rz / sz; else rz = { 0.0f, 0.0f, 1.0f };

	// 左手座標系・行ベクトル規約 (v * R) に合わせて回転行列をクォータニオンへ変換
	// Quaternion::ToMatrix() の転置関係に一致するよう要素を対応させる
	float m00 = rx.x, m01 = rx.y, m02 = rx.z;
	float m10 = ry.x, m11 = ry.y, m12 = ry.z;
	float m20 = rz.x, m21 = rz.y, m22 = rz.z;

	float trace = m00 + m11 + m22;
	Quaternion q;
	if (trace > 0.0f) {
		float s = std::sqrtf(trace + 1.0f) * 2.0f;
		q.w = 0.25f * s;
		q.x = (m12 - m21) / s;
		q.y = (m20 - m02) / s;
		q.z = (m01 - m10) / s;
	} else if (m00 > m11 && m00 > m22) {
		float s = std::sqrtf(1.0f + m00 - m11 - m22) * 2.0f;
		q.w = (m12 - m21) / s;
		q.x = 0.25f * s;
		q.y = (m01 + m10) / s;
		q.z = (m20 + m02) / s;
	} else if (m11 > m22) {
		float s = std::sqrtf(1.0f + m11 - m00 - m22) * 2.0f;
		q.w = (m20 - m02) / s;
		q.x = (m01 + m10) / s;
		q.y = 0.25f * s;
		q.z = (m12 + m21) / s;
	} else {
		float s = std::sqrtf(1.0f + m22 - m00 - m11) * 2.0f;
		q.w = (m01 - m10) / s;
		q.x = (m20 + m02) / s;
		q.y = (m12 + m21) / s;
		q.z = 0.25f * s;
	}
	outRot = q.Normalized();
}

void WeaponPurgeVfx::Spawn(const SpawnRequest& request, Object3dCommon* object3dCommon)
{
	if (!isInitialized_ || !object3dCommon) return;

	const ModeParams& params = request.isDepleted ? config_.depleted : config_.manual;
	auto* modelMgr = ModelManager::GetInstance();

	for (const auto& snap : request.parts) {
		if (snap.modelName.empty()) continue;
		if (modelMgr) {
			modelMgr->LoadModel(snap.modelName);
			if (!modelMgr->FindModel(snap.modelName)) continue;
		}

		// 上限超過時は最も古いパーツを削除
		if (purgedParts_.size() >= kMaxPurgedParts) {
			purgedParts_.erase(purgedParts_.begin());
		}

		PurgedPart part;
		part.object = std::make_unique<Object3d>();
		part.object->Initialize(object3dCommon);
		part.object->SetModel(snap.modelName);
		part.object->SetEnableLighting(true);
		part.object->SetSelectLightings(Object3d::LightingMode::kWeaponMissileCyber); // メモリ武装と同等の発光シェーダー
		part.object->SetEnvironmentCoefficient(0.0f);

		DecomposeWorldMatrix(snap.worldMatrix, part.position, part.rotation, part.baseScale);
		part.initialPosition = part.position;
		part.initialVisualCenter = snap.visualCenterPos;

		// 分離時の前進軸を正規化して保持（自機の上下左右操作に引っ張られず前進慣性のみ引き継ぐため）
		Vector3 fwd = request.forwardAxis;
		float fwdLen = fwd.Length();
		part.forwardAxis = (fwdLen > 1e-4f) ? (fwd / fwdLen) : Vector3{ 0.0f, 0.0f, 1.0f };

		// 部位別の分離ベクトルを算出（上向き初速はワールドY基準にして重力放物線を自然に見せる）
		const Vector3 worldUp = { 0.0f, 1.0f, 0.0f };
		Vector3 ejectVel = { 0.0f, 0.0f, 0.0f };
		Vector3 spinAxis = { 1.0f, 0.2f, 0.1f };
		switch (snap.slot) {
		case PartSlot::kLeftTip:
			ejectVel = request.rightAxis * (-params.outwardSpeed * (0.9f + Rand01() * 0.25f))
				+ worldUp * (params.wingUpSpeed + RandSigned() * 0.6f)
				+ part.forwardAxis * (-params.backwardSpeed * (0.9f + Rand01() * 0.2f));
			spinAxis = { 0.35f + RandSigned() * 0.3f, 0.25f + RandSigned() * 0.3f, 1.0f };
			break;
		case PartSlot::kRightTip:
			ejectVel = request.rightAxis * (params.outwardSpeed * (0.9f + Rand01() * 0.25f))
				+ worldUp * (params.wingUpSpeed + RandSigned() * 0.6f)
				+ part.forwardAxis * (-params.backwardSpeed * (0.9f + Rand01() * 0.2f));
			spinAxis = { 0.35f + RandSigned() * 0.3f, -0.25f + RandSigned() * 0.3f, -1.0f };
			break;
		case PartSlot::kBodyWeapon:
		default:
			ejectVel = request.rightAxis * (RandSigned() * 2.0f)
				+ worldUp * (params.bodyUpSpeed * (0.9f + Rand01() * 0.25f))
				+ part.forwardAxis * (-params.backwardSpeed * (1.0f + Rand01() * 0.2f));
			spinAxis = { 1.0f, RandSigned() * 0.4f, RandSigned() * 0.4f };
			break;
		}

		float axisLen = spinAxis.Length();
		part.spinAxis = (axisLen > 1e-4f) ? (spinAxis / axisLen) : Vector3{ 1.0f, 0.0f, 0.0f };
		part.spinSpeed = params.spinSpeedMin + Rand01() * (std::max)(0.0f, params.spinSpeedMax - params.spinSpeedMin);
		part.velocity = ejectVel;
		part.weaponColor = request.weaponColor;
		part.life = 0.0f;
		part.maxLife = (std::max)(0.1f, params.partLife);
		part.trailAccum = 0.0f;
		part.flickerPhase = Rand01() * 6.2831853f;
		part.isDepleted = request.isDepleted;

		part.object->SetTranslate(part.position);
		part.object->SetRotationQuaternion(part.rotation);
		part.object->SetScale(part.baseScale);
		part.object->SetColor(params.accentColor);
		part.object->Update();

		// 分離瞬間のバーストパーティクル発生
		Vector3 ejectDir = ejectVel;
		float vLen = ejectDir.Length();
		if (vLen > 1e-4f) ejectDir = ejectDir / vLen;
		else ejectDir = request.forwardAxis * (-1.0f);
		EmitBurstParticles(snap.visualCenterPos, ejectDir, request.weaponColor, params, request.isDepleted);

		purgedParts_.push_back(std::move(part));
	}
}

void WeaponPurgeVfx::EmitBurstParticles(const Vector3& center, const Vector3& ejectDir, const Vector4& weaponColor, const ModeParams& params, bool isDepleted)
{
	Vector4 mainColor = {
		weaponColor.x * 1.40f + 0.04f,
		weaponColor.y * 1.40f + 0.04f,
		weaponColor.z * 1.40f + 0.04f,
		1.0f
	};
	Vector4 mainEndColor = {
		weaponColor.x * params.endColorScale,
		weaponColor.y * params.endColorScale,
		weaponColor.z * params.endColorScale,
		0.0f
	};
	Vector4 accentEnd = {
		params.accentColor.x * 0.65f,
		params.accentColor.y * 0.55f,
		params.accentColor.z * 0.55f,
		0.0f
	};

	for (int i = 0; i < params.burstPrismCount; ++i) {
		if (prisms_.size() >= kMaxPrisms) break;

		float phi = Rand01() * 6.2831853f;
		float cosT = RandSigned();
		float sinT = std::sqrtf((std::max)(0.0f, 1.0f - cosT * cosT));
		Vector3 dir = { sinT * std::cosf(phi), cosT, sinT * std::sinf(phi) };
		Vector3 velDir = dir * 0.72f + ejectDir * 0.55f;

		bool useAccent = isDepleted ? (i % 2 == 0) : (i % 4 == 0);
		PrismParticle p;
		p.position = center + dir * (0.14f + Rand01() * 0.25f);
		p.velocity = velDir * (3.0f + Rand01() * 5.8f);
		p.rotation = { Rand01() * 6.28f, Rand01() * 6.28f, Rand01() * 6.28f };
		p.rotSpeed = { RandSigned() * 14.0f, RandSigned() * 14.0f, RandSigned() * 14.0f };
		p.scale = params.prismScaleMin + Rand01() * (std::max)(0.0f, params.prismScaleMax - params.prismScaleMin);
		p.life = 0.0f;
		p.maxLife = params.prismLifeMin + Rand01() * (std::max)(0.0f, params.prismLifeMax - params.prismLifeMin);
		p.drag = isDepleted ? 3.2f : 2.3f;
		p.playerFollowRate = params.particleFollowRate;
		p.startColor = useAccent ? params.accentColor : mainColor;
		p.endColor = useAccent ? accentEnd : mainEndColor;
		prisms_.push_back(p);
	}

	for (int s = 0; s < params.burstSparkCount; ++s) {
		if (sparks_.size() >= kMaxSparks) break;

		bool useAccent = isDepleted ? (s % 2 == 0) : (s == 0);
		SparkParticle sp;
		sp.position = center + Vector3{ RandSigned() * 0.28f, RandSigned() * 0.28f, RandSigned() * 0.28f };
		sp.velocity = ejectDir * (2.5f + Rand01() * 4.5f) + Vector3{ RandSigned() * 4.0f, RandSigned() * 3.0f, RandSigned() * 2.5f };
		float len = params.sparkLength * (0.75f + Rand01() * 0.55f);
		sp.startScale = { len, useAccent ? 0.07f : 0.09f, 1.0f };
		sp.endScale = { len * 1.75f, 0.015f, 1.0f };
		sp.zRotation = Rand01() * 3.1415926f;
		sp.life = 0.0f;
		sp.maxLife = params.sparkLife * (0.8f + Rand01() * 0.4f);
		sp.playerFollowRate = params.particleFollowRate;
		sp.color = useAccent ? params.accentColor : mainColor;
		sparks_.push_back(sp);
	}
}

void WeaponPurgeVfx::EmitTrailParticles(const Vector3& center, const Vector3& partVel, const Vector4& weaponColor, const ModeParams& params, bool isDepleted)
{
	if (prisms_.size() < kMaxPrisms) {
		bool useAccent = isDepleted && (Rand01() < 0.55f);
		PrismParticle p;
		p.position = center + Vector3{ RandSigned() * 0.18f, RandSigned() * 0.18f, RandSigned() * 0.18f };
		p.velocity = partVel * 0.18f + Vector3{ RandSigned() * 2.2f, RandSigned() * 2.2f, RandSigned() * 2.2f };
		p.rotation = { Rand01() * 6.28f, Rand01() * 6.28f, Rand01() * 6.28f };
		p.rotSpeed = { RandSigned() * 12.0f, RandSigned() * 12.0f, RandSigned() * 12.0f };
		p.scale = (params.prismScaleMin + Rand01() * (std::max)(0.0f, params.prismScaleMax - params.prismScaleMin)) * 0.78f;
		p.life = 0.0f;
		p.maxLife = (params.prismLifeMin + Rand01() * (std::max)(0.0f, params.prismLifeMax - params.prismLifeMin)) * 0.75f;
		p.drag = 2.8f;
		p.playerFollowRate = params.particleFollowRate * 0.85f;
		p.startColor = useAccent ? params.accentColor : Vector4{ weaponColor.x * 1.3f, weaponColor.y * 1.3f, weaponColor.z * 1.3f, 0.95f };
		p.endColor = { weaponColor.x * 0.4f, weaponColor.y * 0.4f, weaponColor.z * 0.4f, 0.0f };
		prisms_.push_back(p);
	}

	// 弾切れ時は落下中にも時折ショートスパークを飛ばす
	if (isDepleted && sparks_.size() < kMaxSparks && Rand01() < 0.45f) {
		SparkParticle sp;
		sp.position = center + Vector3{ RandSigned() * 0.20f, RandSigned() * 0.20f, RandSigned() * 0.20f };
		sp.velocity = partVel * 0.15f + Vector3{ RandSigned() * 3.0f, RandSigned() * 2.5f, RandSigned() * 2.0f };
		sp.startScale = { params.sparkLength * 0.65f, 0.055f, 1.0f };
		sp.endScale = { params.sparkLength * 1.2f, 0.01f, 1.0f };
		sp.zRotation = Rand01() * 3.1415926f;
		sp.life = 0.0f;
		sp.maxLife = params.sparkLife * 0.65f;
		sp.playerFollowRate = params.particleFollowRate * 0.85f;
		sp.color = params.accentColor;
		sparks_.push_back(sp);
	}
}

void WeaponPurgeVfx::Update(float dt, const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix, const Matrix4x4& billboardMatrix, const Vector3& playerMoveDelta)
{
	if (!isInitialized_) return;

	// 1. 分離3Dパーツの物理移動・回転・色/フェード更新
	for (auto it = purgedParts_.begin(); it != purgedParts_.end(); ) {
		auto& part = *it;
		part.life += dt;
		if (part.life >= part.maxLife) {
			it = purgedParts_.erase(it);
			continue;
		}

		const ModeParams& params = part.isDepleted ? config_.depleted : config_.manual;
		float r = std::clamp(part.life / part.maxLife, 0.0f, 1.0f);

		// 自機の移動量のうち「前進方向（forwardAxis）成分」のみを慣性として引き継ぐ
		// （上下左右の回避移動に引っ張られず、純粋な重力落下軌道になる）
		float followRate = std::clamp(params.initialFollowRate - params.followDecayRate * part.life, 0.0f, 1.0f);
		float forwardDelta = playerMoveDelta.x * part.forwardAxis.x
			+ playerMoveDelta.y * part.forwardAxis.y
			+ playerMoveDelta.z * part.forwardAxis.z;
		if (forwardDelta > 0.0f) {
			part.position = part.position + part.forwardAxis * (forwardDelta * followRate);
		}

		// 水平・前後成分のみ空気抵抗を適用し、Y軸は重力加速度をそのまま台形積分で適用する
		float horizDamp = (std::max)(0.0f, 1.0f - params.drag * dt);
		part.velocity.x *= horizDamp;
		part.velocity.z *= horizDamp;

		float prevVy = part.velocity.y;
		part.velocity.y -= params.gravity * dt;

		part.position.x += part.velocity.x * dt;
		part.position.y += (prevVy + part.velocity.y) * 0.5f * dt;
		part.position.z += part.velocity.z * dt;

		// 回転更新
		Quaternion deltaRot = Quaternion::FromAxisAngle(part.spinAxis, part.spinSpeed * dt);
		part.rotation = Quaternion::Multiply(deltaRot, part.rotation).Normalized();

		// 終盤のスケール縮小＆アルファ減衰
		float fadeStart = std::clamp(params.fadeStartRatio, 0.05f, 0.95f);
		float fadeT = (r <= fadeStart) ? 0.0f : std::clamp((r - fadeStart) / (1.0f - fadeStart), 0.0f, 1.0f);
		float scaleMul = 1.0f - fadeT * fadeT * 0.85f;
		float alpha = 1.0f - fadeT;

		// カラー計算（分離直後のフラッシュ → 旧武器色 → 弾切れ時は明滅・減衰）
		Vector4 col = part.weaponColor;
		if (params.flashDuration > 0.001f && part.life < params.flashDuration) {
			float f = 1.0f - std::clamp(part.life / params.flashDuration, 0.0f, 1.0f);
			col.x = col.x + (params.accentColor.x - col.x) * f;
			col.y = col.y + (params.accentColor.y - col.y) * f;
			col.z = col.z + (params.accentColor.z - col.z) * f;
		} else {
			float bright = 1.0f + (params.endColorScale - 1.0f) * r;
			col.x *= bright;
			col.y *= bright;
			col.z *= bright;
		}

		// 弾切れ時の電子ショート風フリッカー
		if (params.flickerSpeed > 0.01f) {
			part.flickerPhase += dt * params.flickerSpeed;
			float wave = std::sinf(part.flickerPhase) * std::sinf(part.flickerPhase * 2.37f);
			if (wave > 0.55f) {
				col.x = params.accentColor.x;
				col.y = params.accentColor.y;
				col.z = params.accentColor.z;
			} else if (wave < -0.55f) {
				col.x *= 0.35f;
				col.y *= 0.35f;
				col.z *= 0.35f;
			}
		}
		col.w = alpha;

		if (part.object) {
			part.object->SetTranslate(part.position);
			part.object->SetRotationQuaternion(part.rotation);
			part.object->SetScale(part.baseScale * scaleMul);
			part.object->SetColor(col);
			part.object->Update();
		}

		// 飛行中トレイルパーティクル
		if (params.trailEmitInterval > 0.005f && r < 0.85f) {
			part.trailAccum += dt;
			if (part.trailAccum >= params.trailEmitInterval) {
				part.trailAccum -= params.trailEmitInterval;
				Vector3 visualPos = part.initialVisualCenter + (part.position - part.initialPosition);
				EmitTrailParticles(visualPos, part.velocity, part.weaponColor, params, part.isDepleted);
			}
		}

		++it;
	}

	Matrix4x4 vpMatrix = viewMatrix * projectionMatrix;

	// 2. 3Dプリズム破片の更新
	prismCount_ = 0;
	auto* prismBuf = prismRenderer_.GetInstancingData();
	for (auto it = prisms_.begin(); it != prisms_.end(); ) {
		it->life += dt;
		if (it->life >= it->maxLife) {
			it = prisms_.erase(it);
			continue;
		}

		if (it->playerFollowRate > 0.0f) {
			it->position = it->position + playerMoveDelta * it->playerFollowRate;
		}
		it->position = it->position + it->velocity * dt;
		it->velocity = it->velocity * (std::max)(0.0f, 1.0f - it->drag * dt);
		it->rotation = it->rotation + it->rotSpeed * dt;

		float r = std::clamp(it->life / it->maxLife, 0.0f, 1.0f);
		float sc = it->scale * (1.0f - r * r);

		if (prismBuf && prismCount_ < kMaxPrisms) {
			Matrix4x4 world = Matrix4x4::Scale({ sc, sc, sc })
				* Matrix4x4::RotateX(it->rotation.x)
				* Matrix4x4::RotateY(it->rotation.y)
				* Matrix4x4::RotateZ(it->rotation.z)
				* Matrix4x4::Translation(it->position);
			prismBuf[prismCount_].World = world;
			prismBuf[prismCount_].WVP = world * vpMatrix;

			float alphaFade = (r < 0.6f) ? 1.0f : (1.0f - (r - 0.6f) / 0.4f);
			prismBuf[prismCount_].color = {
				it->startColor.x + (it->endColor.x - it->startColor.x) * r,
				it->startColor.y + (it->endColor.y - it->startColor.y) * r,
				it->startColor.z + (it->endColor.z - it->startColor.z) * r,
				it->startColor.w * alphaFade
			};
			++prismCount_;
		}
		++it;
	}

	// 3. デジタルスパークの更新
	sparkCount_ = 0;
	auto* sparkBuf = sparkRenderer_.GetInstancingData();
	for (auto it = sparks_.begin(); it != sparks_.end(); ) {
		it->life += dt;
		if (it->life >= it->maxLife) {
			it = sparks_.erase(it);
			continue;
		}

		if (it->playerFollowRate > 0.0f) {
			it->position = it->position + playerMoveDelta * it->playerFollowRate;
		}
		it->position = it->position + it->velocity * dt;
		float r = std::clamp(it->life / it->maxLife, 0.0f, 1.0f);
		Vector3 sc = {
			it->startScale.x + (it->endScale.x - it->startScale.x) * r,
			it->startScale.y + (it->endScale.y - it->startScale.y) * r,
			1.0f
		};

		if (sparkBuf && sparkCount_ < kMaxSparks) {
			Matrix4x4 world = Matrix4x4::Scale(sc)
				* Matrix4x4::RotateZ(it->zRotation)
				* billboardMatrix
				* Matrix4x4::Translation(it->position);
			sparkBuf[sparkCount_].World = world;
			sparkBuf[sparkCount_].WVP = world * vpMatrix;
			sparkBuf[sparkCount_].color = {
				it->color.x,
				it->color.y,
				it->color.z,
				it->color.w * (1.0f - r)
			};
			++sparkCount_;
		}
		++it;
	}
}

void WeaponPurgeVfx::Draw(Object3dCommon* object3dCommon)
{
	if (!isInitialized_) return;

	if (!purgedParts_.empty()) {
		if (object3dCommon) object3dCommon->SetCommonDrawSetting();
		for (const auto& part : purgedParts_) {
			if (part.object && part.object->GetColor().w > 0.01f) {
				part.object->Draw();
			}
		}
	}

	auto* texMgr = TextureManager::GetInstance();
	if (!texMgr) return;

	if (sparkCount_ > 0) {
		sparkRenderer_.Draw(sparkCount_, texMgr->GetSrvIndex("line_glow.png"), BlendMode::kAdditive);
	}
	if (prismCount_ > 0) {
		prismRenderer_.Draw(prismCount_, texMgr->GetSrvIndex("sprites/white.png"), BlendMode::kAdditive);
	}
}

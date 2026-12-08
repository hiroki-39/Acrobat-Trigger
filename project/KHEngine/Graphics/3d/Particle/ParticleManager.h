#pragma once
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/3d/Particle/ParticleEmitter.h"
#include "KHEngine/Graphics/3d/Particle/ParticleRenderer.h"
#include "KHEngine/Graphics/Resource/Descriptor/SrvManager.h"
#include "KHEngine/Math/MathCommon.h"
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace KHEngine {



/// <summary>
/// パーティクルアセットとエミッター群の生成・更新・描画を管理するシングルトンクラス。
/// </summary>
class ParticleManager {
public:
  // Passkey Idiom（クラス内部からの std::make_unique のみ許可する鍵クラス）
  class ConstructorKey {
  private:
    ConstructorKey() = default;
    friend class ParticleManager;
  };

  explicit ParticleManager(ConstructorKey) {}
  ~ParticleManager() = default;

  ParticleManager(const ParticleManager&) = delete;
  ParticleManager& operator=(const ParticleManager&) = delete;

  static ParticleManager *GetInstance();

  // 初期化関連
  void RegisterQuad(const std::string &name,
                    const std::string &textureFilePath);
  void RegisterRing(const std::string &name, const std::string &textureFilePath,
                    uint32_t division = 32, float innerRadius = 0.5f,
                    float outerRadius = 1.0f);
  void RegisterCylinder(const std::string &name, const std::string &textureFilePath,
                        uint32_t division = 32, float topRadius = 1.0f,
                        float bottomRadius = 1.0f, float height = 3.0f);
  void SetupRendererFromAsset(ParticleRenderer &renderer,
                              const std::string &name, DirectXCommon *dxCommon,
                              SrvManager *srvManager, uint32_t maxInstances);

  // マテリアルの更新（UVスクロールや色変更などに使用）
  void UpdateMaterial(ParticleRenderer &renderer, const Vector4& color, const Matrix4x4& uvTransform);

  // エミッター（旧システム）の生成管理
  ParticleEmitter &CreateEmitter();

  // 全体の更新（一括で更新したい場合に使用可能）
  void Update(float dt);

  // ゲッター
  const std::vector<std::unique_ptr<ParticleEmitter>> &GetEmitters() const {
    return emitters_;
  }

private:
  /// <summary>
  /// パーティクル描画用メッシュの頂点データ構造体。
  /// </summary>
  struct ParticleVertex {
    Vector4 position;
    Vector2 texcoord;
    Vector3 normal;
  };

  /// <summary>
  /// パーティクル形状頂点とテクスチャパスをまとめたアセット構造体。
  /// </summary>
  struct ParticleAsset {
    std::vector<ParticleVertex> vertices;
    std::string textureFilePath;
  };

  /// <summary>
  /// パーティクル描画用のマテリアル定数バッファ構造体。
  /// </summary>
  struct Material {
    Vector4 color;
    int32_t selectLightings;
    int32_t enableLightingAsInt;
    float padding;
    float alphaReference;
    Matrix4x4 uvTransform;
  };

  std::map<std::string, ParticleAsset> assets_;
  std::vector<std::unique_ptr<ParticleEmitter>> emitters_;

  static std::unique_ptr<ParticleManager> sInstance;
};

} // namespace KHEngine

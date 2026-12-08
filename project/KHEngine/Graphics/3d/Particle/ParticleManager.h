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



class ParticleManager {
public:
  // Passkey Idiom（クラス内部からの std::make_unique のみ許可する鍵クラス）
  class ConstructorKey {
  private:
    /// <summary>
    /// ConstructorKeyのコンストラクタ。
    /// </summary>
    ConstructorKey() = default;
    friend class ParticleManager;
  };

  /// <summary>
  /// ParticleManagerのコンストラクタ。
  /// </summary>
  explicit ParticleManager(ConstructorKey) {}

  /// <summary>
  /// ParticleManagerのデストラクタ。
  /// </summary>
  ~ParticleManager() = default;

  /// <summary>
  /// ParticleManagerのコンストラクタ。
  /// </summary>
  ParticleManager(const ParticleManager&) = delete;
  ParticleManager& operator=(const ParticleManager&) = delete;

  static ParticleManager *GetInstance();

  // 初期化関連
  void RegisterQuad(const std::string &name,
                    const std::string &textureFilePath);

  /// <summary>
  /// リングの登録を行う。
  /// </summary>
  /// <param name="name">名前</param>
  /// <param name="textureFilePath">textureファイルパス</param>
  /// <param name="division">division</param>
  /// <param name="innerRadius">inner半径</param>
  /// <param name="outerRadius">outer半径</param>
  void RegisterRing(const std::string &name, const std::string &textureFilePath,
                    uint32_t division = 32, float innerRadius = 0.5f,
                    float outerRadius = 1.0f);

  /// <summary>
  /// Cylinderの登録を行う。
  /// </summary>
  /// <param name="name">名前</param>
  /// <param name="textureFilePath">textureファイルパス</param>
  /// <param name="division">division</param>
  /// <param name="topRadius">top半径</param>
  /// <param name="bottomRadius">bottom半径</param>
  /// <param name="height">height</param>
  void RegisterCylinder(const std::string &name, const std::string &textureFilePath,
                        uint32_t division = 32, float topRadius = 1.0f,
                        float bottomRadius = 1.0f, float height = 3.0f);

  /// <summary>
  /// SetupRendererFromアセット処理を行う。
  /// </summary>
  /// <param name="renderer">renderer</param>
  /// <param name="name">名前</param>
  /// <param name="dxCommon">DirectXCommonインスタンス</param>
  /// <param name="srvManager">SrvManagerインスタンス</param>
  /// <param name="maxInstances">maxInstances</param>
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
  struct ParticleVertex {
    Vector4 position;
    Vector2 texcoord;
    Vector3 normal;
  };

  struct ParticleAsset {
    std::vector<ParticleVertex> vertices;
    std::string textureFilePath;
  };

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

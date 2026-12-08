#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>
#include <string>
#include "KHEngine/Scene/LevelLoader.h"
#include "KHEngine/Math/CollisionMath.h"

/// <summary>
/// ステージ上の障害物オブジェクトの描画およびメッシュ当たり判定を管理するクラス。
/// </summary>
class Obstacle {
public:
    void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& pos, const KHEngine::Vector3& scale, const KHEngine::Vector3& rotation, const std::string& fileName, uint32_t skyboxTexIndex, const KHEngine::LevelCollider& colliderInfo, bool isDestructible = true);
    
    
    void Update();
    

    
    void Update3DObjectOnly() {
        if (object_) object_->Update();
        if (colliderObject_) colliderObject_->Update();
    }
    
    void Draw();
    void DrawCollider(); 
    void OnCollision(float damage = 1.0f); 
    void Kill(); 
    void StartShrink(); // リング用の縮小アニメーション開始

    void SetSpawnProgress(float progress) { spawnProgress_ = progress; }
    void SetTexturePath(const std::string& path);

    
    const KHEngine::Vector3& GetPosition() const { return position_; }
    const KHEngine::LevelCollider& GetCollider() const { return collider_; }
    bool IsDead() const { return isDead_; }
    KHEngine::Object3d* GetObject3d() const { return object_.get(); }

    
    // プレイヤー（球またはOBB）との衝突判定（法線・めり込み深さを取得）
    bool CheckCollisionWithSphere(const KHEngine::Sphere& sphere, KHEngine::CollisionResult* outResult) const;
    bool CheckCollisionWithOBB(const KHEngine::OBB& obb, KHEngine::CollisionResult* outResult, std::vector<KHEngine::Triangle>* outTestedTriangles = nullptr, std::vector<KHEngine::Triangle>* outHitTriangles = nullptr) const;

    bool CheckCollision(const KHEngine::Sphere& bulletSphere) const;
    bool CheckRaycast(const KHEngine::Ray& ray, float* outDist) const;

    bool HasMeshCollider() const { return hasMeshCollider_; }
    size_t GetMeshTriangleCount() const { EnsureTriangles(); return triangles_.size(); }

private:
    std::unique_ptr<KHEngine::Object3d> object_;
    std::unique_ptr<KHEngine::Object3d> colliderObject_; 
    KHEngine::Vector3 position_;
    KHEngine::Vector3 rotation_;
    KHEngine::LevelCollider collider_; 
    bool isDead_ = false;
    bool isVisible_ = true;
    bool isDestructible_ = true;
    bool isShrinking_ = false;
    float shrinkScale_ = 1.0f;
    KHEngine::Vector3 baseScale_;
    
    float spawnProgress_ = 0.0f;
    std::string texturePath_;
    
    // メッシュコリジョン用データ
    mutable std::vector<KHEngine::Triangle> triangles_;
    mutable KHEngine::AABB broadAABB_;
    mutable bool hasMeshCollider_ = false;
    mutable bool isTrianglesInitialized_ = false;

    void EnsureTriangles() const;
};

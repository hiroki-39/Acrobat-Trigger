#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include <memory>
#include <string>
#include "KHEngine/Scene/LevelLoader.h"
#include "KHEngine/Math/CollisionMath.h"

class Obstacle {
public:
    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="object3dCommon">Object3dCommonインスタンス</param>
    /// <param name="pos">座標</param>
    /// <param name="scale">スケール値</param>
    /// <param name="rotation">回転角</param>
    /// <param name="fileName">file名前</param>
    /// <param name="skyboxTexIndex">skyboxTexインデックス</param>
    /// <param name="colliderInfo">collider情報</param>
    /// <param name="isDestructible">isDestructible</param>
    void Initialize(KHEngine::Object3dCommon* object3dCommon, const KHEngine::Vector3& pos, const KHEngine::Vector3& scale, const KHEngine::Vector3& rotation, const std::string& fileName, uint32_t skyboxTexIndex, const KHEngine::LevelCollider& colliderInfo, bool isDestructible = true);
    
    
    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    void Update();
    

    
    /// <summary>
    /// 3DオブジェクトOnlyの更新を行う。
    /// </summary>
    void Update3DObjectOnly() {
        if (object_) object_->Update();
        if (colliderObject_) colliderObject_->Update();
    }
    
    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Draw();

    /// <summary>
    /// Colliderの描画を行う。
    /// </summary>
    void DrawCollider(); 

    /// <summary>
    /// 衝突発生時のコールバック処理を行う。
    /// </summary>
    /// <param name="damage">ダメージ量</param>
    void OnCollision(float damage = 1.0f); 

    /// <summary>
    /// Kill処理を行う。
    /// </summary>
    void Kill(); 

    /// <summary>
    /// Shrinkの開始を行う。
    /// </summary>
    void StartShrink(); // リング用の縮小アニメーション開始

    /// <summary>
    /// 生成進捗を設定する。
    /// </summary>
    /// <param name="progress">progress</param>
    void SetSpawnProgress(float progress) { spawnProgress_ = progress; }

    /// <summary>
    /// テクスチャパスを設定する。
    /// </summary>
    /// <param name="path">パス</param>
    void SetTexturePath(const std::string& path);

    
    /// <summary>
    /// 位置を取得する。
    /// </summary>
    /// <returns>取得した位置。</returns>
    const KHEngine::Vector3& GetPosition() const { return position_; }

    /// <summary>
    /// Colliderを取得する。
    /// </summary>
    /// <returns>取得したCollider。</returns>
    const KHEngine::LevelCollider& GetCollider() const { return collider_; }

    /// <summary>
    /// 死亡状態かどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsDead() const { return isDead_; }

    /// <summary>
    /// オブジェクト3dを取得する。
    /// </summary>
    /// <returns>取得したオブジェクト3d。</returns>
    KHEngine::Object3d* GetObject3d() const { return object_.get(); }

    
    // プレイヤー（球またはOBB）との衝突判定（法線・めり込み深さを取得）
    bool CheckCollisionWithSphere(const KHEngine::Sphere& sphere, KHEngine::CollisionResult* outResult) const;

    /// <summary>
    /// 衝突WithOBBの判定を行う。
    /// </summary>
    /// <param name="obb">obb</param>
    /// <param name="outResult">outResult</param>
    /// <param name="outTestedTriangles">outTestedTriangles</param>
    /// <param name="outHitTriangles">outヒットTriangles</param>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool CheckCollisionWithOBB(const KHEngine::OBB& obb, KHEngine::CollisionResult* outResult, std::vector<KHEngine::Triangle>* outTestedTriangles = nullptr, std::vector<KHEngine::Triangle>* outHitTriangles = nullptr) const;

    /// <summary>
    /// 衝突の判定を行う。
    /// </summary>
    /// <param name="bulletSphere">bulletSphere</param>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool CheckCollision(const KHEngine::Sphere& bulletSphere) const;

    /// <summary>
    /// レイキャストの判定を行う。
    /// </summary>
    /// <param name="ray">ray</param>
    /// <param name="outDist">outDist</param>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool CheckRaycast(const KHEngine::Ray& ray, float* outDist) const;

    /// <summary>
    /// メッシュColliderを保持しているかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool HasMeshCollider() const { return hasMeshCollider_; }

    /// <summary>
    /// メッシュTriangle個数を取得する。
    /// </summary>
    /// <returns>取得したメッシュTriangle個数。</returns>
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

    /// <summary>
    /// Trianglesの保証を行う。
    /// </summary>
    void EnsureTriangles() const;
};

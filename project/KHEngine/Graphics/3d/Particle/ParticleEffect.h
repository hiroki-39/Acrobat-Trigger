#pragma once
#include "KHEngine/Graphics/3d/Particle/ParticleEmitter.h"
#include "KHEngine/Graphics/3d/Particle/ParticleRenderer.h"
#include "KHEngine/Graphics/3d/Particle/ParticleManager.h"
#include "KHEngine/Graphics/Resource/Descriptor/SrvManager.h"
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include <vector>
#include <memory>
#include <string>

namespace KHEngine {


/**
 * @brief 複数のパーティクル（Plane, Ring, Cylinder）を組み合わせて
 * 1つの複雑なエフェクトを作るためのクラス
 */
class ParticleEffect {
public:
    struct Node {
        char name[64] = "Node";
        ParticleRenderer renderer;
        ParticleEmitter emitter;
        ParticleForGPU* instancingData = nullptr;
        uint32_t numInstance = 0;
        
        int shapeType = 0; // 0: Quad(Plane), 1: Ring, 2: Cylinder, 3: HexRing(Honeycomb)
        
        // アニメーション設定
        float uvScrollSpeed = 0.0f;
        float uvScrollOffset = 0.0f;
        bool enableColorAnim = false;
        float colorAnimSpeed = 2.0f;
        float colorTimer = 0.0f;
        Vector4 baseColor = { 1.0f, 1.0f, 1.0f, 1.0f };
        Vector4 startColor = { 1.0f, 1.0f, 1.0f, 1.0f };
        Vector4 endColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    /// <summary>
    /// ParticleEffectのコンストラクタ。
    /// </summary>
    ParticleEffect() = default;

    /// <summary>
    /// ParticleEffectのデストラクタ。
    /// </summary>
    ~ParticleEffect() = default;

    /// <summary>
    /// ParticleEffectのコンストラクタ。
    /// </summary>
    ParticleEffect(ParticleEffect&&) noexcept = default;
    ParticleEffect& operator=(ParticleEffect&&) noexcept = default;

    /// <summary>
    /// ParticleEffectのコンストラクタ。
    /// </summary>
    ParticleEffect(const ParticleEffect&) = delete;
    ParticleEffect& operator=(const ParticleEffect&) = delete;

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="dxCommon">DirectXCommonインスタンス</param>
    /// <param name="srvManager">SrvManagerインスタンス</param>
    void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="viewMatrix">view行列</param>
    /// <param name="projectionMatrix">projection行列</param>
    /// <param name="billboardMatrix">billboard行列</param>
    void Update(float dt, const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix, const Matrix4x4& billboardMatrix);

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Draw();
    
    // ImGuiによるエディタ描画
    void DrawImGui();

    // セーブ・ロード
    void SaveToJson(const std::string& filename);

    /// <summary>
    /// FromJSONの読み込みを行う。
    /// </summary>
    /// <param name="filename">ファイル名</param>
    void LoadFromJson(const std::string& filename);

    // ノード（エフェクトの層）を追加
    void AddNode(const std::string& name, int shapeType);
    
    // すべてのノードで放出（バースト）
    void Play();

    // エフェクト全体の発生位置を設定
    void SetPosition(const Vector3& pos);

    // エフェクト全体のベースカラーを設定
    void SetBaseColor(const Vector4& color);

    // 親行列設定（親子関係の構築）
    void SetParentMatrix(const Matrix4x4* parentMatrix);

    /// <summary>
    /// Parent行列を取得する。
    /// </summary>
    /// <returns>取得したParent行列。</returns>
    const Matrix4x4* GetParentMatrix() const { return parentMatrix_; }

    // 全ノードのパーティクルをクリア
    void ClearParticles();

    // ノードへのアクセス
    const std::vector<std::unique_ptr<Node>>& GetNodes() const { return nodes_; }

    /// <summary>
    /// Node個数を取得する。
    /// </summary>
    /// <returns>取得したNode個数。</returns>
    size_t GetNodeCount() const { return nodes_.size(); }

    /// <summary>
    /// Nodeを取得する。
    /// </summary>
    /// <returns>取得したNode。</returns>
    Node* GetNode(size_t index) { return index < nodes_.size() ? nodes_[index].get() : nullptr; }

    /// <summary>
    /// 全体UseBillboardを設定する。
    /// </summary>
    /// <param name="useBillboard">useBillboard</param>
    void SetAllUseBillboard(bool useBillboard) {
        for (auto& node : nodes_) {
            if (node) node->emitter.SetUseBillboard(useBillboard);
        }
    }

    /// <summary>
    /// 全体Particlesのオフセットを行う。
    /// </summary>
    /// <param name="offset">offset</param>
    void OffsetAllParticles(const Vector3& offset) {
        for (auto& node : nodes_) {
            if (node) node->emitter.OffsetParticles(offset);
        }
    }

    /// <summary>
    /// Nodesのクリアを行う。
    /// </summary>
    void ClearNodes() { nodes_.clear(); }

    /// <summary>
    /// SetupRendererForNode処理を行う。
    /// </summary>
    /// <param name="node">node</param>
    void SetupRendererForNode(Node* node);

private:
    std::vector<std::unique_ptr<Node>> nodes_;
    DirectXCommon* dxCommon_ = nullptr;
    SrvManager* srvManager_ = nullptr;
    uint32_t maxInstances_ = 1000;
    const Matrix4x4* parentMatrix_ = nullptr;
};

} // namespace KHEngine

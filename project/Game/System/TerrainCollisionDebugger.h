#pragma once
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/3d/Object/Object3dCommon.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Graphics/3d/Camera/Camera.h"
#include "KHEngine/Math/CollisionMath.h"
#include <vector>
#include <memory>

class TerrainCollisionDebugger {
public:
    /// <summary>
    /// シングルトンインスタンスを取得する。
    /// </summary>
    /// <returns>取得したシングルトンインスタンス。</returns>
    static TerrainCollisionDebugger* GetInstance();

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="dxCommon">DirectXCommonインスタンス</param>
    /// <param name="object3dCommon">Object3dCommonインスタンス</param>
    void Initialize(KHEngine::DirectXCommon* dxCommon, KHEngine::Object3dCommon* object3dCommon);
    
    // 毎フレームの判定前に呼び出し
    void BeginFrame();

    // 地形オブジェクトごとの判定結果を記録
    void RecordCollisionCheck(
        int modelTotalTriangles,
        const std::vector<KHEngine::Triangle>& testedTriangles,
        const std::vector<KHEngine::Triangle>& hitTriangles,
        const KHEngine::CollisionResult* result
    );

    // 毎フレームの判定終了後に呼び出し
    void EndFrame();

    // 3Dデバッグ描画（黄色/赤色の三角形、接触点マーカー、押し戻し法線ベクトル）
    void Draw(KHEngine::Camera* camera);

    // ImGuiリアルタイムモニター表示
    void DrawImGui();

    // ゲッター・セッター
    bool IsHit() const { return isHitThisFrame_; }

    /// <summary>
    /// デバッグ有効状態かどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsDebugEnabled() const { return isDebugEnabled_; }

    /// <summary>
    /// デバッグ有効状態を設定する。
    /// </summary>
    /// <param name="enable">有効化フラグ</param>
    void SetDebugEnabled(bool enable) { isDebugEnabled_ = enable; }

    /// <summary>
    /// デバッグ有効状態の有効／無効を切り替える。
    /// </summary>
    void ToggleDebugEnabled() { isDebugEnabled_ = !isDebugEnabled_; }

    /// <summary>
    /// 表示ImGuiMonitorかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsShowImGuiMonitor() const { return showImGuiMonitor_; }

    /// <summary>
    /// 表示ImGuiMonitorを設定する。
    /// </summary>
    /// <param name="show">show</param>
    void SetShowImGuiMonitor(bool show) { showImGuiMonitor_ = show; }

    /// <summary>
    /// ImGuiMonitorの有効／無効を切り替える。
    /// </summary>
    void ToggleImGuiMonitor() { showImGuiMonitor_ = !showImGuiMonitor_; }

    /// <summary>
    /// LastヒットResultを取得する。
    /// </summary>
    /// <returns>取得したLastヒットResult。</returns>
    const KHEngine::CollisionResult& GetLastHitResult() const { return lastHitResult_; }

private:
    /// <summary>
    /// TerrainCollisionDebuggerのコンストラクタ。
    /// </summary>
    TerrainCollisionDebugger() = default;

    /// <summary>
    /// TerrainCollisionDebuggerのデストラクタ。
    /// </summary>
    ~TerrainCollisionDebugger() = default;

    /// <summary>
    /// TerrainCollisionDebuggerのコンストラクタ。
    /// </summary>
    TerrainCollisionDebugger(const TerrainCollisionDebugger&) = delete;
    TerrainCollisionDebugger& operator=(const TerrainCollisionDebugger&) = delete;

    KHEngine::DirectXCommon* dxCommon_ = nullptr;
    KHEngine::Object3dCommon* object3dCommon_ = nullptr;

    // 頂点構造体
    struct VertexData {
        KHEngine::Vector4 position;
        KHEngine::Vector2 texcoord;
        KHEngine::Vector3 normal;
    };

    // TransformationMatrix定数バッファ
    struct TransformationMatrix {
        KHEngine::Matrix4x4 WVP;
        KHEngine::Matrix4x4 World;
        KHEngine::Matrix4x4 WorldInverseTranspose;
    };

    // Material定数バッファ
    struct MaterialData {
        KHEngine::Vector4 color;
        int32_t enableLighting;
        float padding0[3];
        KHEngine::Matrix4x4 uvTransform;
        int32_t selectLightings;
        float shininess;
        float environmentCoefficient;
        float fresnelF0;
        KHEngine::Vector3 specularColor;
    };

    static const size_t kMaxDebugTriangles = 3000;
    static const size_t kMaxDebugVertices = kMaxDebugTriangles * 3;

    Microsoft::WRL::ComPtr<ID3D12Resource> vertexBuffer_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
    VertexData* mappedVertices_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> wvpBuffer_;
    TransformationMatrix* mappedWvp_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> materialBuffer_;
    MaterialData* mappedMaterial_ = nullptr;

    // 接触点マーカーおよび法線ベクトル用3Dオブジェクト
    std::unique_ptr<KHEngine::Object3d> hitMarkerSphere_;
    std::unique_ptr<KHEngine::Object3d> normalVectorCylinder_;

    // フレーム毎の集計データ
    int totalStageTriangles_ = 0;
    int totalTestedTriangles_ = 0;
    int totalHitTriangles_ = 0;
    bool isHitThisFrame_ = false;
    KHEngine::CollisionResult lastHitResult_{};

    std::vector<KHEngine::Triangle> testedTriangles_;
    std::vector<KHEngine::Triangle> hitTriangles_;

    // 表示トグルフラグ
    bool isDebugEnabled_ = true;             // デバッグ可視化全体ON/OFF
    bool showTestedTriangles_ = true;        // 検査対象ポリゴン（黄色）
    bool showHitTriangles_ = true;           // 激突ポリゴン（赤色）
    bool showHitPointAndNormal_ = true;      // 接触点マーカー＆法線矢印
    bool showImGuiMonitor_ = true;           // ImGuiパネル表示（F6で表示切替）
    float hitHoldTimer_ = 0.0f;              // ヒット時の余韻表示タイマー
};

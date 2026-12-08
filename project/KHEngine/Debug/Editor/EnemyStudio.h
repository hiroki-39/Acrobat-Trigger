#pragma once
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/Resource/Descriptor/SrvManager.h"
#include "KHEngine/Graphics/3d/Camera/Camera.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Graphics/3d/Object/Object3dCommon.h"
#include "Game/Actor/Enemy/EnemyPresetManager.h"
#include "Game/Actor/Enemy/ArmoredTrainBoss.h"
#include <memory>
#include <string>
#include <vector>

namespace KHEngine {


/**
 * @brief ゲーム画面から独立した敵オーサリング専用スタジオ
 */
class EnemyStudio {
public:
    enum class EditorMode {
        kNormalEnemy, // 通常敵エディタ
        kBossTrain    // 装甲列車ボスエディタ
    };

    /// <summary>
    /// シングルトンインスタンスを取得する。
    /// </summary>
    /// <returns>取得したシングルトンインスタンス。</returns>
    static EnemyStudio* GetInstance();

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="dxCommon">DirectXCommonインスタンス</param>
    /// <param name="srvManager">SrvManagerインスタンス</param>
    /// <param name="object3dCommon">Object3dCommonインスタンス</param>
    void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager, Object3dCommon* object3dCommon);

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    void Update(float dt);

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Render();

    // ImGui ウィンドウ描画
    void DrawViewportWindow(); // エネミー画面（3Dビューポート）

    /// <summary>
    /// Controlウィンドウの描画を行う。
    /// </summary>
    void DrawControlWindow();  // エネミーエディター（設定・ファイル管理）

    // 表示フラグ
    bool IsShowViewport() const { return showViewport_; }

    /// <summary>
    /// 表示ビューポートを設定する。
    /// </summary>
    /// <param name="show">show</param>
    void SetShowViewport(bool show) { showViewport_ = show; }

    /// <summary>
    /// 表示エディタかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsShowEditor() const { return showEditor_; }

    /// <summary>
    /// 表示エディタを設定する。
    /// </summary>
    /// <param name="show">show</param>
    void SetShowEditor(bool show) { showEditor_ = show; }

    /// <summary>
    /// エディタモードを取得する。
    /// </summary>
    /// <returns>取得したエディタモード。</returns>
    EditorMode GetEditorMode() const { return editorMode_; }

    /// <summary>
    /// エディタモードを設定する。
    /// </summary>
    /// <param name="mode">mode</param>
    void SetEditorMode(EditorMode mode) { editorMode_ = mode; }

private:
    /// <summary>
    /// EnemyStudioのコンストラクタ。
    /// </summary>
    EnemyStudio() = default;

    /// <summary>
    /// EnemyStudioのデストラクタ。
    /// </summary>
    ~EnemyStudio() = default;

    /// <summary>
    /// EnemyStudioのコンストラクタ。
    /// </summary>
    EnemyStudio(const EnemyStudio&) = delete;
    EnemyStudio& operator=(const EnemyStudio&) = delete;

    /// <summary>
    /// 描画Targetsの生成を行う。
    /// </summary>
    void CreateRenderTargets();

    /// <summary>
    /// カメラ入力のハンドルを行う。
    /// </summary>
    /// <param name="contentWidth">contentWidth</param>
    /// <param name="contentHeight">contentHeight</param>
    void HandleCameraInput(float contentWidth, float contentHeight);

    /// <summary>
    /// PreviewObjectsの更新を行う。
    /// </summary>
    void RefreshPreviewObjects();

    // グリッド描画ヘルパー
    void DrawGridOverlay(const struct ImVec2& imagePos, const struct ImVec2& imageSize);

    /// <summary>
    /// 3DLineの描画を行う。
    /// </summary>
    /// <param name="drawList">drawリスト</param>
    /// <param name="start">start</param>
    /// <param name="end">end</param>
    /// <param name="vpMat">vpMat</param>
    /// <param name="minPos">min位置</param>
    /// <param name="size">サイズ</param>
    /// <param name="color">色（RGBA）</param>
    /// <param name="thickness">thickness</param>
    void Draw3DLine(struct ImDrawList* drawList, const Vector3& start, const Vector3& end,
                    const Matrix4x4& vpMat, const struct ImVec2& minPos, const struct ImVec2& size,
                    uint32_t color, float thickness = 1.0f);

private:
    DirectXCommon* dxCommon_ = nullptr;
    SrvManager* srvManager_ = nullptr;
    Object3dCommon* object3dCommon_ = nullptr;

    // オフスクリーン描画用リソース (1280 x 720)
    const uint32_t kWidth_ = 1280;
    const uint32_t kHeight_ = 720;

    Microsoft::WRL::ComPtr<ID3D12Resource> renderTextureResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvDescriptorHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle_{};
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle_{};
    uint32_t srvIndex_ = 0;
    D3D12_RESOURCE_STATES currentResourceState_ = D3D12_RESOURCE_STATE_RENDER_TARGET;

    D3D12_VIEWPORT viewport_{};
    D3D12_RECT scissorRect_{};

    // プレビュー用カメラ
    Camera camera_;
    Vector3 cameraTarget_ = { 0.0f, 0.0f, 0.0f };
    float cameraDistance_ = 18.0f;
    float cameraYaw_ = 0.0f;
    float cameraPitch_ = 0.35f;

    // プレビュー用3Dオブジェクト
    std::unique_ptr<Object3d> playerObj_;
    std::vector<std::unique_ptr<Object3d>> enemyObjs_;
    std::unique_ptr<Object3d> colliderSphereObj_;
    std::unique_ptr<Object3d> colliderBoxObj_;

    // 表示設定
    Vector4 backgroundColor_ = { 0.10f, 0.12f, 0.16f, 1.0f };
    bool showPlayer_ = true;
    Vector3 playerPosition_ = { 0.0f, 0.0f, -15.0f }; // 敵の手前に配置
    bool showCollider_ = false; // 当たり判定ブロック（デフォルト非表示）
    bool showFormation_ = true;
    bool showGrid_ = true;
    float gridSize_ = 30.0f;
    float gridSpacing_ = 2.0f;
    bool showAxisGizmo_ = true;
    bool showViewport_ = true;
    bool showEditor_ = true;
    bool playPreviewAnim_ = true; // 行動パターンのプレビューアニメーション再生
    float previewAnimTimer_ = 0.0f;

    // 編集ステータス
    EditorMode editorMode_ = EditorMode::kNormalEnemy;
    std::string currentPresetKey_ = "RUSHER";
    char newPresetKeyInput_[64] = "NEW_ENEMY";
    std::string statusMessage_ = "";
    float statusMessageTimer_ = 0.0f;

    // 装甲列車ボスプレビュー
    std::unique_ptr<ArmoredTrainBoss> previewBoss_;
    int selectedCarriageIndex_ = 1; // 選択中車両 (0〜3)
    int selectedTurretIndex_ = -1;
    int selectedMissilePodIndex_ = -1;

    /// <summary>
    /// ボスControlUIの描画を行う。
    /// </summary>
    void DrawBossControlUI();

    // 利用可能なモデル一覧
    std::vector<std::string> availableModels_;

    /// <summary>
    /// AvailableModelsの更新を行う。
    /// </summary>
    void RefreshAvailableModels();
};

} // namespace KHEngine

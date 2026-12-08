#pragma once
#include "KHEngine/Core/Graphics/DirectXCommon.h"
#include "KHEngine/Graphics/Resource/Descriptor/SrvManager.h"
#include "KHEngine/Graphics/3d/Camera/Camera.h"
#include "KHEngine/Graphics/3d/Particle/ParticleEffect.h"
#include "KHEngine/Graphics/3d/GPUParticle/GPUParticleSystem.h"
#include <memory>
#include <string>
#include <vector>

namespace KHEngine {


/**
 * @brief ゲーム画面から独立したエフェクト制作専用のプレビュースタジオ
 * CPUパーティクルおよびGPUパーティクルのリアルタイム編集・JSON保存をサポートします。
 */
class EffectStudio
{
public:
    /// <summary>
    /// シングルトンインスタンスを取得する。
    /// </summary>
    /// <returns>取得したシングルトンインスタンス。</returns>
    static EffectStudio* GetInstance();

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
    void Update(float dt);

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Render();

    // ImGui ウィンドウ描画
    void DrawViewportWindow(); // エフェクト画面（ビューポート）

    /// <summary>
    /// Controlウィンドウの描画を行う。
    /// </summary>
    void DrawControlWindow();  // エフェクト設定・ファイル管理ウィンドウ

    // プレビュー対象のエフェクトを取得
    ParticleEffect* GetPreviewEffect() { return &previewEffect_; }

    /// <summary>
    /// GPUパーティクルSystemを取得する。
    /// </summary>
    /// <returns>取得したGPUパーティクルSystem。</returns>
    GPUParticleSystem* GetGPUParticleSystem() { return &gpuParticleSystem_; }

    // ウィンドウ表示フラグ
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

    // ファイルスキャン
    void RefreshFileList();

    /// <summary>
    /// GPUファイルリストの更新を行う。
    /// </summary>
    void RefreshGPUFileList();

    // GPUパーティクルJSON保存・読込
    void SaveGPUJson(const std::string& filename);

    /// <summary>
    /// GPUJSONの読み込みを行う。
    /// </summary>
    /// <param name="filename">ファイル名</param>
    void LoadGPUJson(const std::string& filename);

    // カメラプリセット視点
    void SetCameraPresetView(int preset); // 0: 斜め(Iso), 1: 正面(Front), 2: 真上(Top), 3: 側面(Side)

    /// <summary>
    /// FocusOrigin処理を行う。
    /// </summary>
    void FocusOrigin();

private:
    /// <summary>
    /// EffectStudioのコンストラクタ。
    /// </summary>
    EffectStudio() = default;

    /// <summary>
    /// EffectStudioのデストラクタ。
    /// </summary>
    ~EffectStudio() = default;

    /// <summary>
    /// EffectStudioのコンストラクタ。
    /// </summary>
    EffectStudio(const EffectStudio&) = delete;
    EffectStudio& operator=(const EffectStudio&) = delete;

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
    /// GPUControlTabの描画を行う。
    /// </summary>
    void DrawGPUControlTab();

private:
    DirectXCommon* dxCommon_ = nullptr;
    SrvManager* srvManager_ = nullptr;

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
    float cameraDistance_ = 6.0f;
    float cameraYaw_ = 0.0f;
    float cameraPitch_ = 0.35f;

    // スムーズカメラ補間用の目標値
    Vector3 targetCameraTarget_ = { 0.0f, 0.0f, 0.0f };
    float targetCameraDistance_ = 6.0f;
    float targetCameraYaw_ = 0.0f;
    float targetCameraPitch_ = 0.35f;

    // ドラッグ継続用フラグ
    bool isDraggingOrbit_ = false;
    bool isDraggingPan_ = false;

    // プレビュー用エフェクト (CPU)
    ParticleEffect previewEffect_;

    // プレビュー用エフェクト (GPU)
    GPUParticleSystem gpuParticleSystem_;
    GPUEmitterData gpuEmitterData_;
    GPUParticleBlendMode gpuBlendMode_ = GPUParticleBlendMode::kAdd;
    bool isGPUMode_ = true; // デフォルトでGPUパーティクルモード
    bool gpuAutoEmit_ = true;
    float gpuEmitInterval_ = 0.5f;
    float gpuEmitTimer_ = 0.0f;

    // 再生コントロール
    bool autoLoop_ = true;
    float loopInterval_ = 1.5f;
    float loopTimer_ = 0.0f;
    float playbackSpeed_ = 1.0f;

    // 表示設定
    Vector4 backgroundColor_ = { 0.08f, 0.08f, 0.12f, 1.0f };
    bool showGrid_ = true;
    float gridSize_ = 80.0f;
    float gridSpacing_ = 2.0f;
    bool showAxisGizmo_ = true;
    bool showViewport_ = true;
    bool showEditor_ = true;

    // CPU JSON ファイル管理
    std::vector<std::string> jsonFiles_;
    int selectedFileIndex_ = -1;
    char saveAsFileName_[64] = "new_effect.json";
    std::string currentLoadedFile_ = "default_effect.json";

    // GPU JSON ファイル管理
    std::vector<std::string> gpuJsonFiles_;
    int selectedGpuFileIndex_ = -1;
    char saveGpuFileName_[64] = "cyber_explosion.json";
    std::string currentLoadedGpuFile_ = "cyber_voxel_explosion.json";

    std::string statusMessage_ = "";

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
};

} // namespace KHEngine

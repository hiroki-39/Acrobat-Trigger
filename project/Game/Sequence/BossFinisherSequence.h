#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Graphics/3d/Camera/Camera.h"
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include <vector>
#include <memory>
#include <array>
#include <string>
#include <functional>

class Player;
class ArmoredTrainBoss;
class RailCameraController;
namespace KHEngine { class Object3dCommon; }
namespace KHEngine { class ParticleEffect; }

/// <summary>
/// 電脳仮想空間の世界観に統一したボス撃破（処刑）シークエンス管理クラス
/// 設計仕様書（フェーズ①〜⑤）をカプセル化し、GamePlaySceneから独立して動作する。
/// </summary>
class BossFinisherSequence {
public:
    enum class Phase {
        kInactive = 0,                // 通常戦闘中（非アクティブ）
        kPhase1Transition,          // ① 処刑フェーズ移行 (HP1耐え、アーマーブレイク、赤メモリ強制吸収、武器オーバーライド)
        kPhase2AutoLockOn,         // ② 自動ロックオン・チャージ (スペース長押し、全車両コア順次ロック、FOV拡大、エネルギー収束)
        kPhase3FinisherFire,       // ③ 特殊弾発射 (スペース離す/0.5s救済、処刑ミサイル一斉射、ネオンマゼンタ軌跡、0.2sヒットストップ+衝撃波)
        kPhase4DataCollapse,       // ④ 処刑カメラ＆データ崩壊 (側面〜斜め前方回り込み、RGBグリッチ、ポリゴン/キューブ分解霧散)
        kPhase5MissionAccomplished,// ⑤ 任務完了表示 (戦闘HUDパージ、自機オーロラ夜空上昇旋回、サイバー調ブラケット+「任務完了」ネオン表示)
        kCompleted                    // シークエンス完了（リザルト画面展開へ引き渡す待機状態）
    };

    struct UIDrawContext;

    class IPhaseState {
    public:
        /// <summary>
        /// IPhaseStateのデストラクタ。
        /// </summary>
        virtual ~IPhaseState() = default;

        /// <summary>
        /// 毎フレームの更新処理を行う。
        /// </summary>
        /// <param name="seq">seq</param>
        /// <param name="dt">フレーム経過時間（秒）</param>
        /// <param name="boss">ボスインスタンス</param>
        /// <param name="player">プレイヤーインスタンス</param>
        /// <param name="inOutGameSpeed">inOutゲーム速度</param>
        virtual void Update(BossFinisherSequence& seq, float dt, ArmoredTrainBoss* boss, Player* player, float& inOutGameSpeed) = 0;

        /// <summary>
        /// 3Dの描画を行う。
        /// </summary>
        virtual void Draw3D(BossFinisherSequence&) {}

        /// <summary>
        /// UI要素の描画処理を行う。
        /// </summary>
        virtual void DrawUI(BossFinisherSequence&, const UIDrawContext&) {}

        /// <summary>
        /// フェーズを取得する。
        /// </summary>
        /// <returns>取得したフェーズ。</returns>
        virtual Phase GetPhase() const = 0;
    };

    /// <summary>
    /// BossFinisherSequenceのコンストラクタ。
    /// </summary>
    BossFinisherSequence();

    /// <summary>
    /// BossFinisherSequenceのデストラクタ。
    /// </summary>
    ~BossFinisherSequence();

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="object3dCommon">Object3dCommonインスタンス</param>
    /// <param name="camera">使用するカメラ</param>
    /// <param name="railCam">railCam</param>
    /// <param name="skyboxTexIndex">skyboxTexインデックス</param>
    void Initialize(KHEngine::Object3dCommon* object3dCommon, KHEngine::Camera* camera, RailCameraController* railCam, uint32_t skyboxTexIndex);

    /// <summary>
    /// 地形Objectsを設定する。
    /// </summary>
    /// <param name="terrainObjects">terrainObjects</param>
    void SetTerrainObjects(const std::vector<std::unique_ptr<KHEngine::Object3d>>* terrainObjects) { terrainObjects_ = terrainObjects; }
    void SetOnVoxelHit(std::function<void(const KHEngine::Vector3&, int, float, float)> cb) { onVoxelHit_ = std::move(cb); }
    void SetOnClearCombatVfx(std::function<void()> cb) { onClearCombatVfx_ = std::move(cb); }

    /// <summary>
    /// Sequenceの開始を行う。
    /// </summary>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="player">プレイヤーインスタンス</param>
    void StartSequence(ArmoredTrainBoss* boss, Player* player);

    /// <summary>
    /// 状態を初期状態へリセットする。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    void Reset(Player* player = nullptr);

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="inOutGameSpeed">inOutゲーム速度</param>
    void Update(float dt, ArmoredTrainBoss* boss, Player* player, float& inOutGameSpeed);

    /// <summary>
    /// 3Dの描画を行う。
    /// </summary>
    void Draw3D();

    /// <summary>
    /// UI要素の描画処理を行う。
    /// </summary>
    void DrawUI();

    /// <summary>
    /// ImGuiデバッグの描画を行う。
    /// </summary>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="player">プレイヤーインスタンス</param>
    void DrawImGuiDebug(ArmoredTrainBoss* boss, Player* player);

    /// <summary>
    /// 有効状態かどうかを判定する。
    /// </summary>
    /// <param name="p">p</param>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsActive() const { Phase p = GetCurrentPhase(); return p != Phase::kInactive && p != Phase::kCompleted; }
    bool IsCompleted() const { return GetCurrentPhase() == Phase::kCompleted; }

    /// <summary>
    /// RedメモリAbsorbedかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsRedMemoryAbsorbed() const { return isRedMemoryAbsorbed_; }
    bool HasFiredMissiles() const { return GetCurrentPhase() >= Phase::kPhase3FinisherFire; }

    /// <summary>
    /// Movieフェーズかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsMoviePhase() const {
        Phase p = GetCurrentPhase();
        return p == Phase::kPhase3FinisherFire ||
               p == Phase::kPhase4DataCollapse ||
               p == Phase::kPhase5MissionAccomplished ||
               p == Phase::kCompleted;
    }

    /// <summary>
    /// 現在フェーズを取得する。
    /// </summary>
    /// <returns>取得した現在フェーズ。</returns>
    Phase GetCurrentPhase() const { return phaseState_ ? phaseState_->GetPhase() : Phase::kInactive; }

    // 強制的にフェーズをジャンプ（デバッグ用）
    void SetPhase(Phase p);

private:
    // 各フェーズの個別更新処理
    void UpdatePhase1Transition(float dt, ArmoredTrainBoss* boss, Player* player);

    /// <summary>
    /// フェーズ2Autoロックイベント処理の更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="player">プレイヤーインスタンス</param>
    void UpdatePhase2AutoLockOn(float dt, ArmoredTrainBoss* boss, Player* player);

    /// <summary>
    /// フェーズ3フィニッシャー発射の更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="inOutGameSpeed">inOutゲーム速度</param>
    void UpdatePhase3FinisherFire(float dt, ArmoredTrainBoss* boss, Player* player, float& inOutGameSpeed);

    /// <summary>
    /// フェーズ4データCollapseの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="player">プレイヤーインスタンス</param>
    void UpdatePhase4DataCollapse(float dt, ArmoredTrainBoss* boss, Player* player);

    /// <summary>
    /// フェーズ5MissionAccomplishedの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="boss">ボスインスタンス</param>
    /// <param name="player">プレイヤーインスタンス</param>
    void UpdatePhase5MissionAccomplished(float dt, ArmoredTrainBoss* boss, Player* player);

    // ヘルパー
    void DrawCollapseAndTrailParticles3D();

    /// <summary>
    /// LetterboxUIの描画を行う。
    /// </summary>
    /// <param name="uiCtx">uiCtx</param>
    /// <param name="barProgress">bar進捗</param>
    void DrawLetterboxUI(const UIDrawContext& uiCtx, float barProgress) const;

    /// <summary>
    /// チャージバーUIの描画を行う。
    /// </summary>
    /// <param name="uiCtx">uiCtx</param>
    void DrawChargeBarUI(const UIDrawContext& uiCtx) const;

    /// <summary>
    /// ロックイベント処理レティクルUIの描画を行う。
    /// </summary>
    /// <param name="uiCtx">uiCtx</param>
    void DrawLockOnReticleUI(const UIDrawContext& uiCtx) const;

    /// <summary>
    /// SetupCores処理を行う。
    /// </summary>
    /// <param name="boss">ボスインスタンス</param>
    void SetupCores(ArmoredTrainBoss* boss);

    /// <summary>
    /// ExecutionMissilesの発射を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    void FireExecutionMissiles(Player* player);

    /// <summary>
    /// CollapseShardsの生成を行う。
    /// </summary>
    /// <param name="boss">ボスインスタンス</param>
    void SpawnCollapseShards(ArmoredTrainBoss* boss);

    /// <summary>
    /// ワールドPointクリアOf地形かどうかを判定する。
    /// </summary>
    /// <param name="worldPos">world位置</param>
    /// <param name="radius">半径</param>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsWorldPointClearOfTerrain(const KHEngine::Vector3& worldPos, float radius) const;

    /// <summary>
    /// ResolveSafeカメラローカル位置処理を行う。
    /// </summary>
    /// <param name="desiredLocal">desiredローカル</param>
    /// <param name="anchorOrigin">anchorOrigin</param>
    /// <param name="pRight">p右</param>
    /// <param name="pUp">p上方ベクトル</param>
    /// <param name="pFwd">pFwd</param>
    /// <param name="bossHeadLocal">bossHeadローカル</param>
    /// <param name="bossFwd">bossFwd</param>
    /// <returns>処理結果の戻り値。</returns>
    KHEngine::Vector3 ResolveSafeCameraLocalPos(const KHEngine::Vector3& desiredLocal, const KHEngine::Vector3& anchorOrigin, const KHEngine::Vector3& pRight, const KHEngine::Vector3& pUp, const KHEngine::Vector3& pFwd, const KHEngine::Vector3& bossHeadLocal, const KHEngine::Vector3& bossFwd) const;

private:
    class InactivePhaseState;
    class Phase1TransitionState;
    class Phase2AutoLockOnState;
    class Phase3FinisherFireState;
    class Phase4DataCollapseState;
    class Phase5MissionAccomplishedState;
    class CompletedPhaseState;

    /// <summary>
    /// フェーズ状態の変更を行う。
    /// </summary>
    /// <param name="nextState">next状態</param>
    void ChangePhaseState(std::unique_ptr<IPhaseState> nextState);
    std::unique_ptr<IPhaseState> phaseState_;

    KHEngine::Object3dCommon* object3dCommon_ = nullptr;
    KHEngine::Camera* camera_ = nullptr;
    RailCameraController* railCam_ = nullptr;
    std::function<void(const KHEngine::Vector3&, int, float, float)> onVoxelHit_;
    std::function<void()> onClearCombatVfx_;
    uint32_t skyboxTexIndex_ = 0;

    float phaseTimer_ = 0.0f;
    float defaultCameraFov_ = 0.45f;

    // --- 弱点コア情報（4両編成：各車両1箇所） ---
    struct FinisherCore {
        int carriageIndex = -1;
        KHEngine::Vector3 worldPos = { 0.0f, 0.0f, 0.0f };
        bool isLocked = false;
        float lockProgress = 0.0f; // 0.0 -> 1.0 (ファンネル接近・収束進行度)
        float snapTimer = 0.0f;    // ロックオン確定スナップタイマー
        float startAngle = 0.0f;   // ファンネル飛来の出撃角度
        std::unique_ptr<KHEngine::Object3d> markerObj; // 六角形ハニカムマーカー
        std::unique_ptr<KHEngine::Object3d> sphereObj; // 発光コア球体
    };
    std::vector<FinisherCore> cores_;

    // --- ① 処刑用赤データメモリ強制飛来 ---
    std::unique_ptr<KHEngine::Object3d> redMemoryObj_;
    KHEngine::Vector3 redMemoryPos_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 redMemoryStartPos_ = { 0.0f, 0.0f, 0.0f };
    bool isRedMemoryAbsorbed_ = false;

    // --- ② チャージ＆自動ロックオン ---
    float spaceHoldTimer_ = 0.0f;
    const float kRequiredHoldTime_ = 1.0f; // 約1.0秒の長押しで4両全ロック
    bool isAllCoresLocked_ = false;

    // 溜めエネルギー収束粒子
    struct ChargeParticle {
        std::unique_ptr<KHEngine::Object3d> obj;
        KHEngine::Vector3 offset;
        KHEngine::Vector3 startOffset;
        float speed;
        KHEngine::Vector4 color;
    };
    std::vector<ChargeParticle> chargeParticles_;

    // --- ③ 処刑用特殊弾（missile.obj） ---
    struct ExecutionMissile {
        std::unique_ptr<KHEngine::Object3d> obj;
        KHEngine::Vector3 startPos;
        KHEngine::Vector3 controlPos;
        KHEngine::Vector3 position;
        KHEngine::Vector3 velocity;
        KHEngine::Vector3 rotation;
        int targetCoreIndex = -1;
        KHEngine::Vector3 targetPos;
        float hitTime = 1.0f;
        bool isHit = false;
        float lifeTimer = 0.0f;
        // リボントレイル（軌跡点）
        std::vector<KHEngine::Vector3> trailPoints;
    };
    std::vector<ExecutionMissile> missiles_;

    // 着弾ヒットストップ＆衝撃波リング
    float hitStopTimer_ = 0.0f;
    std::vector<std::unique_ptr<KHEngine::Object3d>> shockwaveRings_;
    float shockwaveScale_ = 0.1f;
    float shockwaveAlpha_ = 1.0f;

    // --- ④ 処刑カメラ＆データ崩壊 ---
    struct CollapseShard {
        std::unique_ptr<KHEngine::Object3d> obj;
        KHEngine::Vector3 position;
        KHEngine::Vector3 velocity;
        KHEngine::Vector3 rotation;
        KHEngine::Vector3 rotSpeed;
        KHEngine::Vector3 scale;
        KHEngine::Vector4 color;
        float life = 0.0f;
        float maxLife = 2.0f;
        bool isCube = true;
    };
    std::vector<CollapseShard> collapseShards_;
    std::vector<CollapseShard> wingTrailParticles_;
    float glitchPulseTimer_ = 0.0f;
    KHEngine::Vector3 cinematicCamStartPos_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 cinematicCamTargetPos_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 flybyCamPos_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 flybyLookStart_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 resolvedFrontCamPos_ = { 0.0f, 0.0f, 0.0f };
    bool hasResolvedFrontCam_ = false;
    float chosenCamSide_ = 1.0f;
    bool hasDissolveStarted_ = false;
    bool hasPlayedWinSe_ = false;
    float dissolveTimer_ = 0.0f;
    float voxelSpawnAccum_ = 0.0f;

    // --- ⑤ 任務完了表示 ---
    KHEngine::Vector3 playerAscentStartPos_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 playerAscentPos_ = { 0.0f, 0.0f, 0.0f };
    KHEngine::Vector3 playerAscentRot_ = { 0.0f, 0.0f, 0.0f };
    float playerAscentSpeed_ = 0.0f;

    Player* player_ = nullptr;
    ArmoredTrainBoss* boss_ = nullptr;
    const std::vector<std::unique_ptr<KHEngine::Object3d>>* terrainObjects_ = nullptr;
};

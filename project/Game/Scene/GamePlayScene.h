#pragma once
#include "KHEngine/Graphics/2d/Sprite.h"
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Sound/Core/Sound.h"
#include "KHEngine/Graphics/3d/Camera/Camera.h"
#include "KHEngine/Graphics/3d/Particle/ParticleRenderer.h"
#include "KHEngine/Sound/Core/SoundManager.h"
#include "KHEngine/Graphics/3d/Particle/Particle.h"
#include "KHEngine/Graphics/3d/Particle/ParticleManager.h"
#include "KHEngine/Math/Matrix4x4.h"
#include "KHEngine/Graphics/Billboard/Billboard.h"
#include "KHEngine/Core/Framework/BaseScene.h"
#include "KHEngine/Graphics/3d/Skybox/Skybox.h"
#include "KHEngine/Graphics/3d/Particle/ParticleEffect.h"
#include "Game/Actor/Player/Player.h"
#include "Game/Actor/Bullet/PlayerBullet.h"
#include "Game/Actor/Bullet/PlayerMissile.h"
#include "Game/Actor/Bullet/EnemyBullet.h"
#include "Game/System/Rail.h"
#include "Game/System/RailCameraController.h"
#include "Game/Actor/Enemy/Enemy.h"
#include "Game/Actor/Enemy/ArmoredTrainBoss.h"
#include "Game/Sequence/BossFinisherSequence.h"
#include "Game/Sequence/OpeningCutsceneSequence.h"
#include "Game/Sequence/GameOverSequence.h"
#include "Game/Sequence/GameClearSequence.h"
#include "Game/Sequence/PauseMenu.h"
#include "Game/Actor/Obstacle/Obstacle.h"
#include "Game/Actor/Item/EnhanceRing.h"
#include "Game/Actor/Item/MemoryItem.h"
#include "Game/System/CollisionManager.h"
#include "Game/System/BossBattleController.h"
#include "Game/System/GamePlayHUD.h"
#include "Game/System/GamePlayVfxManager.h"
#include "Game/System/GamePlayLevelManager.h"
#include "Game/System/GamePlayWorld.h"
#include "Game/System/DemoPlayController.h"
#include "Game/Scene/GamePlayEditor.h"
#include <vector>
#include <list>
#include <random>
#include <memory>

class GamePlayScene : public KHEngine::BaseScene
{
public:
    enum class GamePhase {
        kStartCutscene,
        kPlaying,
        kGameOver,
        kClear
    };

    class PhaseState {
    public:
        /// <summary>
        /// PhaseStateのデストラクタ。
        /// </summary>
        virtual ~PhaseState() = default;

        /// <summary>
        /// 毎フレームの更新処理を行う。
        /// </summary>
        /// <param name="scene">対象シーン</param>
        /// <param name="dt">フレーム経過時間（秒）</param>
        /// <param name="unscaledGameSpeed">unscaledゲーム速度</param>
        virtual void Update(GamePlayScene& scene, float dt, float& unscaledGameSpeed) = 0;

        /// <summary>
        /// フェーズを取得する。
        /// </summary>
        /// <returns>取得したフェーズ。</returns>
        virtual GamePhase GetPhase() const = 0;
    };

    /// <summary>
    /// GamePlaySceneのコンストラクタ。
    /// </summary>
    GamePlayScene();

    /// <summary>
    /// GamePlaySceneのデストラクタ。
    /// </summary>
    ~GamePlayScene() override;

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    void Initialize() override;

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    void Update() override;

    /// <summary>
    /// 描画処理を行う。
    /// </summary>
    void Draw() override;

    /// <summary>
    /// UI要素の描画処理を行う。
    /// </summary>
    void DrawUI() override;

    /// <summary>
    /// 終了処理とリソース解放を行う。
    /// </summary>
    void Finalize() override;

    
    
    
    /// <summary>
    /// ReloadLevel処理を行う。
    /// </summary>
    void ReloadLevel();

    
    
    
    /// <summary>
    /// ReloadEnemiesOnly処理を行う。
    /// </summary>
    void ReloadEnemiesOnly();

    /// <summary>
    /// SeamlessリセットForRetry処理を行う。
    /// </summary>
    void SeamlessResetForRetry();

    // エディタ・外部連携用アクセサ
    void ApplyVirtualSpaceStyle();

    /// <summary>
    /// メモリアイテムの生成を行う。
    /// </summary>
    /// <param name="pos">座標</param>
    /// <param name="type">type</param>
    void SpawnMemoryItem(const KHEngine::Vector3& pos, MemoryType type = MemoryType::kCyberBit) { world_.SpawnMemoryItem(pos, type, memoryItems_); }

    /// <summary>
    /// メモリItemsのクリアを行う。
    /// </summary>
    void ClearMemoryItems() { memoryItems_.clear(); }

    /// <summary>
    /// 時間オーバーCannonSequenceの発動を行う。
    /// </summary>
    /// <param name="nonLethal">nonLethal</param>
    void TriggerTimeOverCannonSequence(bool nonLethal = true);

    /// <summary>
    /// ボス警告Sequenceの開始を行う。
    /// </summary>
    void StartBossWarningSequence();

    /// <summary>
    /// オープニングカットシーンの開始を行う。
    /// </summary>
    void StartOpeningCutscene();

    /// <summary>
    /// ゲームオーバーSequenceの開始を行う。
    /// </summary>
    void StartGameOverSequence();

    /// <summary>
    /// クリアSequenceの開始を行う。
    /// </summary>
    void StartClearSequence();

    /// <summary>
    /// プレイヤーを取得する。
    /// </summary>
    /// <returns>取得したプレイヤー。</returns>
    Player* GetPlayer() const { return player_.get(); }

    /// <summary>
    /// シーンManagerを取得する。
    /// </summary>
    /// <returns>取得したシーンManager。</returns>
    KHEngine::SceneManager* GetSceneManager() const { return KHEngine::BaseScene::GetSceneManager(); }

    /// <summary>
    /// メインカメラを取得する。
    /// </summary>
    /// <returns>取得したメインカメラ。</returns>
    KHEngine::Camera* GetMainCamera() const { return camera_.get(); }

    /// <summary>
    /// レールカメラControllerを取得する。
    /// </summary>
    /// <returns>取得したレールカメラController。</returns>
    RailCameraController* GetRailCameraController() const { return railCameraController_.get(); }

    /// <summary>
    /// Armored列車ボスを取得する。
    /// </summary>
    /// <returns>取得したArmored列車ボス。</returns>
    ArmoredTrainBoss* GetArmoredTrainBoss() const { return armoredTrainBoss_.get(); }

    /// <summary>
    /// ボスBattleControllerを取得する。
    /// </summary>
    /// <returns>取得したボスBattleController。</returns>
    BossBattleController* GetBossBattleController() { return &bossBattle_; }

    /// <summary>
    /// HUDを取得する。
    /// </summary>
    /// <returns>取得したHUD。</returns>
    GamePlayHUD* GetHUD() { return &hud_; }

    /// <summary>
    /// デモControllerを取得する。
    /// </summary>
    /// <returns>取得したデモController。</returns>
    DemoPlayController* GetDemoController() { return &demoController_; }

    /// <summary>
    /// ゲームオーバーSequenceを取得する。
    /// </summary>
    /// <returns>取得したゲームオーバーSequence。</returns>
    GameOverSequence* GetGameOverSequence() { return &gameOverSequence_; }

    /// <summary>
    /// クリアSequenceを取得する。
    /// </summary>
    /// <returns>取得したクリアSequence。</returns>
    GameClearSequence* GetClearSequence() { return &clearSequence_; }

    /// <summary>
    /// オープニングSequenceを取得する。
    /// </summary>
    /// <returns>取得したオープニングSequence。</returns>
    OpeningCutsceneSequence* GetOpeningSequence() { return &openingSequence_; }

    /// <summary>
    /// ボスフィニッシャーSequenceを取得する。
    /// </summary>
    /// <returns>取得したボスフィニッシャーSequence。</returns>
    BossFinisherSequence* GetBossFinisherSequence() const { return bossFinisherSequence_.get(); }

    /// <summary>
    /// メインRailsを取得する。
    /// </summary>
    /// <returns>取得したメインRails。</returns>
    const std::vector<std::unique_ptr<Rail>>& GetMainRails() const { return mainRails_; }

    /// <summary>
    /// ボスレールを取得する。
    /// </summary>
    /// <returns>取得したボスレール。</returns>
    Rail* GetBossRail() const { return bossRail_.get(); }

    /// <summary>
    /// モデルInstancesを取得する。
    /// </summary>
    /// <returns>取得したモデルInstances。</returns>
    const std::vector<std::unique_ptr<KHEngine::Object3d>>& GetModelInstances() const { return modelInstances_; }

    /// <summary>
    /// Enemiesを取得する。
    /// </summary>
    /// <returns>取得したEnemies。</returns>
    const std::list<std::unique_ptr<Enemy>>& GetEnemies() const { return enemies_; }

    /// <summary>
    /// Obstaclesを取得する。
    /// </summary>
    /// <returns>取得したObstacles。</returns>
    const std::list<std::unique_ptr<Obstacle>>& GetObstacles() const { return obstacles_; }

    /// <summary>
    /// メモリItemsを取得する。
    /// </summary>
    /// <returns>取得したメモリItems。</returns>
    const std::list<std::unique_ptr<MemoryItem>>& GetMemoryItems() const { return memoryItems_; }

    /// <summary>
    /// 再生中状態かどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsPlaying() const { return isPlaying_; }

    /// <summary>
    /// 再生中状態を設定する。
    /// </summary>
    /// <param name="playing">playing</param>
    void SetPlaying(bool playing) { isPlaying_ = playing; }

    /// <summary>
    /// ボスSpawnedかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsBossSpawned() const { return isBossSpawned_; }

    /// <summary>
    /// ボスSpawnedを設定する。
    /// </summary>
    /// <param name="spawned">spawned</param>
    void SetBossSpawned(bool spawned) { isBossSpawned_ = spawned; }

    /// <summary>
    /// 描画レールかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsDrawRail() const { return isDrawRail_; }

    /// <summary>
    /// 描画レールを設定する。
    /// </summary>
    /// <param name="draw">draw</param>
    void SetDrawRail(bool draw) { isDrawRail_ = draw; }

    /// <summary>
    /// 描画Colliderかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsDrawCollider() const { return isDrawCollider_; }

    /// <summary>
    /// 描画Colliderを設定する。
    /// </summary>
    /// <param name="draw">draw</param>
    void SetDrawCollider(bool draw) { isDrawCollider_ = draw; }

    /// <summary>
    /// 描画地形Wireframeかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsDrawTerrainWireframe() const { return isDrawTerrainWireframe_; }

    /// <summary>
    /// 描画地形Wireframeを設定する。
    /// </summary>
    /// <param name="draw">draw</param>
    void SetDrawTerrainWireframe(bool draw) { isDrawTerrainWireframe_ = draw; }

    /// <summary>
    /// VirtualSpaceかどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsVirtualSpace() const { return isVirtualSpace_; }

    /// <summary>
    /// VirtualSpaceを設定する。
    /// </summary>
    /// <param name="v">設定値</param>
    void SetVirtualSpace(bool v) { isVirtualSpace_ = v; }

    /// <summary>
    /// Baseゲーム速度を取得する。
    /// </summary>
    /// <returns>取得したBaseゲーム速度。</returns>
    float GetBaseGameSpeed() const { return baseGameSpeed_; }

    /// <summary>
    /// Baseゲーム速度を設定する。
    /// </summary>
    /// <param name="speed">speed</param>
    void SetBaseGameSpeed(float speed) { baseGameSpeed_ = speed; }

    /// <summary>
    /// 地形Materialize進捗を取得する。
    /// </summary>
    /// <returns>取得した地形Materialize進捗。</returns>
    float GetTerrainMaterializeProgress() const { return terrainMaterializeProgress_; }

    /// <summary>
    /// 地形Materialize進捗を設定する。
    /// </summary>
    /// <param name="p">p</param>
    void SetTerrainMaterializeProgress(float p) { terrainMaterializeProgress_ = p; }

    /// <summary>
    /// Last読み込み時間Msを取得する。
    /// </summary>
    /// <returns>取得したLast読み込み時間Ms。</returns>
    float GetLastLoadTimeMs() const { return lastLoadTimeMs_; }

    /// <summary>
    /// ゲームフェーズを取得する。
    /// </summary>
    /// <returns>取得したゲームフェーズ。</returns>
    GamePhase GetGamePhase() const { return phaseState_ ? phaseState_->GetPhase() : GamePhase::kStartCutscene; }

    /// <summary>
    /// ゲームフェーズを設定する。
    /// </summary>
    /// <param name="phase">phase</param>
    void SetGamePhase(GamePhase phase);

    /// <summary>
    /// カメラ状態のリセットを行う。
    /// </summary>
    /// <param name="rot">回転角</param>
    /// <param name="yaw">yaw</param>
    /// <param name="bank">bank</param>
    void ResetCameraState(const KHEngine::Vector3& rot = {0.0f, 0.0f, 0.0f}, float yaw = 0.0f, float bank = 0.0f)
    {
        currentCameraRot_ = rot;
        lastCameraYaw_ = yaw;
        currentCameraBank_ = bank;
    }

private:
    GamePlayLevelManager levelManager_;

    /// <summary>
    /// Levelコンテキストの構築を行う。
    /// </summary>
    /// <returns>処理結果の戻り値。</returns>
    LevelLoadContext BuildLevelContext();
    GamePlayWorld world_;

    /// <summary>
    /// ワールドコンテキストの構築を行う。
    /// </summary>
    /// <returns>処理結果の戻り値。</returns>
    GamePlayWorldContext BuildWorldContext();
    std::vector<std::unique_ptr<KHEngine::Object3d>> modelInstances_;

    std::unique_ptr<KHEngine::Camera> camera_;
    std::unique_ptr<KHEngine::Camera> debugCamera_;
    KHEngine::Camera* activeCamera_ = nullptr;
    std::unique_ptr<KHEngine::Object3d> cameraObject_;
    
    
    std::vector<std::unique_ptr<Rail>> mainRails_;
    std::unique_ptr<Rail> bossRail_; // ボス戦専用レール (BossRail)
    std::unique_ptr<RailCameraController> railCameraController_;
    float baseGameSpeed_ = 1.0f; 
    float gameSpeed_ = 1.0f;     
    float lockOnMaxDistance_ = 350.0f; // ロックオン最大射程距離     
    
    
    bool isJustDodgeActive_ = false;
    float justDodgeTimer_ = 0.0f;
    float justDodgeMaxTime_ = 60.0f; 
    float justDodgeSlowSpeed_ = 0.2f; 
    std::vector<std::unique_ptr<KHEngine::Model>> railModels_;
    std::unique_ptr<KHEngine::Model> enemyRailModel_;
    std::vector<std::unique_ptr<KHEngine::Object3d>> railVisualizers_;
    std::vector<std::unique_ptr<KHEngine::Object3d>> enemyRailVisualizers_;
    bool isDrawRail_ = false;
    std::unique_ptr<KHEngine::Skybox> skybox_;
    bool isVirtualSpace_ = true; // スターフォックス風サイバー仮想空間ビジュアル有効フラグ
#ifdef ENABLE_EDITOR
    bool isPlaying_ = false;
#else
    bool isPlaying_ = true;
#endif

    DemoPlayController demoController_;

    
    KHEngine::Vector3 currentCameraRot_ = {0.0f, 0.0f, 0.0f};
    float lastCameraYaw_ = 0.0f;
    float currentCameraBank_ = 0.0f;

    
    std::random_device seedGenerator_;
    std::mt19937 randomEngine_{ seedGenerator_() };

    
    GamePlayVfxManager vfx_;

    int currentEditEffectIndex_ = 0;

    
    std::unique_ptr<Player> player_;

    GamePlayHUD hud_;
    uint32_t whiteTexIndex_ = 0;
    uint32_t ringIconOutlineTex_ = 0;
    uint32_t ringIconTex_ = 0;

    std::list<std::unique_ptr<PlayerBullet>> bullets_;
    
    std::list<std::unique_ptr<PlayerMissile>> missiles_;

    
    std::list<std::unique_ptr<Enemy>> enemies_;
    bool hasEnemySpawned_ = false; 
    
    // 装甲列車ボス
    std::unique_ptr<ArmoredTrainBoss> armoredTrainBoss_;
    bool isBossSpawned_ = false;

    // 電脳フィニッシャー（クリア演出シークエンス）
    std::unique_ptr<BossFinisherSequence> bossFinisherSequence_;

    // ボス戦進行・タイムオーバー演出・専用UI・設定I/O管理
    BossBattleController bossBattle_;

    /// <summary>
    /// ボスBattleコンテキストの構築を行う。
    /// </summary>
    /// <returns>処理結果の戻り値。</returns>
    BossBattleContext BuildBossBattleContext();

    /// <summary>
    /// ボスBattleの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    void UpdateBossBattle(float dt);

    std::list<std::unique_ptr<EnemyBullet>> enemyBullets_;
    
    std::unique_ptr<CollisionManager> collisionManager_;
    std::list<std::unique_ptr<Obstacle>> obstacles_;
    std::list<std::unique_ptr<EnhanceRing>> enhanceRings_;
    std::list<std::unique_ptr<MemoryItem>> memoryItems_;

    
#ifdef USE_IMGUI
    bool isDrawCollider_ = false; // デバッグ用コライダーはデフォルトOFF
#else
    bool isDrawCollider_ = false;
#endif
    bool isDrawTerrainWireframe_ = false; // 判定計算が行われているポリゴンのみワイヤーフレーム表示（F3キー）
    float cameraShakeTimer_ = 0.0f;
    int enemyKillShakeFrames_ = 0; // 敵撃破時の微小カメラシェイク（1〜2フレーム）
    float lastLoadTimeMs_ = 0.0f;
    int score_ = 0;

    // 戦績評価（リザルトパネル）用トラッキングデータ
    int totalEnemiesCount_ = 0;
    int killedEnemiesCount_ = 0;
    float stageElapsedTime_ = 0.0f;
    float bossElapsedTime_ = 0.0f;

    class StartCutscenePhaseState;
    class PlayingPhaseState;
    class GameOverPhaseState;
    class ClearPhaseState;

    /// <summary>
    /// フェーズ状態の変更を行う。
    /// </summary>
    /// <param name="nextState">next状態</param>
    void ChangePhaseState(std::unique_ptr<PhaseState> nextState);
    std::unique_ptr<PhaseState> phaseState_;

    // スタート演出（仮想空間地形形成 ＆ 自機復元マテリアライズ）用進行度（ゲームオーバー演出でも共有）
    float terrainMaterializeProgress_ = 1.0f;

    OpeningCutsceneSequence openingSequence_;

    /// <summary>
    /// オープニングコンテキストの構築を行う。
    /// </summary>
    /// <returns>処理結果の戻り値。</returns>
    OpeningCutsceneContext BuildOpeningContext();

    /// <summary>
    /// オープニングカットシーンの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    void UpdateOpeningCutscene(float dt);

    // ポーズメニュー（Pause Menu）
    PauseMenu pauseMenu_;

    /// <summary>
    /// 一時停止状態かどうかを判定する。
    /// </summary>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    bool IsPaused() const { return pauseMenu_.IsPaused(); }

    // ゲームオーバー演出（GameOver Sequence）
    GameOverSequence gameOverSequence_;

    /// <summary>
    /// ゲームオーバーコンテキストの構築を行う。
    /// </summary>
    /// <returns>処理結果の戻り値。</returns>
    GameOverContext BuildGameOverContext();

    /// <summary>
    /// ゲームオーバーSequenceの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    void UpdateGameOverSequence(float dt);

    // ゲームクリア演出（GameClear Sequence）
    GameClearSequence clearSequence_;

    /// <summary>
    /// クリアコンテキストの構築を行う。
    /// </summary>
    /// <returns>処理結果の戻り値。</returns>
    GameClearContext BuildClearContext();

    /// <summary>
    /// クリアSequenceの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    void UpdateClearSequence(float dt);

    // Update() 内部フェーズ分割ヘルパー
    void HandleGlobalHotkeys(KHEngine::EngineServices* services, KHEngine::Input* input);

    /// <summary>
    /// デモ再生の更新を行う。
    /// </summary>
    /// <param name="services">エンジンサービスロケーター</param>
    /// <param name="dt">フレーム経過時間（秒）</param>
    void UpdateDemoPlay(KHEngine::EngineServices* services, float dt);

    /// <summary>
    /// レールAndカメラの更新を行う。
    /// </summary>
    /// <param name="services">エンジンサービスロケーター</param>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="unscaledGameSpeed">unscaledゲーム速度</param>
    void UpdateRailAndCamera(KHEngine::EngineServices* services, float dt, float& unscaledGameSpeed);

    /// <summary>
    /// ActorsAndCollisionsの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    /// <param name="unscaledGameSpeed">unscaledゲーム速度</param>
    void UpdateActorsAndCollisions(float dt, float unscaledGameSpeed);

    /// <summary>
    /// カメラシェイクAndVFXの更新を行う。
    /// </summary>
    /// <param name="dt">フレーム経過時間（秒）</param>
    void UpdateCameraShakeAndVfx(float dt);

    /// <summary>
    /// ゲーム終了Conditionsの判定を行う。
    /// </summary>
    void CheckGameEndConditions();

#ifdef ENABLE_EDITOR
    GamePlayEditor editor_;
#endif
};


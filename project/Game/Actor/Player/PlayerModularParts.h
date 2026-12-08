#pragma once
#include "Player.h"
#include <string>
#include <vector>

/// <summary>
/// プレイヤーのモジュラーパーツ（胴体・左右翼・武器アタッチメント）、
/// 翼破損ギミック、武装換装演出、および部位別OBB管理を担当するクラス
/// </summary>
class PlayerModularParts {
public:
    /// <summary>
    /// パーツローカルBoxを取得する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="part">part</param>
    /// <param name="outLocalOffset">outローカルオフセット</param>
    /// <param name="outSize">outサイズ</param>
    static void GetPartLocalBox(const Player& player, Player::PlayerPart part, KHEngine::Vector3& outLocalOffset, KHEngine::Vector3& outSize);

    /// <summary>
    /// パーツワールドOBBを取得する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="part">part</param>
    /// <returns>取得したパーツワールドOBB。</returns>
    static KHEngine::OBB GetPartWorldOBB(const Player& player, Player::PlayerPart part);

    /// <summary>
    /// 有効状態パーツOBBsを取得する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <returns>取得した有効状態パーツOBBs。</returns>
    static std::vector<Player::PartOBB> GetActivePartOBBs(const Player& player);

    /// <summary>
    /// Collider色を設定する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="color">色（RGBA）</param>
    static void SetColliderColor(Player& player, const KHEngine::Vector4& color);

    /// <summary>
    /// 初期化処理を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    static void Initialize(Player& player);

    /// <summary>
    /// パーツModelsの適用を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    static void ApplyPartModels(Player& player);

    /// <summary>
    /// ModularパーツModelsを設定する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="bodyModel">bodyモデル</param>
    /// <param name="leftWingModel">left翼モデル</param>
    /// <param name="rightWingModel">right翼モデル</param>
    static void SetModularPartModels(Player& player, const std::string& bodyModel, const std::string& leftWingModel, const std::string& rightWingModel);

    /// <summary>
    /// 翼Modelsを設定する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="leftWingModel">left翼モデル</param>
    /// <param name="rightWingModel">right翼モデル</param>
    static void SetWingModels(Player& player, const std::string& leftWingModel, const std::string& rightWingModel);

    /// <summary>
    /// 武器AttachmentModelsを設定する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="bodyWeaponModel">body武器モデル</param>
    /// <param name="leftTipModel">leftTipモデル</param>
    /// <param name="rightTipModel">rightTipモデル</param>
    static void SetWeaponAttachmentModels(Player& player, const std::string& bodyWeaponModel, const std::string& leftTipModel, const std::string& rightTipModel);

    /// <summary>
    /// 武器パーツModelsの同期を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    static void SyncWeaponPartModels(Player& player);

    /// <summary>
    /// メモリ武器色を取得する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="type">type</param>
    /// <returns>取得したメモリ武器色。</returns>
    static KHEngine::Vector4 GetMemoryWeaponColor(const Player& player, MemoryType type);

    /// <summary>
    /// 武器座標変換Animの開始を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="targetType">target種別</param>
    static void StartWeaponTransformAnim(Player& player, MemoryType targetType);

    /// <summary>
    /// 武器RevertAnimの開始を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="previousType">previous種別</param>
    /// <param name="isDepleted">isDepleted</param>
    static void StartWeaponRevertAnim(Player& player, MemoryType previousType, bool isDepleted);

    /// <summary>
    /// メモリの装備を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="type">type</param>
    static void EquipMemory(Player& player, MemoryType type);

    /// <summary>
    /// メモリのパージを行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    static void PurgeMemory(Player& player);

    /// <summary>
    /// 武器パージEventsのプロセスを行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    static void ProcessWeaponPurgeEvents(Player& player);

    /// <summary>
    /// 翼Rootワールド位置を取得する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="wingIndex">wingインデックス</param>
    /// <returns>取得した翼Rootワールド位置。</returns>
    static KHEngine::Vector3 GetWingRootWorldPosition(const Player& player, int wingIndex);

    /// <summary>
    /// 翼のダメージ処理を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="wingPart">wingパーツ</param>
    /// <param name="hitPos">hit位置</param>
    /// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
    static bool DamageWing(Player& player, Player::PlayerPart wingPart, const KHEngine::Vector3* hitPos = nullptr);

    /// <summary>
    /// RepairWings処理を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    static void RepairWings(Player& player);

    /// <summary>
    /// 色を設定する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="color">色（RGBA）</param>
    static void SetColor(Player& player, const KHEngine::Vector4& color);

    /// <summary>
    /// 選択Lightingsを設定する。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="mode">mode</param>
    static void SetSelectLightings(Player& player, int32_t mode);

    /// <summary>
    /// 毎フレームの更新処理を行う。
    /// </summary>
    /// <param name="player">プレイヤーインスタンス</param>
    /// <param name="gameSpeed">game速度</param>
    static void Update(Player& player, float gameSpeed);
};

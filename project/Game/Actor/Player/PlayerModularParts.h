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
    static void GetPartLocalBox(const Player& player, Player::PlayerPart part, KHEngine::Vector3& outLocalOffset, KHEngine::Vector3& outSize);
    static KHEngine::OBB GetPartWorldOBB(const Player& player, Player::PlayerPart part);
    static std::vector<Player::PartOBB> GetActivePartOBBs(const Player& player);
    static void SetColliderColor(Player& player, const KHEngine::Vector4& color);

    static void Initialize(Player& player);
    static void ApplyPartModels(Player& player);
    static void SetModularPartModels(Player& player, const std::string& bodyModel, const std::string& leftWingModel, const std::string& rightWingModel);
    static void SetWingModels(Player& player, const std::string& leftWingModel, const std::string& rightWingModel);
    static void SetWeaponAttachmentModels(Player& player, const std::string& bodyWeaponModel, const std::string& leftTipModel, const std::string& rightTipModel);
    static void SyncWeaponPartModels(Player& player);

    static KHEngine::Vector4 GetMemoryWeaponColor(const Player& player, MemoryType type);
    static void StartWeaponTransformAnim(Player& player, MemoryType targetType);
    static void StartWeaponRevertAnim(Player& player, MemoryType previousType, bool isDepleted);
    static void EquipMemory(Player& player, MemoryType type);
    static void PurgeMemory(Player& player);
    static void ProcessWeaponPurgeEvents(Player& player);

    static KHEngine::Vector3 GetWingRootWorldPosition(const Player& player, int wingIndex);
    static bool DamageWing(Player& player, Player::PlayerPart wingPart, const KHEngine::Vector3* hitPos = nullptr);
    static void RepairWings(Player& player);

    static void SetColor(Player& player, const KHEngine::Vector4& color);
    static void SetSelectLightings(Player& player, int32_t mode);
    static void Update(Player& player, float gameSpeed);
};

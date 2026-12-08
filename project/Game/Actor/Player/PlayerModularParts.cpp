#include "PlayerModularParts.h"
#include "KHEngine/Graphics/3d/Model/ModelManager.h"
#include "KHEngine/Sound/Core/SoundManager.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>

namespace {
// 翼破損・換装演出の定数群
constexpr float kWingHitCooldownFrames = 50.0f;
constexpr float kWingDamagedFlashDuration = 0.25f;
constexpr float kWingBrokenAnimDuration = 1.4f;
constexpr float kWingBrokenFlashDuration = 0.65f;
constexpr float kWingBrokenPrismEmitInit = 0.45f;
constexpr float kWingBrokenShortFlashInit = 0.25f;
constexpr float kWingBrokenCameraPunchAngle = 0.11f;
constexpr float kWingBrokenCameraPunchVel = 0.48f;
constexpr float kWingBrokenDamageEffectDuration = 0.35f;
constexpr float kWingDamagedSeVolume = 0.65f;
constexpr float kWingBrokenSeVolume = 0.75f;
constexpr float kTransformEmitInterval = 0.016f;
constexpr Vector4 kRevertCyanColor = { 0.35f, 0.95f, 1.0f, 1.0f };
constexpr Vector4 kDamageRedFlashColor = { 1.45f, 0.18f, 0.28f, 1.0f };

// 候補パス群から最初に見つかった3Dモデルを読み込み、その論理パスを返す
std::string ResolveFirstExistingModel(ModelManager* modelMgr, const std::vector<std::string>& candidates) {
    if (!modelMgr) return "";
    for (const auto& path : candidates) {
        if (path.empty()) continue;
        modelMgr->LoadModel(path);
        if (modelMgr->FindModel(path) != nullptr) {
            return path;
        }
    }
    return "";
}

// 共有パーツ（player_body / player_wing_L / player_wing_R 等）の探索候補を構築
std::vector<std::string> BuildSharedPlayerPartCandidates(const std::string& modelName) {
    std::vector<std::string> candidates;
    if (modelName.empty()) return candidates;

    std::filesystem::path p(modelName);
    std::string stem = p.stem().string();
    std::string fileName = p.filename().string();

    if (modelName.find('/') != std::string::npos || modelName.find('\\') != std::string::npos) {
        candidates.push_back(modelName);
    }
    if (!stem.empty()) {
        candidates.push_back("player/" + stem + "/" + fileName);
        candidates.push_back("player/" + fileName);
        candidates.push_back(fileName);
    }
    return candidates;
}

// 武器パーツ（player/weapon/{normal|bomb|funnel|spread|charge|laser}/ 以下）の探索候補を構築
std::vector<std::string> BuildWeaponPartCandidates(const std::string& weaponKey, const std::vector<std::string>& prefixes) {
    std::vector<std::string> candidates;

    auto appendForKey = [&](const std::string& key) {
        std::string dir = "player/weapon/" + key + "/";
        for (const auto& prefix : prefixes) {
            candidates.push_back(dir + prefix + "_" + key + ".obj");
            candidates.push_back(dir + prefix + "_" + key + "/" + prefix + "_" + key + ".obj");
            candidates.push_back(dir + prefix + ".obj");
            candidates.push_back(dir + prefix + "/" + prefix + ".obj");
        }
    };

    appendForKey(weaponKey);

    for (const auto& prefix : prefixes) {
        candidates.push_back("player/" + prefix + "_" + weaponKey + ".obj");
    }

    if (weaponKey != "normal") {
        appendForKey("normal");
    }
    for (const auto& prefix : prefixes) {
        candidates.push_back("player/" + prefix + ".obj");
        candidates.push_back(prefix + ".obj");
    }

    return candidates;
}
} // namespace

void PlayerModularParts::GetPartLocalBox(const Player& player, Player::PlayerPart part, Vector3& outLocalOffset, Vector3& outSize) {
    float bodyW = (std::max)(0.2f, player.bodyColliderWidth_);
    Vector3 wingSize = {
        (std::max)(0.1f, player.wingColliderSize_.x),
        (std::max)(0.1f, player.wingColliderSize_.y),
        (std::max)(0.1f, player.wingColliderSize_.z)
    };

    switch (part) {
    case Player::PlayerPart::LeftWing:
        outLocalOffset = { -player.wingColliderOffset_.x, player.wingColliderOffset_.y, player.wingColliderOffset_.z };
        outSize = wingSize;
        break;
    case Player::PlayerPart::RightWing:
        outLocalOffset = { player.wingColliderOffset_.x, player.wingColliderOffset_.y, player.wingColliderOffset_.z };
        outSize = wingSize;
        break;
    case Player::PlayerPart::Body:
    default:
        outLocalOffset = { 0.0f, 0.0f, 0.0f };
        outSize = { bodyW, player.colliderSize_.y, player.colliderSize_.z };
        break;
    }
}

OBB PlayerModularParts::GetPartWorldOBB(const Player& player, Player::PlayerPart part) {
    Vector3 localOffset = { 0.0f, 0.0f, 0.0f };
    Vector3 localSize = player.colliderSize_;
    GetPartLocalBox(player, part, localOffset, localSize);

    Object3d* targetObj = player.colliderObject_ ? player.colliderObject_.get() : player.object_.get();
    if (!targetObj) {
        return CollisionMath::CreateOBB(player.logicalPosition_ + localOffset, localSize, Matrix4x4::Identity());
    }

    const Matrix4x4& wMat = targetObj->GetmatWorld();
    Vector3 pWorldPos = { wMat.m[3][0], wMat.m[3][1], wMat.m[3][2] };

    // ワールド行列の左上3x3からスケールを除いた純粋な回転基底（右・上・前軸）を取り出す
    Matrix4x4 rotMat = wMat;
    for (int i = 0; i < 3; ++i) {
        float len = std::sqrt(rotMat.m[i][0] * rotMat.m[i][0] + rotMat.m[i][1] * rotMat.m[i][1] + rotMat.m[i][2] * rotMat.m[i][2]);
        if (len > 0.0001f) {
            rotMat.m[i][0] /= len;
            rotMat.m[i][1] /= len;
            rotMat.m[i][2] /= len;
        }
    }

    Vector3 rightAxis   = { rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] };
    Vector3 upAxis      = { rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] };
    Vector3 forwardAxis = { rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] };

    Vector3 partCenter = {
        pWorldPos.x + rightAxis.x * localOffset.x + upAxis.x * localOffset.y + forwardAxis.x * localOffset.z,
        pWorldPos.y + rightAxis.y * localOffset.x + upAxis.y * localOffset.y + forwardAxis.y * localOffset.z,
        pWorldPos.z + rightAxis.z * localOffset.x + upAxis.z * localOffset.y + forwardAxis.z * localOffset.z
    };

    return CollisionMath::CreateOBB(partCenter, localSize, rotMat);
}

std::vector<Player::PartOBB> PlayerModularParts::GetActivePartOBBs(const Player& player) {
    std::vector<Player::PartOBB> parts;
    parts.reserve(3);
    parts.push_back({ Player::PlayerPart::Body, GetPartWorldOBB(player, Player::PlayerPart::Body) });
    if (player.wings_[0].state != Player::WingState::Broken) {
        parts.push_back({ Player::PlayerPart::LeftWing, GetPartWorldOBB(player, Player::PlayerPart::LeftWing) });
    }
    if (player.wings_[1].state != Player::WingState::Broken) {
        parts.push_back({ Player::PlayerPart::RightWing, GetPartWorldOBB(player, Player::PlayerPart::RightWing) });
    }
    return parts;
}

void PlayerModularParts::SetColliderColor(Player& player, const Vector4& color) {
    if (player.colliderObject_ && player.colliderObject_->GetModel()) {
        player.colliderObject_->GetModel()->SetColor(color);
    }
    for (int i = 0; i < 2; ++i) {
        if (!player.wings_[i].colliderObject) continue;
        if (player.wings_[i].state == Player::WingState::Damaged) {
            player.wings_[i].colliderObject->SetColor({ 1.0f, 0.55f, 0.08f, 1.0f });
        } else {
            player.wings_[i].colliderObject->SetColor(color);
        }
    }
}

void PlayerModularParts::Initialize(Player& player) {
    if (!player.object3dCommon_ || !player.object_) return;

    player.bodyWeaponObject_ = std::make_unique<Object3d>();
    player.bodyWeaponObject_->Initialize(player.object3dCommon_);
    player.bodyWeaponObject_->SetParent(player.object_.get());
    player.bodyWeaponObject_->SetColor(player.color_);
    player.bodyWeaponObject_->SetSelectLightings(Object3d::LightingMode::kPlayerCyber);
    player.bodyWeaponObject_->SetEnvironmentTextureIndex(player.skyboxTexIndex_);
    player.bodyWeaponObject_->SetEnvironmentCoefficient(0.0f);
    player.bodyWeaponObject_->SetEnableLighting(true);

    for (int i = 0; i < 2; ++i) {
        auto& w = player.wings_[i];
        w.state = Player::WingState::Intact;
        w.hp = Player::WingSlot::kMaxHp;
        w.hitCooldown = 0.0f;
        w.breakAnimTimer = 0.0f;
        w.damageFlashTimer = 0.0f;
        w.glitchPhase = static_cast<float>(i) * 1.7f;
        w.prismEmitTimer = 0.0f;

        w.modelObject = std::make_unique<Object3d>();
        w.modelObject->Initialize(player.object3dCommon_);
        w.modelObject->SetParent(player.object_.get());
        w.modelObject->SetColor(player.color_);
        w.modelObject->SetSelectLightings(Object3d::LightingMode::kPlayerCyber);
        w.modelObject->SetEnvironmentTextureIndex(player.skyboxTexIndex_);
        w.modelObject->SetEnvironmentCoefficient(0.0f);
        w.modelObject->SetEnableLighting(true);

        w.tipModelObject = std::make_unique<Object3d>();
        w.tipModelObject->Initialize(player.object3dCommon_);
        w.tipModelObject->SetParent(w.modelObject.get());
        w.tipModelObject->SetColor(player.color_);
        w.tipModelObject->SetSelectLightings(Object3d::LightingMode::kPlayerCyber);
        w.tipModelObject->SetEnvironmentTextureIndex(player.skyboxTexIndex_);
        w.tipModelObject->SetEnvironmentCoefficient(0.0f);
        w.tipModelObject->SetEnableLighting(true);

        w.wireframeObject = std::make_unique<Object3d>();
        w.wireframeObject->Initialize(player.object3dCommon_);
        w.wireframeObject->SetParent(player.object_.get());
        w.wireframeObject->SetEnableLighting(false);
        w.wireframeObject->SetSelectLightings(Object3d::LightingMode::kNone);
        w.wireframeObject->SetEnvironmentCoefficient(0.0f);
        w.wireframeObject->SetColor({ 0.15f, 0.90f, 1.0f, 0.85f });

        w.tipWireframeObject = std::make_unique<Object3d>();
        w.tipWireframeObject->Initialize(player.object3dCommon_);
        w.tipWireframeObject->SetParent(w.wireframeObject.get());
        w.tipWireframeObject->SetEnableLighting(false);
        w.tipWireframeObject->SetSelectLightings(Object3d::LightingMode::kNone);
        w.tipWireframeObject->SetEnvironmentCoefficient(0.0f);
        w.tipWireframeObject->SetColor({ 0.15f, 0.90f, 1.0f, 0.85f });

        w.colliderObject = std::make_unique<Object3d>();
        w.colliderObject->Initialize(player.object3dCommon_);
        w.colliderObject->SetModel("collider_cube_player.obj");
        w.colliderObject->SetParent(player.object_.get());
        w.colliderObject->SetEnableLighting(false);
        w.colliderObject->SetSelectLightings(Object3d::LightingMode::kNone);
        w.colliderObject->SetEnvironmentCoefficient(0.0f);
        w.colliderObject->SetColor({ 0.0f, 1.0f, 1.0f, 1.0f });
    }

    SyncWeaponPartModels(player);
    Update(player, 0.0f);
}

void PlayerModularParts::ApplyPartModels(Player& player) {
    auto* modelMgr = ModelManager::GetInstance();
    if (!modelMgr || !player.object_) return;

    std::string resolvedBody = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(player.bodyPartModelName_));
    std::string resolvedLeft = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(player.leftWingModelName_));
    std::string resolvedRight = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(player.rightWingModelName_));

    std::string resolvedBodyWeapon = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(player.bodyWeaponModelName_));
    std::string resolvedLeftTip = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(player.leftWingTipModelName_));
    std::string resolvedRightTip = ResolveFirstExistingModel(modelMgr, BuildSharedPlayerPartCandidates(player.rightWingTipModelName_));

    Model* bodyModel = resolvedBody.empty() ? nullptr : modelMgr->FindModel(resolvedBody);
    Model* leftModel = resolvedLeft.empty() ? nullptr : modelMgr->FindModel(resolvedLeft);
    Model* rightModel = resolvedRight.empty() ? nullptr : modelMgr->FindModel(resolvedRight);
    Model* bodyWeaponModel = resolvedBodyWeapon.empty() ? nullptr : modelMgr->FindModel(resolvedBodyWeapon);
    Model* leftTipModel = resolvedLeftTip.empty() ? nullptr : modelMgr->FindModel(resolvedLeftTip);
    Model* rightTipModel = resolvedRightTip.empty() ? nullptr : modelMgr->FindModel(resolvedRightTip);

    player.isUsingModularParts_ = (bodyModel != nullptr && leftModel != nullptr && rightModel != nullptr);

    if (player.isUsingModularParts_) {
        player.object_->SetModel(resolvedBody);
        for (int i = 0; i < Player::MAX_AFTER_IMAGES; ++i) {
            if (player.rollAfterImages_[i].object) {
                player.rollAfterImages_[i].object->SetModel(resolvedBody);
            }
        }
    } else {
        modelMgr->LoadModel(player.modelName_);
        player.object_->SetModel(player.modelName_);
    }

    player.hasBodyWeaponModel_ = (bodyWeaponModel != nullptr);
    if (player.hasBodyWeaponModel_ && player.bodyWeaponObject_) {
        player.bodyWeaponObject_->SetModel(resolvedBodyWeapon);
        player.bodyWeaponObject_->SetTranslate({ 0.0f, 0.0f, 0.0f });
        player.bodyWeaponObject_->SetScale({ 1.0f, 1.0f, 1.0f });
        player.bodyWeaponObject_->SetRotation({ 0.0f, 0.0f, 0.0f });
    }

    const std::string wingNames[2] = { resolvedLeft, resolvedRight };
    Model* wingModels[2] = { leftModel, rightModel };
    const std::string tipNames[2] = { resolvedLeftTip, resolvedRightTip };
    Model* tipModels[2] = { leftTipModel, rightTipModel };

    for (int i = 0; i < 2; ++i) {
        auto& w = player.wings_[i];
        w.hasDedicatedModel = (wingModels[i] != nullptr);
        w.hasTipModel = (tipModels[i] != nullptr);

        if (w.hasDedicatedModel) {
            if (w.modelObject) {
                w.modelObject->SetModel(wingNames[i]);
                w.modelObject->SetTranslate({ 0.0f, 0.0f, 0.0f });
                w.modelObject->SetScale({ 1.0f, 1.0f, 1.0f });
                w.modelObject->SetRotation({ 0.0f, 0.0f, 0.0f });
            }
            if (w.wireframeObject) {
                w.wireframeObject->SetModel(wingNames[i]);
                w.wireframeObject->SetTranslate({ 0.0f, 0.0f, 0.0f });
                w.wireframeObject->SetScale({ 1.0f, 1.0f, 1.0f });
                w.wireframeObject->SetRotation({ 0.0f, 0.0f, 0.0f });
            }
        } else {
            if (w.wireframeObject) {
                w.wireframeObject->SetModel("collider_cube_player.obj");
            }
        }

        if (w.hasTipModel) {
            if (w.tipModelObject) {
                w.tipModelObject->SetModel(tipNames[i]);
                w.tipModelObject->SetTranslate({ 0.0f, 0.0f, 0.0f });
                w.tipModelObject->SetScale({ 1.0f, 1.0f, 1.0f });
                w.tipModelObject->SetRotation({ 0.0f, 0.0f, 0.0f });
            }
            if (w.tipWireframeObject) {
                w.tipWireframeObject->SetModel(tipNames[i]);
                w.tipWireframeObject->SetTranslate({ 0.0f, 0.0f, 0.0f });
                w.tipWireframeObject->SetScale({ 1.0f, 1.0f, 1.0f });
                w.tipWireframeObject->SetRotation({ 0.0f, 0.0f, 0.0f });
            }
        }
    }
}

void PlayerModularParts::SetModularPartModels(Player& player, const std::string& bodyModel, const std::string& leftWingModel, const std::string& rightWingModel) {
    player.bodyPartModelName_ = bodyModel;
    player.leftWingModelName_ = leftWingModel;
    player.rightWingModelName_ = rightWingModel;
    ApplyPartModels(player);
    Update(player, 0.0f);
}

void PlayerModularParts::SetWingModels(Player& player, const std::string& leftWingModel, const std::string& rightWingModel) {
    player.leftWingModelName_ = leftWingModel;
    player.rightWingModelName_ = rightWingModel;
    ApplyPartModels(player);
    Update(player, 0.0f);
}

void PlayerModularParts::SetWeaponAttachmentModels(Player& player, const std::string& bodyWeaponModel, const std::string& leftTipModel, const std::string& rightTipModel) {
    player.bodyWeaponModelName_ = bodyWeaponModel;
    player.leftWingTipModelName_ = leftTipModel;
    player.rightWingTipModelName_ = rightTipModel;
    ApplyPartModels(player);
    Update(player, 0.0f);
}

// 現在装備中の武器タイプ（MemoryType）に応じて、胴体・左翼端・右翼端のアタッチメント3Dモデルを同期する
void PlayerModularParts::SyncWeaponPartModels(Player& player) {
    auto* modelMgr = ModelManager::GetInstance();
    MemoryType activeType = player.weaponManager_.GetCurrentType();
    player.lastAppliedWeaponModelType_ = activeType;

    std::string weaponKey = "normal";
    switch (activeType) {
    case MemoryType::BOMB:        weaponKey = "bomb";   break;
    case MemoryType::SPREAD:      weaponKey = "spread"; break;
    case MemoryType::CHARGE_SHOT: weaponKey = "charge"; break;
    case MemoryType::FUNNEL:
    case MemoryType::CYBER_BIT:   weaponKey = "funnel"; break;
    case MemoryType::LASER_BEAM:  weaponKey = "laser";  break;
    case MemoryType::NONE:
    default:                      weaponKey = "normal"; break;
    }

    std::string bodyWeapon = ResolveFirstExistingModel(
        modelMgr,
        BuildWeaponPartCandidates(weaponKey, { "player_weapon" })
    );
    std::string leftTip = ResolveFirstExistingModel(
        modelMgr,
        BuildWeaponPartCandidates(weaponKey, { "player_wing_tip_L", "player_weapon_tip_L", "wing_tip_L" })
    );
    std::string rightTip = ResolveFirstExistingModel(
        modelMgr,
        BuildWeaponPartCandidates(weaponKey, { "player_wing_tip_R", "player_weapon_tip_R", "wing_tip_R" })
    );

    SetWeaponAttachmentModels(player, bodyWeapon, leftTip, rightTip);
}

Vector4 PlayerModularParts::GetMemoryWeaponColor(const Player& player, MemoryType type) {
    switch (type) {
    case MemoryType::CYBER_BIT:   return { 1.0f, 0.65f, 0.12f, 1.0f };
    case MemoryType::CHARGE_SHOT: return { 1.0f, 0.95f, 0.15f, 1.0f };
    case MemoryType::BOMB:        return { 1.0f, 0.20f, 0.20f, 1.0f };
    case MemoryType::SPREAD:      return { 0.20f, 1.0f, 0.35f, 1.0f };
    case MemoryType::FUNNEL:      return { 0.90f, 0.20f, 1.0f, 1.0f };
    case MemoryType::LASER_BEAM:  return { 0.20f, 0.60f, 1.0f, 1.0f };
    case MemoryType::NONE:
    default:                      return player.color_;
    }
}

// メモリ換装時の機体パーツ変形アニメーション＆VFXイベントを開始する
// 実際のモデル差し替えはアニメ途中のタイミング（hasSwitchedModel）で行い、視覚的な変身感を演出する
void PlayerModularParts::StartWeaponTransformAnim(Player& player, MemoryType targetType) {
    player.weaponTransformAnim_.active = true;
    player.weaponTransformAnim_.hasSwitchedModel = false;
    player.weaponTransformAnim_.isRevert = false;
    player.weaponTransformAnim_.isDepleted = false;
    player.weaponTransformAnim_.timer = 0.0f;
    player.weaponTransformAnim_.emitAccum = 0.0f;
    player.weaponTransformAnim_.targetType = targetType;
    player.weaponTransformAnim_.sourceType = MemoryType::NONE;

    Player::WeaponTransformVfxEvent ev;
    ev.bodyWeaponPos = player.GetWorldPosition();
    ev.leftTipPos = player.GetLeftWingPosition();
    ev.rightTipPos = player.GetRightWingPosition();
    ev.rightAxis = player.GetWorldRight();
    ev.upAxis = player.GetWorldUp();
    ev.forwardAxis = player.GetWorldForward();
    ev.targetColor = GetMemoryWeaponColor(player, targetType);
    ev.progress = 0.0f;
    ev.isSwitchBurst = false;
    ev.isRevert = false;
    ev.isDepleted = false;
    player.pendingWeaponTransformEvents_.push_back(ev);
}

// パージ・弾切れ時の変身解除アニメーション（手前→奥の逆スキャン＋途中で旧パーツ分離＆通常モデル復帰）を開始する
void PlayerModularParts::StartWeaponRevertAnim(Player& player, MemoryType previousType, bool isDepleted) {
    player.weaponTransformAnim_.active = true;
    player.weaponTransformAnim_.hasSwitchedModel = false;
    player.weaponTransformAnim_.isRevert = true;
    player.weaponTransformAnim_.isDepleted = isDepleted;
    player.weaponTransformAnim_.timer = 0.0f;
    player.weaponTransformAnim_.emitAccum = 0.0f;
    player.weaponTransformAnim_.targetType = MemoryType::NONE;
    player.weaponTransformAnim_.sourceType = previousType;

    Player::WeaponTransformVfxEvent ev;
    ev.bodyWeaponPos = player.GetWorldPosition();
    ev.leftTipPos = player.GetLeftWingPosition();
    ev.rightTipPos = player.GetRightWingPosition();
    ev.rightAxis = player.GetWorldRight();
    ev.upAxis = player.GetWorldUp();
    ev.forwardAxis = player.GetWorldForward();
    ev.targetColor = GetMemoryWeaponColor(player, previousType);
    ev.progress = 0.0f;
    ev.isSwitchBurst = false;
    ev.isRevert = true;
    ev.isDepleted = isDepleted;
    player.pendingWeaponTransformEvents_.push_back(ev);
}

// メモリ取得時の武器換装処理（Player::EquipMemory から委譲される）
// 翼の破損状態と連動し、破損中は「予約(pendingMemoryType_)」に留め、修理完了時に自動換装する
void PlayerModularParts::EquipMemory(Player& player, MemoryType type) {
    if (player.isExecutionMode_ || player.isCutsceneActive_) {
        return;
    }

    if (type == MemoryType::NONE) {
        PurgeMemory(player);
        return;
    }

    // いずれかの翼が破壊されている間は換装不可とし、修理後に自動装備できるよう予約だけ保持する
    if (player.HasBrokenWing()) {
        player.pendingMemoryType_ = type;
        return;
    }

    player.pendingMemoryType_ = MemoryType::NONE;
    player.weaponManager_.EquipWeapon(type);
    StartWeaponTransformAnim(player, type);
}

// 装備中のメモリをパージして通常弾へ戻し、変形アニメとパーツモデルも通常形態へ同期する
void PlayerModularParts::PurgeMemory(Player& player) {
    player.weaponManager_.PurgeMemory(WeaponPurgeReason::SilentReset);
    player.pendingMemoryType_ = MemoryType::NONE;
    player.weaponTransformAnim_.active = false;
    player.weaponTransformAnim_.hasSwitchedModel = false;
    SyncWeaponPartModels(player);
}

// WeaponManager で発生した手動パージ・弾切れイベントを受け取り、
// 自機側の変身解除スキャンを開始する（モデル切替と旧パーツ3D分離はスキャン通過時に連動発火）
void PlayerModularParts::ProcessWeaponPurgeEvents(Player& player) {
    auto purgeEvents = player.weaponManager_.ConsumePurgeEvents();
    if (purgeEvents.empty()) {
        return;
    }

    const auto& lastEv = purgeEvents.back();
    if (lastEv.previousType == MemoryType::NONE ||
        player.isCutsceneActive_ || player.isDead_ || player.isExecutionMode_) {
        player.weaponTransformAnim_.active = false;
        player.weaponTransformAnim_.hasSwitchedModel = false;
        player.weaponTransformAnim_.isRevert = false;
        SyncWeaponPartModels(player);
        return;
    }

    StartWeaponRevertAnim(player, lastEv.previousType, lastEv.reason == WeaponPurgeReason::Depleted);
}

Vector3 PlayerModularParts::GetWingRootWorldPosition(const Player& player, int wingIndex) {
    Player::PlayerPart part = (wingIndex == 0) ? Player::PlayerPart::LeftWing : Player::PlayerPart::RightWing;
    return GetPartWorldOBB(player, part).center;
}

bool PlayerModularParts::DamageWing(Player& player, Player::PlayerPart wingPart, const Vector3* hitPos) {
    if (player.isGodMode_ || player.isDead_ || player.isRolling_ || player.isCutsceneActive_ || player.isExecutionMode_) return false;
    if (wingPart != Player::PlayerPart::LeftWing && wingPart != Player::PlayerPart::RightWing) return false;

    int idx = (wingPart == Player::PlayerPart::LeftWing) ? 0 : 1;
    int otherIdx = 1 - idx;

    if (player.wings_[otherIdx].state == Player::WingState::Broken) {
        return false;
    }

    auto& w = player.wings_[idx];
    if (w.state == Player::WingState::Broken || w.hitCooldown > 0.0f) {
        return false;
    }

    w.hp = (std::max)(0, w.hp - 1);
    w.hitCooldown = kWingHitCooldownFrames;
    Vector3 fxPos = hitPos ? *hitPos : GetWingRootWorldPosition(player, idx);

    if (w.hp == 1) {
        w.state = Player::WingState::Damaged;
        w.damageFlashTimer = kWingDamagedFlashDuration;
        SoundManager::GetInstance()->PlaySE("small_explosion.mp3", kWingDamagedSeVolume);
    } else {
        w.state = Player::WingState::Broken;
        w.breakAnimTimer = kWingBrokenAnimDuration;
        w.damageFlashTimer = kWingBrokenFlashDuration;
        w.prismEmitTimer = kWingBrokenPrismEmitInit;
        w.shortFlashTimer = kWingBrokenShortFlashInit;
        w.pendingBurstShorts = 1;
        float wingSign = (idx == 0) ? -1.0f : 1.0f;
        player.pendingWingVfxEvents_.push_back({ fxPos, player.GetWorldRight(), player.GetWorldForward(), wingSign, true, false, player.wingBreakVfxParams_ });

        // 翼が破壊された瞬間は、装備中の特殊武器（および換装予約）を強制パージして通常弾へ戻す
        if (player.weaponManager_.GetCurrentType() != MemoryType::NONE || player.pendingMemoryType_ != MemoryType::NONE) {
            player.weaponManager_.PurgeMemory();
            player.pendingMemoryType_ = MemoryType::NONE;
            player.weaponTransformAnim_.active = false;
            player.weaponTransformAnim_.hasSwitchedModel = false;
            SyncWeaponPartModels(player);
        }

        float sign = (idx == 0) ? 1.0f : -1.0f;
        player.cameraPunchAngle_ = sign * kWingBrokenCameraPunchAngle;
        player.cameraPunchVelocity_ = sign * kWingBrokenCameraPunchVel;
        player.damageEffectTimer_ = (std::max)(player.damageEffectTimer_, kWingBrokenDamageEffectDuration);
        SoundManager::GetInstance()->PlaySE("explosion.mp3", kWingBrokenSeVolume);
    }

    return true;
}

void PlayerModularParts::RepairWings(Player& player) {
    for (int i = 0; i < 2; ++i) {
        auto& w = player.wings_[i];
        w.state = Player::WingState::Intact;
        w.hp = Player::WingSlot::kMaxHp;
        w.hitCooldown = 0.0f;
        w.breakAnimTimer = 0.0f;
        w.damageFlashTimer = 0.0f;
        w.prismEmitTimer = 0.0f;
        w.shortFlashTimer = 0.0f;
        w.pendingBurstShorts = 0;
        if (w.modelObject) {
            w.modelObject->SetColor(player.color_);
        }
        if (w.tipModelObject) {
            w.tipModelObject->SetColor(player.color_);
        }
    }

    // 翼の修理完了時、破損中に拾って予約されていたメモリ(pendingMemoryType_)があれば自動で武器換装を発動する
    if (player.pendingMemoryType_ != MemoryType::NONE) {
        MemoryType toEquip = player.pendingMemoryType_;
        player.pendingMemoryType_ = MemoryType::NONE;
        player.weaponManager_.EquipWeapon(toEquip);
        StartWeaponTransformAnim(player, toEquip);
    } else {
        SyncWeaponPartModels(player);
    }
    Update(player, 0.0f);
}

void PlayerModularParts::SetColor(Player& player, const Vector4& color) {
    if (player.object_) {
        player.object_->SetColor(color);
    }
    if (player.bodyWeaponObject_) {
        player.bodyWeaponObject_->SetColor(color);
    }
    for (int i = 0; i < 2; ++i) {
        if (player.wings_[i].modelObject) {
            player.wings_[i].modelObject->SetColor(color);
        }
        if (player.wings_[i].tipModelObject) {
            player.wings_[i].tipModelObject->SetColor(color);
        }
    }
}

void PlayerModularParts::SetSelectLightings(Player& player, int32_t mode) {
    if (player.object_) {
        player.object_->SetSelectLightings(mode);
    }
    if (player.bodyWeaponObject_) {
        player.bodyWeaponObject_->SetSelectLightings(mode);
    }
    for (int i = 0; i < 2; ++i) {
        if (player.wings_[i].modelObject) {
            player.wings_[i].modelObject->SetSelectLightings(mode);
        }
        if (player.wings_[i].tipModelObject) {
            player.wings_[i].tipModelObject->SetSelectLightings(mode);
        }
    }
}

void PlayerModularParts::Update(Player& player, float gameSpeed) {
    const float dtSec = (1.0f / 60.0f) * gameSpeed;

    if (player.colliderObject_) {
        Vector3 bodyOffset{}, bodySize{};
        GetPartLocalBox(player, Player::PlayerPart::Body, bodyOffset, bodySize);
        player.colliderObject_->SetScale(bodySize);
        player.colliderObject_->Update();
    }

    float invSX = (std::abs(player.playerScale_.x) > 0.0001f) ? (1.0f / player.playerScale_.x) : 1.0f;
    float invSY = (std::abs(player.playerScale_.y) > 0.0001f) ? (1.0f / player.playerScale_.y) : 1.0f;
    float invSZ = (std::abs(player.playerScale_.z) > 0.0001f) ? (1.0f / player.playerScale_.z) : 1.0f;

    MemoryType activeMemType = player.weaponManager_.GetCurrentType();
    bool hasMemoryColor = (activeMemType != MemoryType::NONE);
    Vector4 memoryWeaponColor = GetMemoryWeaponColor(player, activeMemType);

    bool isTransformActive = player.weaponTransformAnim_.active && !player.isCutsceneActive_ && !player.isDead_;
    float transformProgress = 0.0f;
    int32_t transformPartLighting = hasMemoryColor ? Object3d::LightingMode::kWeaponMissileCyber : Object3d::LightingMode::kPlayerCyber;
    Vector4 transformPartColor = hasMemoryColor ? memoryWeaponColor : player.color_;

    if (isTransformActive && gameSpeed > 0.0f) {
        const bool isRevert = player.weaponTransformAnim_.isRevert;
        const bool isDepleted = player.weaponTransformAnim_.isDepleted;
        const float switchTime = isRevert ? Player::WeaponTransformAnim::kRevertSwitchTime : Player::WeaponTransformAnim::kSwitchTime;
        const float scanDuration = isRevert ? Player::WeaponTransformAnim::kRevertScanDuration : Player::WeaponTransformAnim::kScanDuration;
        const float totalDuration = isRevert ? Player::WeaponTransformAnim::kRevertTotalDuration : Player::WeaponTransformAnim::kTotalDuration;
        const Vector4 vfxColor = isRevert
            ? GetMemoryWeaponColor(player, player.weaponTransformAnim_.sourceType)
            : GetMemoryWeaponColor(player, player.weaponTransformAnim_.targetType);

        player.weaponTransformAnim_.timer += dtSec;
        player.weaponTransformAnim_.emitAccum -= dtSec;

        if (!player.weaponTransformAnim_.hasSwitchedModel && player.weaponTransformAnim_.timer >= switchTime) {
            player.weaponTransformAnim_.hasSwitchedModel = true;

            // 変身解除時は通常モデルへ差し替える直前に旧武器パーツの3D分離スナップショットを発火
            if (isRevert && player.weaponTransformAnim_.sourceType != MemoryType::NONE) {
                WeaponPurgeVfx::SpawnRequest req;
                req.rightAxis = player.GetWorldRight();
                req.upAxis = player.GetWorldUp();
                req.forwardAxis = player.GetWorldForward();
                req.weaponColor = vfxColor;
                req.isDepleted = isDepleted;

                if (player.hasBodyWeaponModel_ && player.bodyWeaponObject_ && !player.bodyWeaponModelName_.empty()) {
                    WeaponPurgeVfx::PartSnapshot snap;
                    snap.slot = WeaponPurgeVfx::PartSlot::BodyWeapon;
                    snap.modelName = player.bodyWeaponModelName_;
                    snap.worldMatrix = player.bodyWeaponObject_->GetmatWorld();
                    snap.visualCenterPos = player.GetWorldPosition();
                    req.parts.push_back(std::move(snap));
                }
                if (player.wings_[0].state != Player::WingState::Broken &&
                    player.wings_[0].hasTipModel && player.wings_[0].tipModelObject &&
                    !player.leftWingTipModelName_.empty()) {
                    WeaponPurgeVfx::PartSnapshot snap;
                    snap.slot = WeaponPurgeVfx::PartSlot::LeftTip;
                    snap.modelName = player.leftWingTipModelName_;
                    snap.worldMatrix = player.wings_[0].tipModelObject->GetmatWorld();
                    snap.visualCenterPos = player.GetLeftWingPosition();
                    req.parts.push_back(std::move(snap));
                }
                if (player.wings_[1].state != Player::WingState::Broken &&
                    player.wings_[1].hasTipModel && player.wings_[1].tipModelObject &&
                    !player.rightWingTipModelName_.empty()) {
                    WeaponPurgeVfx::PartSnapshot snap;
                    snap.slot = WeaponPurgeVfx::PartSlot::RightTip;
                    snap.modelName = player.rightWingTipModelName_;
                    snap.worldMatrix = player.wings_[1].tipModelObject->GetmatWorld();
                    snap.visualCenterPos = player.GetRightWingPosition();
                    req.parts.push_back(std::move(snap));
                }
                if (!req.parts.empty()) {
                    player.pendingWeaponPurgeEvents_.push_back(std::move(req));
                }
            }

            SyncWeaponPartModels(player);

            Player::WeaponTransformVfxEvent burstEv;
            burstEv.bodyWeaponPos = player.GetWorldPosition();
            burstEv.leftTipPos = player.GetLeftWingPosition();
            burstEv.rightTipPos = player.GetRightWingPosition();
            burstEv.rightAxis = player.GetWorldRight();
            burstEv.upAxis = player.GetWorldUp();
            burstEv.forwardAxis = player.GetWorldForward();
            burstEv.targetColor = isRevert ? kRevertCyanColor : vfxColor;
            burstEv.progress = 1.0f;
            burstEv.isSwitchBurst = true;
            burstEv.isRevert = isRevert;
            burstEv.isDepleted = isDepleted;
            player.pendingWeaponTransformEvents_.push_back(burstEv);
        }

        if (player.weaponTransformAnim_.timer <= scanDuration && player.weaponTransformAnim_.emitAccum <= 0.0f) {
            player.weaponTransformAnim_.emitAccum = kTransformEmitInterval;
            Player::WeaponTransformVfxEvent ev;
            ev.bodyWeaponPos = player.GetWorldPosition();
            ev.leftTipPos = player.GetLeftWingPosition();
            ev.rightTipPos = player.GetRightWingPosition();
            ev.rightAxis = player.GetWorldRight();
            ev.upAxis = player.GetWorldUp();
            ev.forwardAxis = player.GetWorldForward();
            ev.targetColor = (isRevert && player.weaponTransformAnim_.hasSwitchedModel)
                ? kRevertCyanColor
                : vfxColor;
            ev.progress = std::clamp(player.weaponTransformAnim_.timer / scanDuration, 0.0f, 1.0f);
            ev.isSwitchBurst = false;
            ev.isRevert = isRevert;
            ev.isDepleted = isDepleted;
            player.pendingWeaponTransformEvents_.push_back(ev);
        }

        if (player.weaponTransformAnim_.timer >= totalDuration) {
            player.weaponTransformAnim_.active = false;
            player.weaponTransformAnim_.isRevert = false;
            isTransformActive = false;
        }
    }

    if (isTransformActive) {
        const bool isRevert = player.weaponTransformAnim_.isRevert;
        const float totalDuration = isRevert ? Player::WeaponTransformAnim::kRevertTotalDuration : Player::WeaponTransformAnim::kTotalDuration;
        Vector4 targetCol;
        if (isRevert) {
            // 変身解除：切替前は旧武器色で白熱、切替後は通常弾シアンへ定着
            targetCol = player.weaponTransformAnim_.hasSwitchedModel
                ? kRevertCyanColor
                : GetMemoryWeaponColor(player, player.weaponTransformAnim_.sourceType);
        } else {
            targetCol = (player.weaponTransformAnim_.targetType != MemoryType::NONE)
                ? GetMemoryWeaponColor(player, player.weaponTransformAnim_.targetType)
                : Vector4{ 0.20f, 1.0f, 0.90f, 1.0f };
        }
        transformProgress = std::clamp(player.weaponTransformAnim_.timer / totalDuration, 0.0f, 1.0f);
        transformPartLighting = Object3d::LightingMode::kWeaponTransformScan;
        transformPartColor = targetCol;
    }

    for (int i = 0; i < 2; ++i) {
        auto& w = player.wings_[i];
        Player::PlayerPart part = (i == 0) ? Player::PlayerPart::LeftWing : Player::PlayerPart::RightWing;
        Vector3 localOffset{}, localSize{};
        GetPartLocalBox(player, part, localOffset, localSize);

        if (gameSpeed > 0.0f) {
            if (w.hitCooldown > 0.0f) {
                w.hitCooldown = (std::max)(0.0f, w.hitCooldown - gameSpeed);
            }
            if (w.breakAnimTimer > 0.0f) {
                w.breakAnimTimer = (std::max)(0.0f, w.breakAnimTimer - dtSec);
            }
            if (w.damageFlashTimer > 0.0f) {
                w.damageFlashTimer = (std::max)(0.0f, w.damageFlashTimer - dtSec);
            }
            if (w.shortFlashTimer > 0.0f) {
                w.shortFlashTimer = (std::max)(0.0f, w.shortFlashTimer - dtSec);
            }
            w.glitchPhase += dtSec * 14.0f;

            if (!player.isDead_ && !player.isCutsceneActive_ && w.state == Player::WingState::Broken) {
                w.prismEmitTimer -= dtSec;
                if (w.prismEmitTimer <= 0.0f) {
                    auto rand01 = []() -> float { return static_cast<float>(std::rand() % 1000) * 0.001f; };
                    float wingSign = (i == 0) ? -1.0f : 1.0f;
                    player.pendingWingVfxEvents_.push_back({ GetWingRootWorldPosition(player, i), player.GetWorldRight(), player.GetWorldForward(), wingSign, true, true, player.wingBreakVfxParams_ });

                    w.shortFlashTimer = (std::max)(0.09f, player.wingBreakVfxParams_.sparkLife * 1.25f);

                    if (w.pendingBurstShorts > 0) {
                        --w.pendingBurstShorts;
                        w.prismEmitTimer = 0.07f + rand01() * 0.09f;
                    } else {
                        float minGap = (std::max)(0.10f, player.wingBreakVfxParams_.shortIntervalMin);
                        float maxGap = (std::max)(minGap, player.wingBreakVfxParams_.shortIntervalMax);
                        float nextWait = minGap + rand01() * (maxGap - minGap);
                        if (w.breakAnimTimer > 0.0f) {
                            nextWait *= 0.45f;
                        }
                        w.prismEmitTimer = nextWait;

                        float chance = std::clamp(player.wingBreakVfxParams_.doubleShortChance, 0.0f, 1.0f);
                        if (rand01() < chance) {
                            w.pendingBurstShorts = (rand01() < 0.25f) ? 2 : 1;
                        }
                    }
                }
            }
        }

        float wingDecayParam = (w.state == Player::WingState::Broken) ? 1.35f : 0.0f;

        const Vector4 bodyCurCol = player.object_ ? player.object_->GetColor() : player.color_;
        const int32_t bodyCurLight = player.object_ ? player.object_->GetSelectLightings() : 8;
        const bool isSyncingCutsceneVisual = player.isCutsceneActive_ || (bodyCurCol.w < 0.999f);

        // 1. 胴体武器パーツ
        if (i == 0 && player.bodyWeaponObject_ && player.hasBodyWeaponModel_) {
            player.bodyWeaponObject_->SetScale({ 1.0f, 1.0f, 1.0f });
            if (isSyncingCutsceneVisual) {
                player.bodyWeaponObject_->SetSelectLightings(bodyCurLight);
                player.bodyWeaponObject_->SetColor(bodyCurCol);
            } else if (isTransformActive) {
                player.bodyWeaponObject_->SetSelectLightings(transformPartLighting);
                player.bodyWeaponObject_->SetColor(transformPartColor);
                player.bodyWeaponObject_->SetShininess(transformProgress);
            } else {
                player.bodyWeaponObject_->SetSelectLightings(hasMemoryColor ? Object3d::LightingMode::kWeaponMissileCyber : Object3d::LightingMode::kPlayerCyber);
                if (player.damageFlashTimer_ > 0.0f) {
                    player.bodyWeaponObject_->SetColor(kDamageRedFlashColor);
                } else {
                    player.bodyWeaponObject_->SetColor(hasMemoryColor ? memoryWeaponColor : player.color_);
                }
            }
            player.bodyWeaponObject_->Update();
        }

        // 2. 翼本体＆翼端パーツ
        if (w.modelObject && player.isUsingModularParts_) {
            if (isSyncingCutsceneVisual) {
                w.modelObject->SetSelectLightings(bodyCurLight);
                w.modelObject->SetColor(bodyCurCol);
                w.modelObject->SetFresnelF0(0.0f);
                w.modelObject->Update();

                if (w.tipModelObject && w.hasTipModel) {
                    w.tipModelObject->SetSelectLightings(bodyCurLight);
                    w.tipModelObject->SetColor(bodyCurCol);
                    w.tipModelObject->SetScale({ 1.0f, 1.0f, 1.0f });
                    w.tipModelObject->Update();
                }
            } else {
                Vector4 wingCol = player.color_;
                if (player.damageFlashTimer_ > 0.0f || w.damageFlashTimer > 0.0f) {
                    wingCol = { 1.45f, 0.18f, 0.28f, 1.0f };
                } else if (w.state == Player::WingState::Damaged) {
                    float pulse = 0.5f + 0.5f * std::sinf(w.glitchPhase * 1.4f);
                    wingCol = { 1.50f + 0.25f * pulse, 0.28f + 0.18f * pulse, 0.12f, 1.0f };
                }
                w.modelObject->SetSelectLightings(Object3d::LightingMode::kPlayerCyber);
                w.modelObject->SetColor(wingCol);
                w.modelObject->SetFresnelF0(wingDecayParam);
                w.modelObject->SetShininess(w.glitchPhase);
                w.modelObject->Update();

                if (w.tipModelObject && w.hasTipModel) {
                    w.tipModelObject->SetScale({ 1.0f, 1.0f, 1.0f });
                    if (isTransformActive) {
                        w.tipModelObject->SetSelectLightings(transformPartLighting);
                        w.tipModelObject->SetColor(transformPartColor);
                        w.tipModelObject->SetShininess(transformProgress);
                    } else {
                        w.tipModelObject->SetSelectLightings(hasMemoryColor ? 11 : 8);
                        if (player.damageFlashTimer_ > 0.0f || w.damageFlashTimer > 0.0f) {
                            w.tipModelObject->SetColor({ 1.45f, 0.18f, 0.28f, 1.0f });
                        } else {
                            w.tipModelObject->SetColor(hasMemoryColor ? memoryWeaponColor : wingCol);
                        }
                    }
                    w.tipModelObject->Update();
                }
            }
        }

        // 3. 破損・損傷ワイヤーフレーム
        if (w.wireframeObject) {
            float glitchJitter = 0.0f;
            Vector4 wireCol = { 1.0f, 0.45f, 0.08f, 1.0f };
            if (w.state == Player::WingState::Broken) {
                float burstRatio = std::clamp(w.breakAnimTimer / 1.4f, 0.0f, 1.0f);
                float shortRatio = std::clamp(w.shortFlashTimer / 0.14f, 0.0f, 1.0f);
                glitchJitter = (0.14f * burstRatio + 0.065f * shortRatio) * std::sinf(w.glitchPhase * (shortRatio > 0.0f ? 6.5f : 2.7f));
                float pulse = 0.5f + 0.5f * std::sinf(w.glitchPhase * 0.9f);
                float baseR = 1.0f;
                float baseG = (1.0f - burstRatio) * (0.38f + 0.26f * pulse) + burstRatio * (0.16f + 0.48f * pulse);
                float baseB = 0.06f + 0.08f * burstRatio;
                wireCol = {
                    baseR + 0.45f * shortRatio,
                    baseG + (1.35f - baseG) * (shortRatio * 0.85f),
                    baseB + (1.50f - baseB) * (shortRatio * 0.90f),
                    1.0f
                };
            } else if (w.state == Player::WingState::Damaged) {
                float pulse = 0.5f + 0.5f * std::sinf(w.glitchPhase * 1.4f);
                glitchJitter = 0.02f * std::sinf(w.glitchPhase * 3.1f);
                wireCol = { 1.0f, 0.55f + 0.22f * pulse, 0.08f, 1.0f };
            }
            w.wireframeObject->SetColor(wireCol);

            if (w.hasDedicatedModel) {
                w.wireframeObject->SetFresnelF0(wingDecayParam);
                w.wireframeObject->SetTranslate({ glitchJitter, glitchJitter * 0.4f, 0.0f });
                w.wireframeObject->SetScale({ 1.0f, 1.0f, 1.0f });
            } else {
                w.wireframeObject->SetFresnelF0(0.0f);
                w.wireframeObject->SetTranslate({
                    (localOffset.x + glitchJitter) * invSX,
                    (localOffset.y + glitchJitter * 0.4f) * invSY,
                    localOffset.z * invSZ
                });
                w.wireframeObject->SetScale({
                    localSize.x * invSX,
                    localSize.y * invSY,
                    localSize.z * invSZ
                });
            }
            w.wireframeObject->Update();

            if (w.tipWireframeObject && w.hasTipModel && w.hasDedicatedModel) {
                w.tipWireframeObject->SetFresnelF0(0.0f);
                w.tipWireframeObject->SetColor(wireCol);
                w.tipWireframeObject->Update();
            }
        }

        // 4. 翼デバッグコライダーの更新
        if (w.colliderObject) {
            w.colliderObject->SetTranslate({
                localOffset.x * invSX,
                localOffset.y * invSY,
                localOffset.z * invSZ
            });
            w.colliderObject->SetScale({
                localSize.x * invSX,
                localSize.y * invSY,
                localSize.z * invSZ
            });
            w.colliderObject->Update();
        }
    }
}

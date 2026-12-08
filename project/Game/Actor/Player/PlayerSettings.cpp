#include "PlayerSettings.h"
#include "Player.h"
#include "externals/nlohmann/json.hpp"
#include <fstream>
#include <filesystem>
#include <cstdio>

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

using namespace KHEngine;

void PlayerSettings::Load(Player& player, const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return;
    }

    nlohmann::json j;
    file >> j;

    if (j.contains("speed")) player.speed_ = j["speed"];
    if (j.contains("reticleSpeed")) player.reticleSpeed_ = j["reticleSpeed"];
    if (j.contains("moveLimitX")) player.moveLimitX_ = j["moveLimitX"];
    if (j.contains("moveLimitY")) player.moveLimitY_ = j["moveLimitY"];
    if (j.contains("attackInterval")) player.attackInterval_ = j["attackInterval"];
    if (j.contains("rollMaxTime")) player.rollMaxTime_ = j["rollMaxTime"];
    if (j.contains("playerLimitX")) { player.playerLimitX_ = j["playerLimitX"]; player.targetLimitX_ = player.playerLimitX_; }
    if (j.contains("playerLimitYMin")) { player.playerLimitYMin_ = j["playerLimitYMin"]; player.targetLimitYMin_ = player.playerLimitYMin_; }
    if (j.contains("playerLimitYMax")) { player.playerLimitYMax_ = j["playerLimitYMax"]; player.targetLimitYMax_ = player.playerLimitYMax_; }
    if (j.contains("followSpeed")) player.followSpeed_ = j["followSpeed"];
    if (j.contains("bulletSpeed")) player.bulletSpeed_ = j["bulletSpeed"];
    if (j.contains("modelName")) player.modelName_ = j["modelName"];
    if (j.contains("reflection")) player.reflection_ = j["reflection"];
    if (j.contains("playerScale")) {
        player.playerScale_ = { j["playerScale"][0], j["playerScale"][1], j["playerScale"][2] };
    }
    if (j.contains("colliderSize")) {
        player.colliderSize_ = { j["colliderSize"][0], j["colliderSize"][1], j["colliderSize"][2] };
        if (player.colliderObject_) {
            player.colliderObject_->SetScale(player.colliderSize_);
        }
    }
    if (j.contains("bodyColliderWidth")) {
        player.bodyColliderWidth_ = j["bodyColliderWidth"];
    }
    if (j.contains("wingColliderSize")) {
        auto arr = j["wingColliderSize"];
        if (arr.is_array() && arr.size() == 3) {
            player.wingColliderSize_ = { arr[0], arr[1], arr[2] };
        }
    }
    if (j.contains("wingColliderOffset")) {
        auto arr = j["wingColliderOffset"];
        if (arr.is_array() && arr.size() == 3) {
            player.wingColliderOffset_ = { arr[0], arr[1], arr[2] };
        }
    }
    if (j.contains("wingShortVfx") && j["wingShortVfx"].is_object()) {
        const auto& v = j["wingShortVfx"];
        if (v.contains("shortIntervalMin"))  player.wingBreakVfxParams_.shortIntervalMin = v["shortIntervalMin"];
        if (v.contains("shortIntervalMax"))  player.wingBreakVfxParams_.shortIntervalMax = v["shortIntervalMax"];
        if (v.contains("doubleShortChance")) player.wingBreakVfxParams_.doubleShortChance = v["doubleShortChance"];
        if (v.contains("sparkCount"))        player.wingBreakVfxParams_.sparkCount = v["sparkCount"];
        if (v.contains("sparkLength"))       player.wingBreakVfxParams_.sparkLength = v["sparkLength"];
        if (v.contains("sparkLife"))         player.wingBreakVfxParams_.sparkLife = v["sparkLife"];
        if (v.contains("emitCount"))         player.wingBreakVfxParams_.emitCount = v["emitCount"];
        if (v.contains("scaleMin"))          player.wingBreakVfxParams_.scaleMin = v["scaleMin"];
        if (v.contains("scaleMax"))          player.wingBreakVfxParams_.scaleMax = v["scaleMax"];
        if (v.contains("lifeMin"))           player.wingBreakVfxParams_.lifeMin = v["lifeMin"];
        if (v.contains("lifeMax"))           player.wingBreakVfxParams_.lifeMax = v["lifeMax"];
        if (v.contains("backSpeed"))         player.wingBreakVfxParams_.backSpeed = v["backSpeed"];
        if (v.contains("spreadSpeed"))       player.wingBreakVfxParams_.spreadSpeed = v["spreadSpeed"];
        if (v.contains("drag"))              player.wingBreakVfxParams_.drag = v["drag"];
        if (v.contains("playerFollowRate"))  player.wingBreakVfxParams_.playerFollowRate = v["playerFollowRate"];
        if (v.contains("spawnOffsetX"))      player.wingBreakVfxParams_.spawnOffsetX = v["spawnOffsetX"];
        if (v.contains("spawnAreaWidth"))    player.wingBreakVfxParams_.spawnAreaWidth = v["spawnAreaWidth"];
        if (v.contains("spawnAreaDepth"))    player.wingBreakVfxParams_.spawnAreaDepth = v["spawnAreaDepth"];
        if (v.contains("spawnAreaHeight"))   player.wingBreakVfxParams_.spawnAreaHeight = v["spawnAreaHeight"];
    }
    if (j.contains("hp")) {
        player.hp_ = j["hp"];
    }
    if (j.contains("maxHp")) {
        player.maxHp_ = j["maxHp"];
    }
    if (j.contains("color")) {
        auto c = j["color"];
        if (c.is_array() && c.size() == 4) {
            player.color_ = { c[0], c[1], c[2], c[3] };
        }
    }
    if (j.contains("modelPosOffset")) {
        auto arr = j["modelPosOffset"];
        if (arr.is_array() && arr.size() == 3) player.modelPosOffset_ = { arr[0], arr[1], arr[2] };
    }
    if (j.contains("modelRotOffset")) {
        auto arr = j["modelRotOffset"];
        if (arr.is_array() && arr.size() == 3) player.modelRotOffset_ = { arr[0], arr[1], arr[2] };
    }
    if (j.contains("terrainKnockbackPower")) player.terrainKnockbackPower_ = j["terrainKnockbackPower"];
    if (j.contains("terrainPushMargin")) player.terrainPushMargin_ = j["terrainPushMargin"];
    if (j.contains("terrainCollisionRadius")) player.terrainCollisionRadius_ = j["terrainCollisionRadius"];
    if (j.contains("lockOnCompleteTime")) player.lockOnCompleteTime_ = j["lockOnCompleteTime"];
    if (j.contains("lockOnInterval")) player.lockOnInterval_ = j["lockOnInterval"];
    if (j.contains("missileReloadTime")) player.missileReloadTime_ = j["missileReloadTime"];
    if (j.contains("lockOnMaxDistance")) player.lockOnMaxDistance_ = j["lockOnMaxDistance"];
    file.close();

    if (player.object_) {
        player.ApplyModularPartModels();
        player.object_->SetColor(player.color_);
        player.object_->SetEnvironmentCoefficient(player.reflection_ ? 1.0f : 0.0f);
        if (player.accessory_) {
            player.accessory_->SetParent(player.object_.get());
        }
        player.UpdateModularWingObjectsAndColliders(0.0f);
    }
}

void PlayerSettings::Save(const Player& player, const std::string& filepath) {
    nlohmann::json j;
    j["speed"] = player.speed_;
    j["reticleSpeed"] = player.reticleSpeed_;
    j["moveLimitX"] = player.moveLimitX_;
    j["moveLimitY"] = player.moveLimitY_;
    j["attackInterval"] = player.attackInterval_;
    j["rollMaxTime"] = player.rollMaxTime_;
    j["playerLimitX"] = player.playerLimitX_;
    j["playerLimitYMin"] = player.playerLimitYMin_;
    j["playerLimitYMax"] = player.playerLimitYMax_;
    j["followSpeed"] = player.followSpeed_;
    j["bulletSpeed"] = player.bulletSpeed_;
    j["modelName"] = player.modelName_;
    j["reflection"] = player.reflection_;
    j["color"] = { player.color_.x, player.color_.y, player.color_.z, player.color_.w };
    j["modelPosOffset"] = { player.modelPosOffset_.x, player.modelPosOffset_.y, player.modelPosOffset_.z };
    j["modelRotOffset"] = { player.modelRotOffset_.x, player.modelRotOffset_.y, player.modelRotOffset_.z };
    j["playerScale"] = { player.playerScale_.x, player.playerScale_.y, player.playerScale_.z };
    j["colliderSize"] = { player.colliderSize_.x, player.colliderSize_.y, player.colliderSize_.z };
    j["bodyColliderWidth"] = player.bodyColliderWidth_;
    j["wingColliderSize"] = { player.wingColliderSize_.x, player.wingColliderSize_.y, player.wingColliderSize_.z };
    j["wingColliderOffset"] = { player.wingColliderOffset_.x, player.wingColliderOffset_.y, player.wingColliderOffset_.z };
    j["wingShortVfx"] = {
        { "shortIntervalMin", player.wingBreakVfxParams_.shortIntervalMin },
        { "shortIntervalMax", player.wingBreakVfxParams_.shortIntervalMax },
        { "doubleShortChance", player.wingBreakVfxParams_.doubleShortChance },
        { "sparkCount", player.wingBreakVfxParams_.sparkCount },
        { "sparkLength", player.wingBreakVfxParams_.sparkLength },
        { "sparkLife", player.wingBreakVfxParams_.sparkLife },
        { "emitCount", player.wingBreakVfxParams_.emitCount },
        { "scaleMin", player.wingBreakVfxParams_.scaleMin },
        { "scaleMax", player.wingBreakVfxParams_.scaleMax },
        { "lifeMin", player.wingBreakVfxParams_.lifeMin },
        { "lifeMax", player.wingBreakVfxParams_.lifeMax },
        { "backSpeed", player.wingBreakVfxParams_.backSpeed },
        { "spreadSpeed", player.wingBreakVfxParams_.spreadSpeed },
        { "drag", player.wingBreakVfxParams_.drag },
        { "playerFollowRate", player.wingBreakVfxParams_.playerFollowRate },
        { "spawnOffsetX", player.wingBreakVfxParams_.spawnOffsetX },
        { "spawnAreaWidth", player.wingBreakVfxParams_.spawnAreaWidth },
        { "spawnAreaDepth", player.wingBreakVfxParams_.spawnAreaDepth },
        { "spawnAreaHeight", player.wingBreakVfxParams_.spawnAreaHeight }
    };
    j["hp"] = player.hp_;
    j["maxHp"] = player.maxHp_;
    j["terrainKnockbackPower"] = player.terrainKnockbackPower_;
    j["terrainPushMargin"] = player.terrainPushMargin_;
    j["terrainCollisionRadius"] = player.terrainCollisionRadius_;
    j["lockOnCompleteTime"] = player.lockOnCompleteTime_;
    j["lockOnInterval"] = player.lockOnInterval_;
    j["missileReloadTime"] = player.missileReloadTime_;
    j["lockOnMaxDistance"] = player.lockOnMaxDistance_;

    std::filesystem::path p(filepath);
    if (p.has_parent_path()) {
        std::filesystem::create_directories(p.parent_path());
    }

    std::ofstream file(filepath);
    if (file.is_open()) {
        file << j.dump(4);
        file.close();
    }
}

void PlayerSettings::DrawImGui(Player& player) {
#ifdef USE_IMGUI
    // デバッグ・チート機能
    if (ImGui::CollapsingHeader("Debug & Cheats", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("ゴッドモード (無敵 / God Mode)", &player.isGodMode_);
        ImGui::SameLine();
        if (ImGui::Button("HP 全快 (Heal Full)")) {
            player.hp_ = player.maxHp_;
            player.isDead_ = false;
        }
        ImGui::SameLine();
        if (ImGui::Button("即死 (Instant Kill)")) {
            player.hp_ = 0;
            player.isDead_ = true;
        }

        ImGui::DragInt("HP", &player.hp_, 10, 0, 10000);
        ImGui::DragInt("Max HP", &player.maxHp_, 10, 1, 10000);
        ImGui::Checkbox("ダブルショット (Double Shot)", &player.isDoubleShot_);

        ImGui::Separator();
        ImGui::Text("【翼破損＆モジュラーパーツ (Wing Damage)】");
        auto wingStateName = [](Player::WingState s) -> const char* {
            switch (s) {
            case Player::WingState::kIntact:  return "正常 (INTACT)";
            case Player::WingState::kDamaged: return "損傷警告 (DAMAGED)";
            case Player::WingState::kBroken:  return "破損 (BROKEN)";
            default:                         return "UNKNOWN";
            }
        };
        ImGui::Text("モデル構成: %s", player.isUsingModularParts_ ? "分割パーツ (body + wing_L/R)" : "単一フォールバック (player.obj)");
        ImGui::Text("左翼: %s [HP %d/%d] | 右翼: %s [HP %d/%d]",
            wingStateName(player.wings_[0].state), player.wings_[0].hp, Player::WingSlot::kMaxHp,
            wingStateName(player.wings_[1].state), player.wings_[1].hp, Player::WingSlot::kMaxHp);
        if (ImGui::Button("左翼ダメージ")) {
            player.wings_[0].hitCooldown = 0.0f;
            player.DamageWing(Player::PlayerPart::kLeftWing);
        }
        ImGui::SameLine();
        if (ImGui::Button("右翼ダメージ")) {
            player.wings_[1].hitCooldown = 0.0f;
            player.DamageWing(Player::PlayerPart::kRightWing);
        }
        ImGui::SameLine();
        if (ImGui::Button("両翼修復 (Repair)")) {
            player.RepairWings();
        }

        ImGui::Spacing();
        ImGui::Text("■ 翼・胴体コライダー調整 (Wing Collider)");
        bool colliderChanged = false;
        colliderChanged |= ImGui::DragFloat("胴体幅 (Body Width)", &player.bodyColliderWidth_, 0.05f, 0.2f, 6.0f, "%.2f");
        colliderChanged |= ImGui::DragFloat3("翼サイズ (W / H / D)", &player.wingColliderSize_.x, 0.05f, 0.1f, 8.0f, "%.2f");
        colliderChanged |= ImGui::DragFloat3("翼オフセット (X鏡像 / Y / Z)", &player.wingColliderOffset_.x, 0.05f, -5.0f, 5.0f, "%.2f");
        if (colliderChanged) {
            player.UpdateModularWingObjectsAndColliders(0.0f);
        }
        if (ImGui::Button("翼コライダー設定を保存 (Save JSON)")) {
            Save(player, "resources/json/player/player_settings.json");
        }
        ImGui::SameLine();
        if (ImGui::Button("再読込 (Reload JSON)")) {
            Load(player, "resources/json/player/player_settings.json");
        }

        ImGui::Spacing();
        if (ImGui::TreeNode("■ 翼破損ショート演出調整 (Wing Short VFX)")) {
            auto& vfx = player.wingBreakVfxParams_;
            ImGui::SliderFloat("最小休止間隔 (Interval Min s)", &vfx.shortIntervalMin, 0.15f, 3.00f, "%.2f s");
            ImGui::SliderFloat("最大休止間隔 (Interval Max s)", &vfx.shortIntervalMax, 0.25f, 5.00f, "%.2f s");
            if (vfx.shortIntervalMax < vfx.shortIntervalMin) {
                vfx.shortIntervalMax = vfx.shortIntervalMin;
            }
            ImGui::SliderFloat("連発ショート確率 (Double Chance)", &vfx.doubleShortChance, 0.0f, 1.0f, "%.2f");

            ImGui::Separator();
            ImGui::SliderInt("放電アーク本数 (Spark Count)", &vfx.sparkCount, 1, 16);
            ImGui::SliderFloat("放電アーク長さ (Spark Length)", &vfx.sparkLength, 0.20f, 2.50f, "%.2f");
            ImGui::SliderFloat("放電アーク寿命 (Spark Life s)", &vfx.sparkLife, 0.04f, 0.35f, "%.3f s");

            ImGui::Separator();
            ImGui::SliderInt("デジタル火花数 (Prism Count)", &vfx.emitCount, 0, 16);
            ImGui::SliderFloat("火花 最小サイズ (Scale Min)", &vfx.scaleMin, 0.02f, 0.30f, "%.2f");
            ImGui::SliderFloat("火花 最大サイズ (Scale Max)", &vfx.scaleMax, 0.03f, 0.45f, "%.2f");
            if (vfx.scaleMax < vfx.scaleMin) {
                vfx.scaleMax = vfx.scaleMin;
            }
            ImGui::SliderFloat("火花 最小寿命 (Life Min s)", &vfx.lifeMin, 0.04f, 0.60f, "%.2f s");
            ImGui::SliderFloat("火花 最大寿命 (Life Max s)", &vfx.lifeMax, 0.06f, 0.80f, "%.2f s");
            if (vfx.lifeMax < vfx.lifeMin) {
                vfx.lifeMax = vfx.lifeMin;
            }
            ImGui::SliderFloat("後方流れ速度 (Back Speed)", &vfx.backSpeed, 0.0f, 8.0f, "%.2f");
            ImGui::SliderFloat("拡散速度 (Spread Speed)", &vfx.spreadSpeed, 0.0f, 8.0f, "%.2f");
            ImGui::SliderFloat("減速/抵抗 (Drag)", &vfx.drag, 0.0f, 8.0f, "%.2f");
            ImGui::SliderFloat("自機追従率 (Follow Rate)", &vfx.playerFollowRate, 0.0f, 1.0f, "%.2f");
            ImGui::SliderFloat("発生オフセットX (断面位置)", &vfx.spawnOffsetX, -1.5f, 2.0f, "%.2f");
            ImGui::SliderFloat("発生幅 (Area Width)", &vfx.spawnAreaWidth, 0.0f, 2.5f, "%.2f");
            ImGui::SliderFloat("発生奥行 (Area Depth)", &vfx.spawnAreaDepth, 0.0f, 3.0f, "%.2f");
            ImGui::SliderFloat("発生高さ (Area Height)", &vfx.spawnAreaHeight, 0.0f, 1.5f, "%.2f");

            if (ImGui::Button("今すぐショートテスト (Test Short)")) {
                for (int i = 0; i < 2; ++i) {
                    if (player.wings_[i].state == Player::WingState::kBroken) {
                        player.wings_[i].prismEmitTimer = 0.0f;
                    }
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("保存 (Save JSON)")) {
                Save(player, "resources/json/player/player_settings.json");
            }
            ImGui::SameLine();
            if (ImGui::Button("初期値に戻す (Reset)")) {
                vfx = Player::WingBreakVfxParams{};
            }
            ImGui::TreePop();
        }

        ImGui::Separator();
        ImGui::Text("【メモリ武器システム (Memory System)】");
        const char* memNames[] = { "通常弾 (NONE)", "チャージ", "ボム", "拡散弾", "ファンネル", "サイバービット", "レーザー" };
        int currentTypeIdx = static_cast<int>(player.weaponManager_.GetCurrentType());
        if (currentTypeIdx >= 0 && currentTypeIdx < 7) {
            ImGui::Text("現在の形態: %s", memNames[currentTypeIdx]);
        }
        if (player.pendingMemoryType_ != MemoryType::kNone) {
            int pendingIdx = static_cast<int>(player.pendingMemoryType_);
            if (pendingIdx >= 0 && pendingIdx < 7) {
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "保持データ(翼修復で起動): %s", memNames[pendingIdx]);
            }
        }
        ImGui::Text("残弾 / 状態: %s", player.weaponManager_.GetAmmoText().c_str());

        if (ImGui::Button("通常弾に戻す (Purge)")) {
            player.PurgeMemory();
        }
        ImGui::SameLine();
        if (ImGui::Button("ボム (BOMB)")) {
            player.EquipMemory(MemoryType::kBomb);
        }
        ImGui::SameLine();
        if (ImGui::Button("拡散弾 (SPREAD)")) {
            player.EquipMemory(MemoryType::kSpread);
        }
        ImGui::SameLine();
        if (ImGui::Button("サイバービット (CYBER_BIT)")) {
            player.EquipMemory(MemoryType::kCyberBit);
        }
    }

    // 移動・可動域設定
    if (ImGui::CollapsingHeader("Movement & Range Settings", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("左右制限 X (Player Limit X)", &player.playerLimitX_, 5.0f, 50.0f, "%.1f");
        player.moveLimitX_ = player.playerLimitX_;
        player.targetLimitX_ = player.playerLimitX_;

        ImGui::SliderFloat("下限 Y (Player Limit Y Min)", &player.playerLimitYMin_, -20.0f, 0.0f, "%.1f");
        ImGui::SliderFloat("上限 Y (Player Limit Y Max)", &player.playerLimitYMax_, 0.0f, 30.0f, "%.1f");
        player.targetLimitYMin_ = player.playerLimitYMin_;
        player.targetLimitYMax_ = player.playerLimitYMax_;

        ImGui::Separator();
        ImGui::SliderFloat("移動速度 (Speed)", &player.speed_, 0.05f, 2.0f, "%.2f");
        ImGui::SliderFloat("照準速度 (Reticle Speed)", &player.reticleSpeed_, 0.1f, 3.0f, "%.2f");
        ImGui::SliderFloat("追従速度 (Follow Speed)", &player.followSpeed_, 0.01f, 0.5f, "%.3f");
        ImGui::SliderFloat("ロール時間 (Roll Max Time)", &player.rollMaxTime_, 5.0f, 60.0f, "%.0f frames");

        ImGui::Separator();
        ImGui::Text("ブーストゲージ設定 (Boost Settings)");
        char boostOverlay[64];
        if (player.isBoostOverheated_) snprintf(boostOverlay, sizeof(boostOverlay), "OVERHEAT! (%.0f%%)", player.GetBoostRatio() * 100.0f);
        else if (player.isBoosting_) snprintf(boostOverlay, sizeof(boostOverlay), "BOOSTING (%.0f%%)", player.GetBoostRatio() * 100.0f);
        else snprintf(boostOverlay, sizeof(boostOverlay), "%.0f / %.0f (%.0f%%)", player.boostEnergy_, player.maxBoostEnergy_, player.GetBoostRatio() * 100.0f);
        ImGui::ProgressBar(player.GetBoostRatio(), ImVec2(-1, 18), boostOverlay);
        ImGui::SliderFloat("最大ブースト量 (Max Boost)", &player.maxBoostEnergy_, 50.0f, 300.0f, "%.0f");
        ImGui::SliderFloat("消費速度 (Consume Rate)", &player.boostConsumeRate_, 0.1f, 2.0f, "%.2f /frame");
        ImGui::SliderFloat("回復速度 (Recover Rate)", &player.boostRecoverRate_, 0.05f, 1.5f, "%.2f /frame");
        if (ImGui::Button("ブースト全快 (Refill Boost)")) {
            player.ResetBoost();
        }

        ImGui::Separator();
        ImGui::Text("地形衝突パラメータ");
        ImGui::SliderFloat("ノックバック力", &player.terrainKnockbackPower_, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat("めり込み押し戻しマージン", &player.terrainPushMargin_, 0.01f, 0.5f, "%.2f");
        ImGui::SliderFloat("衝突判定半径", &player.terrainCollisionRadius_, 0.1f, 3.0f, "%.2f");
    }

    // 攻撃・戦闘設定
    if (ImGui::CollapsingHeader("Combat Settings")) {
        ImGui::SliderFloat("攻撃間隔 (Attack Interval)", &player.attackInterval_, 1.0f, 60.0f, "%.0f frames");
        ImGui::SliderFloat("弾速 (Bullet Speed)", &player.bulletSpeed_, 0.5f, 10.0f, "%.1f");
    }

    // ロックオン弾（ミサイル）設定
    if (ImGui::CollapsingHeader("ロックオン弾設定 (Lock-On / Missile Settings)", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat("ロックオン完了時間 (Lock Time)", &player.lockOnCompleteTime_, 1.0f, 120.0f, "%.0f frames");
        ImGui::TextDisabled("  ※約 %.2f 秒 (捕捉から照準完了までの時間)", player.lockOnCompleteTime_ / 60.0f);

        ImGui::SliderFloat("連続ロックオン間隔 (Lock Interval)", &player.lockOnInterval_, 5.0f, 180.0f, "%.0f frames");
        ImGui::TextDisabled("  ※約 %.2f 秒 (次の敵をロックするまでの間隔)", player.lockOnInterval_ / 60.0f);

        ImGui::SliderFloat("ミサイルリロード時間 (Reload Time)", &player.missileReloadTime_, 10.0f, 300.0f, "%.0f frames");
        ImGui::TextDisabled("  ※約 %.2f 秒 (全弾発射後の再装填時間)", player.missileReloadTime_ / 60.0f);

        ImGui::SliderFloat("ロックオン最大射程 (Max Distance)", &player.lockOnMaxDistance_, 50.0f, 800.0f, "%.0f m");

        ImGui::Spacing();
        if (ImGui::Button("ロックオン設定をJSONに保存 (Save Settings)", ImVec2(-1, 28))) {
            Save(player, "resources/json/player/player_settings.json");
        }
    }

    // モデル・外観設定
    if (ImGui::CollapsingHeader("Model & Visual Settings")) {
        const char* models[] = { "cube.obj", "player.obj", "monsterBall.obj", "suzanne.obj" };
        int currentModel = 0;
        for (int i = 0; i < 4; ++i) {
            if (player.modelName_ == models[i]) {
                currentModel = i;
                break;
            }
        }
        if (ImGui::Combo("Model", &currentModel, models, 4)) {
            player.modelName_ = models[currentModel];
            if (player.object_) {
                player.object_->SetModel(player.modelName_);
                player.object_->SetColor(player.color_);
                player.object_->SetEnvironmentTextureIndex(player.skyboxTexIndex_);
                player.object_->SetEnvironmentCoefficient(player.reflection_ ? 1.0f : 0.0f);
                if (player.accessory_) {
                    player.accessory_->SetParent(player.object_.get());
                }
            }
        }

        float col[4] = { player.color_.x, player.color_.y, player.color_.z, player.color_.w };
        if (ImGui::ColorEdit4("Color", col)) {
            player.color_ = { col[0], col[1], col[2], col[3] };
            if (player.object_) {
                player.object_->SetColor(player.color_);
            }
        }

        if (ImGui::Checkbox("Reflection", &player.reflection_)) {
            if (player.object_) {
                player.object_->SetEnvironmentCoefficient(player.reflection_ ? 1.0f : 0.0f);
            }
        }

        ImGui::Separator();
        float posOffset[3] = { player.modelPosOffset_.x, player.modelPosOffset_.y, player.modelPosOffset_.z };
        if (ImGui::DragFloat3("Position Offset", posOffset, 0.1f)) {
            player.modelPosOffset_ = { posOffset[0], posOffset[1], posOffset[2] };
        }
        float rotOffset[3] = { player.modelRotOffset_.x, player.modelRotOffset_.y, player.modelRotOffset_.z };
        if (ImGui::DragFloat3("Rotation Offset", rotOffset, 0.05f)) {
            player.modelRotOffset_ = { rotOffset[0], rotOffset[1], rotOffset[2] };
        }
        if (ImGui::DragFloat3("Player Scale", &player.playerScale_.x, 0.01f)) {
            if (player.object_) player.object_->SetScale(player.playerScale_);
        }
        if (ImGui::DragFloat3("Collider Size", &player.colliderSize_.x, 0.1f)) {
            if (player.colliderObject_) player.colliderObject_->SetScale(player.colliderSize_);
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    if (ImGui::Button("設定をJSONに保存 (Save Settings)", ImVec2(200, 32))) {
        Save(player, "resources/json/player/player_settings.json");
    }
    ImGui::SameLine();
    if (ImGui::Button("JSONから再読込 (Reload Settings)", ImVec2(200, 32))) {
        Load(player, "resources/json/player/player_settings.json");
    }
#else
    (void)player;
#endif
}

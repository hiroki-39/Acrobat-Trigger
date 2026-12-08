#pragma once
#include <string>

class Player;

/// <summary>
/// プレイヤーの設定JSON入出力およびImGuiデバッグエディタ描画を担当するクラス
/// Player本体から設定シリアライズ・デバッグUIの責務を分離する
/// </summary>
class PlayerSettings {
public:
    /// <summary>
    /// JSONファイルからプレイヤー設定を読み込む
    /// </summary>
    static void Load(Player& player, const std::string& filepath);

    /// <summary>
    /// 現在のプレイヤー設定をJSONファイルへ保存する
    /// </summary>
    static void Save(const Player& player, const std::string& filepath);

    /// <summary>
    /// ImGui上のプレイヤー調整・デバッグUIを描画する
    /// </summary>
    static void DrawImGui(Player& player);
};

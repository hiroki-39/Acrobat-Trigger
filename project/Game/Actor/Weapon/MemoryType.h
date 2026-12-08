#pragma once
#include "KHEngine/Math/Vector4.h"
#include <array>
#include <cstddef>

/// <summary>
/// メモリ（武器形態）の種類定義
/// </summary>
enum class MemoryType {
    kNone = 0,      // 基本形態（通常弾）
    kChargeShot,   // チャージショット（長押し高威力狙撃弾）
    kBomb,          // 爆弾（画面広範囲・敵弾消去）
    kSpread,        // 拡散弾（多連装スプレッドショット）
    kFunnel,        // ファンネル（自律追尾・連続射撃端末）
    kCyberBit,     // ビット（サイバー粒子マルチロックオン）
    kLaserBeam,    // レーザービーム（持続照射スイープビーム）
    kCount
};

/// <summary>
/// メモリ種類ごとのデータドリブン定義（表示名・パーツモデルキー・機体カラー・HUDカラー）
/// </summary>
struct MemoryTypeInfo {
    const char* displayName;    // HUD表示用の日本語名称
    const char* weaponModelKey; // モジュラー武器パーツ探索キー
    KHEngine::Vector4 weaponColor;        // 機体武装パーツ・ドロップアイテム標準カラー
    KHEngine::Vector4 hudColor;           // HUDテキスト表示カラー
};

/// <summary>
/// MemoryType に対応するメタデータをデータテーブルから O(1) で取得する
/// </summary>
inline const MemoryTypeInfo& GetMemoryTypeInfo(MemoryType type) {
    static constexpr std::array<MemoryTypeInfo, static_cast<size_t>(MemoryType::kCount)> kTable = {{
        // NONE
        { "通常弾",     "normal", { 1.0f,  1.0f,  1.0f,  1.0f }, { 0.4f,  0.9f,  1.0f,  1.0f } },
        // CHARGE_SHOT
        { "チャージ",   "charge", { 1.0f,  0.95f, 0.15f, 1.0f }, { 1.0f,  0.95f, 0.15f, 1.0f } },
        // BOMB
        { "ボム",       "bomb",   { 1.0f,  0.20f, 0.20f, 1.0f }, { 1.0f,  0.20f, 0.20f, 1.0f } },
        // SPREAD
        { "拡散弾",     "spread", { 0.20f, 1.0f,  0.35f, 1.0f }, { 0.20f, 1.0f,  0.35f, 1.0f } },
        // FUNNEL
        { "ファンネル", "funnel", { 0.90f, 0.20f, 1.0f,  1.0f }, { 1.0f,  0.65f, 0.12f, 1.0f } },
        // CYBER_BIT
        { "ファンネル", "funnel", { 1.0f,  0.65f, 0.12f, 1.0f }, { 1.0f,  0.65f, 0.12f, 1.0f } },
        // LASER_BEAM
        { "レーザー",   "laser",  { 0.20f, 0.60f, 1.0f,  1.0f }, { 0.20f, 0.60f, 1.0f,  1.0f } },
    }};

    const size_t idx = static_cast<size_t>(type);
    return (idx < kTable.size()) ? kTable[idx] : kTable[0];
}

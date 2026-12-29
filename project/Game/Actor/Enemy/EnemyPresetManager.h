#pragma once
#include "KHEngine/Math/Vector3.h"
#include "KHEngine/Math/Vector4.h"
#include "KHEngine/Scene/LevelLoader.h"
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

/**
 * @brief 敵プリセットデータ（ゲーム側でオーサリングする敵設定）
 */
struct EnemyPresetData
{
	std::string typeName = "RUSHER";             // プリセット識別子（Blender側 enemyType と紐付け）
	std::string displayName = "突撃型エネミー";   // エディタ表示名
	std::string modelName = "suzanne.obj";       // 使用する3Dモデル（resources/3dModels/<name>/）
	KHEngine::Vector3 scale = { 1.0f, 1.0f, 1.0f };       // スケール
	KHEngine::Vector3 modelPosOffset = { 0.0f, 0.0f, 0.0f }; // モデル配置位置オフセット（接地・ピボット調整用）
	KHEngine::Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f }; // カラー乗数
	int hp = 2;                                 // 耐久値
	float moveSpeed = 1.0f;                     // 移動速度
	float moveAmplitude = 10.0f;                // 移動幅・振幅（左右・上下往復の移動範囲）
	float shootInterval = 180.0f;               // 射撃間隔（フレーム数、0で射撃なし）
	std::string behavior = "STRAIGHT";          // 行動パターン (PATROL_H, PATROL_V, HOVER_SHOOT, SIN_WAVE, STRAIGHT, TURRET, TRAIN_LOCO, etc.)
	bool isHomingBullet = false;                // 発射する弾がホーミング弾かどうか
	float bulletSpeed = 2.0f;                   // 弾速

	// 当たり判定（コライダー）設定 - ゲーム側で視覚的に設定
	std::string colliderType = "SPHERE";        // "SPHERE" または "BOX"
	KHEngine::Vector3 colliderCenter = { 0.0f, 0.0f, 0.0f }; // 中心オフセット
	float colliderRadius = 2.0f;                // 球コライダー半径
	KHEngine::Vector3 colliderSize = { 2.0f, 2.0f, 2.0f }; // 直方体コライダーサイズ

	// 陣形（Formation）設定
	std::string formationType = "NONE";         // "NONE", "LINE_H", "LINE_V", "V_SHAPE", "BOX", "CIRCLE"
	int formationCount = 1;                     // 編隊の機体数
	float formationSpacing = 12.0f;             // 機体間隔
	bool isLeader = false;                      // 単体・固定砲台等をリーダー機（メモリ確定ドロップ対象）にするか
};

/**
 * @brief 敵プリセットマネージャー
 */
class EnemyPresetManager
{
public:
	/// <summary>
	/// シングルトンインスタンスを取得する。
	/// </summary>
	/// <returns>取得したシングルトンインスタンス。</returns>
	static EnemyPresetManager* GetInstance();

	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	void Initialize();

	/// <summary>
	/// Presetsの読み込みを行う。
	/// </summary>
	/// <param name="filePath">ファイルパス</param>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool LoadPresets(const std::string& filePath = "resources/json/enemy/enemy_presets.json");

	/// <summary>
	/// Presetsの保存を行う。
	/// </summary>
	/// <param name="filePath">ファイルパス</param>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool SavePresets(const std::string& filePath = "resources/json/enemy/enemy_presets.json");

	/// <summary>
	/// プリセットを取得する。
	/// </summary>
	/// <param name="typeName">type名前</param>
	/// <returns>取得したプリセット。</returns>
	const EnemyPresetData* GetPreset(const std::string& typeName) const;

	/// <summary>
	/// プリセットを取得する。
	/// </summary>
	/// <param name="typeName">type名前</param>
	/// <returns>取得したプリセット。</returns>
	EnemyPresetData* GetPreset(const std::string& typeName);

	/// <summary>
	/// プリセットを設定する。
	/// </summary>
	/// <param name="typeName">type名前</param>
	/// <param name="data">data</param>
	void SetPreset(const std::string& typeName, const EnemyPresetData& data);

	/// <summary>
	/// プリセットの削除を行う。
	/// </summary>
	/// <param name="typeName">type名前</param>
	void DeletePreset(const std::string& typeName);

	/// <summary>
	/// プリセットNamesを取得する。
	/// </summary>
	/// <returns>取得したプリセットNames。</returns>
	const std::vector<std::string>& GetPresetNames() const { return presetNames_; }
	// ヘルパー：日本語別名や旧名称を正規キーに解決
	std::string ResolveTypeAlias(const std::string& typeName) const;

	// ヘルパー：陣形の各機体のローカルオフセット座標を計算
	static std::vector<KHEngine::Vector3> CalculateFormationOffsets(const std::string& formationType, int count, float spacing);

private:
	/// <summary>
	/// EnemyPresetManagerのコンストラクタ。
	/// </summary>
	EnemyPresetManager() = default;

	/// <summary>
	/// EnemyPresetManagerのデストラクタ。
	/// </summary>
	~EnemyPresetManager() = default;

	/// <summary>
	/// EnemyPresetManagerのコンストラクタ。
	/// </summary>
	EnemyPresetManager(const EnemyPresetManager&) = delete;
	EnemyPresetManager& operator=(const EnemyPresetManager&) = delete;

	/// <summary>
	/// デフォルトPresetsの生成を行う。
	/// </summary>
	void CreateDefaultPresets();

	/// <summary>
	/// 名前リストの再構築を行う。
	/// </summary>
	void RebuildNameList();

private:
	std::unordered_map<std::string, EnemyPresetData> presets_;
	std::vector<std::string> presetNames_;
};

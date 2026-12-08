#pragma once
#include <string>
#include <vector>
#include <memory>
#include "KHEngine/Math/Vector3.h"

namespace KHEngine {


/// <summary>
/// レベルデータ内のコライダー形状・位置情報を保持する構造体。
/// </summary>
struct LevelCollider {
    std::string type;
    Vector3 center;
    Vector3 size;
    float radius = 1.0f;
};

/// <summary>
/// レベルデータ内のスプライン制御点情報を保持する構造体。
/// </summary>
struct LevelCurvePoint {
    Vector3 position;
    Vector3 handle_left;
    Vector3 handle_right;
    float tilt;
    float speed = 20.0f;
    std::string event = "none";
};

/// <summary>
/// レベルデータ内の配置オブジェクト1件分の情報を保持する構造体。
/// </summary>
struct LevelObjectData {
    std::string type;
    std::string name;
    Vector3 translation;
    Vector3 rotation;
    Vector3 scale;
    std::string fileName;
    float spawnProgress = 0.0f;
    std::string texturePath;
    bool isDestructible = true;
    
    // コライダー情報
    bool hasCollider = false;
    LevelCollider collider;
    
    // 子オブジェクト
    std::vector<LevelObjectData> children;
    
    // カーブ（レール）の制御点
    std::vector<LevelCurvePoint> curvePoints;
    bool showPlayerRange = true; // プレイヤーのメインレールとして扱うか（falseなら敵レール等）
    
    // 敵プロパティ
    bool isEnemy = false;
    std::string enemyType = "RUSHER";
    std::string enemyTargetName = "";
    Vector3 enemyTargetPos;
    bool hasHeightLimit = false;
    float enemyMaxY = 1000.0f;
    float enemyMinY = -1000.0f;
    int enemyFormationId = -1;

    // スポナー設定
    int spawnCount = 1;
    int spawnInterval = 30;
    std::string formationType = "NONE";
    float formationSpacing = 10.0f;

    // 敵拡張プロパティ
    std::string enemyBehavior = "STRAIGHT";
    float enemySpeed = 1.0f;
    int enemyShootInterval = 180;
    float enemySpawnDist = 800.0f;
};

/// <summary>
/// JSONから読み込んだステージ全体の配置・レール情報を格納する構造体。
/// </summary>
struct LevelData {
    std::vector<LevelObjectData> objects;
};

/// <summary>
/// Blender出力のステージレベルJSONを読み込みLevelDataを構築するクラス。
/// </summary>
class LevelLoader {
public:
    /// <summary>
    /// 指定されたJSONファイルからレベルデータを読み込む
    /// </summary>
    /// <param name="filePath">JSONファイルのパス (例: "resources/json/maps/template/template.json")</param>
    /// <returns>読み込んだレベルデータ（失敗時はnullptr）</returns>
    static std::unique_ptr<LevelData> Load(const std::string& filePath);

private:
    /// <summary>
    /// 再帰的にJSONオブジェクトをパースする（実装はcppファイル内で行う）
    /// </summary>
    static void ParseObject(const void* jsonNode, LevelObjectData& objectData);
};

} // namespace KHEngine

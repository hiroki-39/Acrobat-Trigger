#pragma once
#include "Game/Actor/Enemy/Enemy.h"
#include <memory>
#include <string>

/// <summary>
/// 行動パターン識別子（"PATROL_H", "SF_REAR_OVERTAKE" 等）に対応する IEnemyBehavior を生成するファクトリ
/// 既存7種に加え、スターフォックス流カメラローカル曲線飛行4種を提供する
/// </summary>
std::unique_ptr<IEnemyBehavior> CreateEnemyBehavior(const std::string& behavior);

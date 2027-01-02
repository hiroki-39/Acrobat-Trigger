#pragma once
#include "KHEngine/Graphics/3d/Object/Object3d.h"
#include "KHEngine/Input/Input.h"
#include "Game/Actor/Bullet/PlayerBullet.h"
#include "Game/Actor/Bullet/PlayerMissile.h"
#include "Game/Actor/Weapon/WeaponManager.h"
#include "Game/System/WeaponPurgeVfx.h"
#include <memory>
#include <list>
#include <vector>
#include <array>

class Enemy;
class ArmoredTrainBoss;
namespace KHEngine { class ParticleEmitter; }

class Player
{
	friend class PlayerSettings;
	friend class PlayerVisualController;
	friend class PlayerModularParts;
	friend class PlayerTerrainResponder;
public:
	enum class WeaponType
	{
		kNormal,
		kMissile
	};

	/// <summary>
	/// 自機の部位識別子（部位別OBB判定・翼破損・将来の武器パーツ換装で共通利用）
	/// </summary>
	enum class PlayerPart
	{
		kBody = 0,
		kLeftWing,
		kRightWing
	};

	/// <summary>
	/// 翼の破損状態（2段階：正常 → 1回ヒットで損傷警告 → 2回ヒットで破損）
	/// </summary>
	enum class WingState
	{
		kIntact = 0,
		kDamaged,
		kBroken
	};

	/// <summary>
	/// 部位別のワールド空間OBB情報
	/// </summary>
	struct PartOBB
	{
		PlayerPart part = PlayerPart::kBody;
		KHEngine::OBB obb{};
	};

	/// <summary>
	/// 翼破損時の間欠サイバー・ショート放電パラメータ（ImGui＆JSON保存対応）
	/// </summary>
	struct WingBreakVfxParams
	{
		float shortIntervalMin = 0.65f;  // 次のショートまでの最小休止時間 (秒)
		float shortIntervalMax = 1.85f;  // 次のショートまでの最大休止時間 (秒)
		float doubleShortChance = 0.45f; // 「バチバチッ」と連発ショートする確率 (0.0〜1.0)
		int sparkCount = 6;              // 1回のショートで走る放電アークの本数
		float sparkLength = 0.90f;       // 放電アークの長さ倍率
		float sparkLife = 0.11f;         // 放電アークが一瞬閃く寿命 (秒)
		int emitCount = 5;               // 1回のショートで弾ける極小デジタル火花片の数
		float scaleMin = 0.05f;          // 火花片の最小サイズ
		float scaleMax = 0.11f;          // 火花片の最大サイズ
		float lifeMin = 0.09f;           // 火花片の最小寿命 (秒)
		float lifeMax = 0.20f;           // 火花片の最大寿命 (秒)
		float backSpeed = 1.2f;          // 後方流れ速度
		float spreadSpeed = 3.0f;        // 弾ける拡散速度
		float drag = 4.2f;               // 急減速（断面付近でパチッと消える）
		float playerFollowRate = 0.96f;  // 自機移動への追従率 (0.0〜1.0)
		float spawnOffsetX = 0.25f;      // 翼根元→断面方向の発生基準オフセット
		float spawnAreaWidth = 0.70f;    // 断面周辺の発生幅
		float spawnAreaDepth = 0.90f;    // 断面周辺の発生奥行
		float spawnAreaHeight = 0.30f;   // 断面周辺の発生高さ
	};

	/// <summary>
	/// 翼の損傷・破損に伴う三角プリズムVFX発生リクエスト
	/// </summary>
	struct WingVfxEvent
	{
		KHEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 rightAxis = { 1.0f, 0.0f, 0.0f };
		KHEngine::Vector3 forwardAxis = { 0.0f, 0.0f, 1.0f };
		float wingSign = 1.0f;     // -1.0f: 左翼, +1.0f: 右翼
		bool isBroken = false;     // true: 翼破損バースト / false: 損傷ヒット
		bool isContinuous = false; // true: 欠損部の継続的な濃密プリズム放出
		WingBreakVfxParams params{};
	};

	/// <summary>
	/// メモリー取得時の武装換装（白熱→パーティクル包み込み移動→モデル切替）VFXイベント
	/// </summary>
	struct WeaponTransformVfxEvent
	{
		KHEngine::Vector3 bodyWeaponPos = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 leftTipPos = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 rightTipPos = { 0.0f, 0.0f, 0.0f };
		KHEngine::Vector3 rightAxis = { 1.0f, 0.0f, 0.0f };
		KHEngine::Vector3 upAxis = { 0.0f, 1.0f, 0.0f };
		KHEngine::Vector3 forwardAxis = { 0.0f, 0.0f, 1.0f };
		KHEngine::Vector4 targetColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		float progress = 0.0f;
		bool isSwitchBurst = false; // true: モデル差し替え瞬間の収束バースト
		bool isRevert = false;      // true: 変身解除（手前→奥の逆スキャン）
		bool isDepleted = false;    // true: 弾切れによる解除（ショート火花混在）
	};




	/// <summary>
	/// 初期化処理を行う。
	/// </summary>
	/// <param name="object3dCommon">Object3dCommonインスタンス</param>
	/// <param name="skyboxTexIndex">skyboxTexインデックス</param>
	void Initialize(KHEngine::Object3dCommon* object3dCommon, uint32_t skyboxTexIndex);

	/// <summary>
	/// 設定の読み込みを行う。
	/// </summary>
	/// <param name="filepath">filepath</param>
	void LoadSettings(const std::string& filepath);

	/// <summary>
	/// 設定の保存を行う。
	/// </summary>
	/// <param name="filepath">filepath</param>
	void SaveSettings(const std::string& filepath);

	/// <summary>
	/// UI要素の描画処理を行う。
	/// </summary>
	void DrawUI();

	/// <summary>
	/// ImGuiContentの描画を行う。
	/// </summary>
	void DrawImGuiContent();

	/// <summary>
	/// Godモードかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsGodMode() const { return isGodMode_; }

	/// <summary>
	/// 有効状態ボムExplosionを保持しているかを判定する。
	/// </summary>
	/// <param name="outPos">out位置</param>
	/// <param name="outRadius">out半径</param>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool HasActiveBombExplosion(KHEngine::Vector3* outPos = nullptr, float* outRadius = nullptr) const
	{
		return weaponManager_.HasActiveBombExplosion(outPos, outRadius);
	}

	/// <summary>
	/// Godモードを設定する。
	/// </summary>
	/// <param name="god">god</param>
	void SetGodMode(bool god) { isGodMode_ = god; }




	/// <summary>
	/// Rollingかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsRolling() const { return isRolling_; }

	/// <summary>
	/// ロールタイマーを取得する。
	/// </summary>
	/// <returns>取得したロールタイマー。</returns>
	float GetRollTimer() const { return rollTimer_; }

	/// <summary>
	/// ロール最大時間を取得する。
	/// </summary>
	/// <returns>取得したロール最大時間。</returns>
	float GetRollMaxTime() const { return rollMaxTime_; }

	/// <summary>
	/// Tilting90かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsTilting90() const { return isTiltingLeft_ || isTiltingRight_; }

	/// <summary>
	/// カットシーン演出用オーバーライド設定
	/// </summary>
	void SetCutsceneOverride(bool active, const KHEngine::Vector3& localPos = { 0.0f, 0.0f, 0.0f }, const KHEngine::Vector3& localRot = { 0.0f, 0.0f, 0.0f })
	{
		isCutsceneActive_ = active;
		isCutsceneUseQuat_ = false;
		cutscenePos_ = localPos;
		cutsceneRot_ = localRot;
		if (active)
		{
			logicalPosition_ = localPos;
			baseRotation_ = localRot;
			invincibilityTimer_ = 0.0f;
		}
		else
		{
			// カットシーン終了・スキップ時：位置・基本姿勢・動的姿勢変数を水平巡航状態へリセット
			logicalPosition_ = { 0.0f, 0.0f, 0.0f };
			baseRotation_ = { 0.0f, 0.0f, 0.0f };
			cutsceneQuat_ = KHEngine::Quaternion::Identity();
			currentPitch_ = 0.0f;
			currentYaw_ = 0.0f;
			currentBank_ = 0.0f;
			velocity_ = { 0.0f, 0.0f };
			reticlePosition_ = { 0.0f, 0.0f, dynamicReticleDistance_ };
			Update3DObjectOnly();
		}
	}

	/// <summary>
	/// クォータニオンによるカットシーン演出用オーバーライド設定
	/// </summary>
	void SetCutsceneOverrideQuaternion(bool active, const KHEngine::Vector3& localPos, const KHEngine::Quaternion& localRotQuat)
	{
		isCutsceneActive_ = active;
		isCutsceneUseQuat_ = active;
		cutscenePos_ = localPos;
		cutsceneQuat_ = localRotQuat.Normalized();
		if (active)
		{
			logicalPosition_ = localPos;
			invincibilityTimer_ = 0.0f;
		}
		else
		{
			logicalPosition_ = { 0.0f, 0.0f, 0.0f };
			baseRotation_ = { 0.0f, 0.0f, 0.0f };
			cutsceneQuat_ = KHEngine::Quaternion::Identity();
			currentPitch_ = 0.0f;
			currentYaw_ = 0.0f;
			currentBank_ = 0.0f;
			velocity_ = { 0.0f, 0.0f };
			reticlePosition_ = { 0.0f, 0.0f, dynamicReticleDistance_ };
			Update3DObjectOnly();
		}
	}

	/// <summary>
	/// カットシーン有効状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsCutsceneActive() const { return isCutsceneActive_; }

	/// <summary>
	/// カットシーンUsingQuaternionかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsCutsceneUsingQuaternion() const { return isCutsceneUseQuat_; }

	/// <summary>
	/// カットシーンQuaternionを取得する。
	/// </summary>
	/// <returns>取得したカットシーンQuaternion。</returns>
	const KHEngine::Quaternion& GetCutsceneQuaternion() const { return cutsceneQuat_; }

	/// <summary>
	/// デモプレイ用の自動操縦入力オーバーライド設定
	/// </summary>
	void SetDemoInputOverride(bool active, float moveX = 0.0f, float moveY = 0.0f, bool triggerRoll = false, float rollDir = 1.0f)
	{
		isDemoInputActive_ = active;
		demoInputX_ = moveX;
		demoInputY_ = moveY;
		if (active && triggerRoll)
		{
			demoRollTrigger_ = true;
			demoRollDir_ = (rollDir >= 0.0f) ? 1.0f : -1.0f;
		}
		else if (!active)
		{
			demoRollTrigger_ = false;
		}
	}

	/// <summary>
	/// Postureのリセットを行う。
	/// </summary>
	void ResetPosture()
	{
		baseRotation_ = { 0.0f, 0.0f, 0.0f };
		currentPitch_ = 0.0f;
		currentYaw_ = 0.0f;
		currentBank_ = 0.0f;
		currentLocalTurnPitch_ = 0.0f;
		finalBank_ = 0.0f;
		currentQuat_ = KHEngine::Quaternion::Identity();
		velocity_ = { 0.0f, 0.0f };
		leftShoulderDoubleTapTimer_ = 0.0f;
		rightShoulderDoubleTapTimer_ = 0.0f;
		isTiltingLeft_ = false;
		isTiltingRight_ = false;
		reticlePosition_ = { logicalPosition_.x, logicalPosition_.y, logicalPosition_.z + dynamicReticleDistance_ };
		Update3DObjectOnly();
	}

	/// <summary>
	/// 毎フレームの更新処理を行う。
	/// </summary>
	/// <param name="bullets">bullets</param>
	/// <param name="missiles">missiles</param>
	/// <param name="enemies">enemies</param>
	/// <param name="parentCamera">parentカメラ</param>
	/// <param name="gameSpeed">game速度</param>
	/// <param name="boss">ボスインスタンス</param>
	void Update(std::list<std::unique_ptr<PlayerBullet>>& bullets, std::list<std::unique_ptr<PlayerMissile>>& missiles, const std::list<std::unique_ptr<Enemy>>& enemies, KHEngine::Object3d* parentCamera = nullptr, float gameSpeed = 1.0f, ArmoredTrainBoss* boss = nullptr);

	/// <summary>
	/// 描画処理を行う。
	/// </summary>
	void Draw();

	/// <summary>
	/// Colliderの描画を行う。
	/// </summary>
	void DrawCollider();

	/// <summary>
	/// Colliderオブジェクトを取得する。
	/// </summary>
	/// <returns>取得したColliderオブジェクト。</returns>
	KHEngine::Object3d* GetColliderObject() const { return colliderObject_.get(); }

	/// <summary>
	/// 3DオブジェクトOnlyの更新を行う。
	/// </summary>
	void Update3DObjectOnly()
	{
		if (isCutsceneActive_)
		{
			logicalPosition_ = cutscenePos_;
			baseRotation_ = cutsceneRot_;
		}
		if (object_)
		{
			object_->SetScale(playerScale_);
			if (isCutsceneUseQuat_)
			{
				KHEngine::Quaternion finalQuat = KHEngine::Quaternion::Multiply(cutsceneQuat_, KHEngine::Quaternion::FromEuler(modelRotOffset_));
				object_->SetRotationQuaternion(finalQuat);
			}
			else
			{
				KHEngine::Quaternion finalQuat = KHEngine::Quaternion::FromEuler(KHEngine::Vector3(
					baseRotation_.x + modelRotOffset_.x,
					baseRotation_.y + modelRotOffset_.y,
					baseRotation_.z + modelRotOffset_.z
				));
				object_->SetRotationQuaternion(finalQuat);
			}
			object_->SetTranslate(KHEngine::Vector3(
				logicalPosition_.x + modelPosOffset_.x,
				logicalPosition_.y + modelPosOffset_.y,
				logicalPosition_.z + modelPosOffset_.z
			));
			object_->Update();

			if (colliderObject_)
			{
				colliderObject_->SetTranslate(object_->GetTranslate());
				colliderObject_->SetRotationQuaternion(object_->GetRotationQuaternion());
				colliderObject_->Update();
			}
			UpdateModularWingObjectsAndColliders(0.0f);
			for (int i = 0; i < 4; ++i)
			{
				if (mountedMissiles_[i]) mountedMissiles_[i]->Update();
				if (lockOnReticles_[i]) lockOnReticles_[i]->Update();
			}
		}
		if (accessory_) accessory_->Update();
		if (reticle_) reticle_->Update();
		if (frontReticle_) frontReticle_->Update();
		UpdateGroundMarker();
		UpdateVerniers(1.0f);
	}


	/// <summary>
	/// Translateを取得する。
	/// </summary>
	/// <returns>取得したTranslate。</returns>
	const KHEngine::Vector3& GetTranslate() const { return logicalPosition_; }

	/// <summary>
	/// PreviousTranslateを取得する。
	/// </summary>
	/// <returns>取得したPreviousTranslate。</returns>
	const KHEngine::Vector3& GetPreviousTranslate() const { return prevLogicalPosition_; }

	/// <summary>
	/// Colliderサイズを取得する。
	/// </summary>
	/// <returns>取得したColliderサイズ。</returns>
	const KHEngine::Vector3& GetColliderSize() const { return colliderSize_; }

	/// <summary>
	/// Translateを設定する。
	/// </summary>
	/// <param name="translate">translate</param>
	void SetTranslate(const KHEngine::Vector3& translate) { logicalPosition_ = translate; }

	/// <summary>
	/// 回転を設定する。
	/// </summary>
	/// <param name="rotation">回転角</param>
	void SetRotation(const KHEngine::Vector3& rotation) { baseRotation_ = rotation; }

	/// <summary>
	/// オブジェクト3dを取得する。
	/// </summary>
	/// <returns>取得したオブジェクト3d。</returns>
	KHEngine::Object3d* GetObject3d() const { return object_.get(); }

	/// <summary>
	/// レティクルを取得する。
	/// </summary>
	/// <returns>取得したレティクル。</returns>
	KHEngine::Object3d* GetReticle() const { return reticle_.get(); }

	/// <summary>
	/// 前方レティクルを取得する。
	/// </summary>
	/// <returns>取得した前方レティクル。</returns>
	KHEngine::Object3d* GetFrontReticle() const { return frontReticle_.get(); }

	/// <summary>
	/// GroundMarkerオブジェクトを取得する。
	/// </summary>
	/// <returns>取得したGroundMarkerオブジェクト。</returns>
	KHEngine::Object3d* GetGroundMarkerObject() const { return groundMarkerObject_.get(); }

	/// <summary>
	/// バーニア左を取得する。
	/// </summary>
	/// <returns>取得したバーニア左。</returns>
	KHEngine::Object3d* GetVernierLeft() const { return vernierLeft_.get(); }

	/// <summary>
	/// バーニア右を取得する。
	/// </summary>
	/// <returns>取得したバーニア右。</returns>
	KHEngine::Object3d* GetVernierRight() const { return vernierRight_.get(); }


	/// <summary>
	/// レティクル色を設定する。
	/// </summary>
	/// <param name="color">色（RGBA）</param>
	void SetReticleColor(const KHEngine::Vector4& color);

	/// <summary>
	/// レティクル色を取得する。
	/// </summary>
	/// <returns>取得したレティクル色。</returns>
	const KHEngine::Vector4& GetReticleColor() const { return reticleColor_; }

	/// <summary>
	/// レティクルワールド位置を取得する。
	/// </summary>
	/// <returns>取得したレティクルワールド位置。</returns>
	KHEngine::Vector3 GetReticleWorldPosition() const;

	/// <summary>
	/// 前方レティクルワールド位置を取得する。
	/// </summary>
	/// <returns>取得した前方レティクルワールド位置。</returns>
	KHEngine::Vector3 GetFrontReticleWorldPosition() const;

	/// <summary>
	/// ターゲットInレティクルかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsTargetInReticle() const { return isTargetInReticle_; }

	/// <summary>
	/// レティクルHoverターゲット位置を取得する。
	/// </summary>
	/// <returns>取得したレティクルHoverターゲット位置。</returns>
	const KHEngine::Vector3& GetReticleHoverTargetPos() const { return reticleHoverTargetPos_; }

	/// <summary>
	/// レティクルHover敵を取得する。
	/// </summary>
	/// <returns>取得したレティクルHover敵。</returns>
	Enemy* GetReticleHoverEnemy() const { return reticleHoverEnemy_; }

	/// <summary>
	/// DoubleShotかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDoubleShot() const { return isDoubleShot_; }

	/// <summary>
	/// 弾速度を取得する。
	/// </summary>
	/// <returns>取得した弾速度。</returns>
	float GetBulletSpeed() const { return bulletSpeed_; }

	/// <summary>
	/// 武器Managerを取得する。
	/// </summary>
	/// <returns>取得した武器Manager。</returns>
	WeaponManager* GetWeaponManager() { return &weaponManager_; }

	/// <summary>
	/// 武器Managerを取得する。
	/// </summary>
	/// <returns>取得した武器Manager。</returns>
	const WeaponManager* GetWeaponManager() const { return &weaponManager_; }

	/// <summary>
	/// メモリの装備を行う。
	/// </summary>
	/// <param name="type">type</param>
	void EquipMemory(MemoryType type);

	/// <summary>
	/// メモリのパージを行う。
	/// </summary>
	void PurgeMemory();

	/// <summary>
	/// Equippedメモリ種別を取得する。
	/// </summary>
	/// <returns>取得したEquippedメモリ種別。</returns>
	MemoryType GetEquippedMemoryType() const { return weaponManager_.GetCurrentType(); }

	/// <summary>
	/// Pendingメモリ種別を取得する。
	/// </summary>
	/// <returns>取得したPendingメモリ種別。</returns>
	MemoryType GetPendingMemoryType() const { return pendingMemoryType_; }

	/// <summary>
	/// Pendingメモリを保持しているかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool HasPendingMemory() const { return pendingMemoryType_ != MemoryType::kNone; }

	/// <summary>
	/// 武器Ammoを取得する。
	/// </summary>
	/// <returns>取得した武器Ammo。</returns>
	int GetWeaponAmmo() const { return weaponManager_.GetAmmo(); }

	/// <summary>
	/// 武器最大Ammoを取得する。
	/// </summary>
	/// <returns>取得した武器最大Ammo。</returns>
	int GetWeaponMaxAmmo() const { return weaponManager_.GetMaxAmmo(); }

	/// <summary>
	/// ロックイベント処理Targetsを取得する。
	/// </summary>
	/// <returns>取得したロックイベント処理Targets。</returns>
	std::vector<LockOnTargetHUD> GetLockOnTargets() const { return weaponManager_.GetLockOnTargets(); }

	/// <summary>
	/// ロックイベント処理かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsLockOn() const { return isLockOn_; }

	/// <summary>
	/// ロックイベント処理ターゲット位置を取得する。
	/// </summary>
	/// <returns>取得したロックイベント処理ターゲット位置。</returns>
	const KHEngine::Vector3& GetLockOnTargetPos() const { return lockOnTargetPos_; }

	/// <summary>
	/// ロックイベント処理ターゲット敵を取得する。
	/// </summary>
	/// <returns>取得したロックイベント処理ターゲット敵。</returns>
	Enemy* GetLockOnTargetEnemy() const { return lockOnTargetEnemy_; }

	/// <summary>
	/// ロックイベント処理を設定する。
	/// </summary>
	/// <param name="isLockOn">isロックイベント処理</param>
	/// <param name="targetPos">target位置</param>
	/// <param name="targetEnemy">target敵</param>
	void SetLockOn(bool isLockOn, const KHEngine::Vector3& targetPos = { 0, 0, 0 }, Enemy* targetEnemy = nullptr)
	{
		isLockOn_ = isLockOn;
		lockOnTargetPos_ = targetPos;
		lockOnTargetEnemy_ = targetEnemy;
	}

	// ロックオン弾（ミサイル）パラメータアクセサ
	float GetLockOnCompleteTime() const { return lockOnCompleteTime_; }

	/// <summary>
	/// ロックイベント処理完了時間を設定する。
	/// </summary>
	/// <param name="time">時間（秒）</param>
	void SetLockOnCompleteTime(float time) { lockOnCompleteTime_ = time; }

	/// <summary>
	/// ロックイベント処理Intervalを取得する。
	/// </summary>
	/// <returns>取得したロックイベント処理Interval。</returns>
	float GetLockOnInterval() const { return lockOnInterval_; }

	/// <summary>
	/// ロックイベント処理Intervalを設定する。
	/// </summary>
	/// <param name="interval">interval</param>
	void SetLockOnInterval(float interval) { lockOnInterval_ = interval; }

	/// <summary>
	/// ミサイルReload時間を取得する。
	/// </summary>
	/// <returns>取得したミサイルReload時間。</returns>
	float GetMissileReloadTime() const { return missileReloadTime_; }

	/// <summary>
	/// ミサイルReload時間を設定する。
	/// </summary>
	/// <param name="time">時間（秒）</param>
	void SetMissileReloadTime(float time) { missileReloadTime_ = time; }

	/// <summary>
	/// ロックイベント処理最大距離計算を取得する。
	/// </summary>
	/// <returns>取得したロックイベント処理最大距離計算。</returns>
	float GetLockOnMaxDistance() const { return lockOnMaxDistance_; }

	/// <summary>
	/// ロックイベント処理最大距離計算を設定する。
	/// </summary>
	/// <param name="dist">dist</param>
	void SetLockOnMaxDistance(float dist) { lockOnMaxDistance_ = dist; }

	/// <summary>
	/// 色を設定する。
	/// </summary>
	/// <param name="color">色（RGBA）</param>
	void SetColor(const KHEngine::Vector4& color);

	/// <summary>
	/// 選択Lightingsを設定する。
	/// </summary>
	/// <param name="mode">mode</param>
	void SetSelectLightings(int32_t mode);

	/// <summary>
	/// Boostingかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsBoosting() const { return isBoosting_ || isCutsceneBoosting_; }

	/// <summary>
	/// カットシーンBoostingを設定する。
	/// </summary>
	/// <param name="boosting">boosting</param>
	void SetCutsceneBoosting(bool boosting) { isCutsceneBoosting_ = boosting; }

	/// <summary>
	/// カットシーンBoostingかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsCutsceneBoosting() const { return isCutsceneBoosting_; }

	/// <summary>
	/// ブーストEnergyを取得する。
	/// </summary>
	/// <returns>取得したブーストEnergy。</returns>
	float GetBoostEnergy() const { return boostEnergy_; }

	/// <summary>
	/// 最大ブーストEnergyを取得する。
	/// </summary>
	/// <returns>取得した最大ブーストEnergy。</returns>
	float GetMaxBoostEnergy() const { return maxBoostEnergy_; }

	/// <summary>
	/// ブースト割合を取得する。
	/// </summary>
	/// <param name="maxBoostEnergy_">maxブーストEnergy</param>
	/// <returns>取得したブースト割合。</returns>
	float GetBoostRatio() const { return maxBoostEnergy_ > 0.0f ? (boostEnergy_ / maxBoostEnergy_) : 0.0f; }

	/// <summary>
	/// ブーストOverheatedかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsBoostOverheated() const { return isBoostOverheated_; }

	/// <summary>
	/// ブーストEnergyを設定する。
	/// </summary>
	/// <param name="boostEnergy_">boostEnergy</param>
	void SetBoostEnergy(float energy) { boostEnergy_ = std::clamp(energy, 0.0f, maxBoostEnergy_); }

	/// <summary>
	/// ブーストのリセットを行う。
	/// </summary>
	void ResetBoost() { boostEnergy_ = maxBoostEnergy_; isBoostOverheated_ = false; }


	/// <summary>
	/// Consume回避発動処理を行う。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool ConsumeDodgeTrigger()
	{
		if (isDodgeTriggered_)
		{
			isDodgeTriggered_ = false;
			return true;
		}
		return false;
	}

	/// <summary>
	/// 衝突発生時のコールバック処理を行う。
	/// </summary>
	/// <param name="hitPos">hit位置</param>
	void OnCollision(const KHEngine::Vector3* hitPos = nullptr);

	/// <summary>
	/// 地形衝突発生時のコールバック処理を行う。
	/// </summary>
	/// <param name="worldNormal">worldNormal</param>
	/// <param name="penetrationDepth">penetrationDepth</param>
	/// <param name="parentCamera">parentカメラ</param>
	/// <param name="hitPoint">hitPoint</param>
	/// <param name="hitPart">hitパーツ</param>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool OnTerrainCollision(const KHEngine::Vector3& worldNormal, float penetrationDepth, KHEngine::Object3d* parentCamera = nullptr, const KHEngine::Vector3* hitPoint = nullptr, PlayerPart hitPart = PlayerPart::kBody);

	/// <summary>
	/// ワールドOBBを取得する。
	/// </summary>
	/// <returns>取得したワールドOBB。</returns>
	KHEngine::OBB GetWorldOBB() const;

	/// <summary>
	/// パーツワールドOBBを取得する。
	/// </summary>
	/// <param name="part">part</param>
	/// <returns>取得したパーツワールドOBB。</returns>
	KHEngine::OBB GetPartWorldOBB(PlayerPart part) const;

	/// <summary>
	/// 有効状態パーツOBBsを取得する。
	/// </summary>
	/// <returns>取得した有効状態パーツOBBs。</returns>
	std::vector<PartOBB> GetActivePartOBBs() const;

	/// <summary>
	/// Collider色を設定する。
	/// </summary>
	/// <param name="color">色（RGBA）</param>
	void SetColliderColor(const KHEngine::Vector4& color);

	/// <summary>
	/// 地形衝突半径を取得する。
	/// </summary>
	/// <returns>取得した地形衝突半径。</returns>
	float GetTerrainCollisionRadius() const { return terrainCollisionRadius_; }

	/// <summary>
	/// 地形衝突半径を設定する。
	/// </summary>
	/// <param name="radius">半径</param>
	void SetTerrainCollisionRadius(float radius) { terrainCollisionRadius_ = radius; }

	/// <summary>
	/// Heal処理を行う。
	/// </summary>
	void Heal(int amount) { hp_ += amount; if (hp_ > maxHp_) hp_ = maxHp_; RepairWings(); }

	// -------------------------------------------------------------
	// モジュラーパーツ構造（将来の武器換装＆翼破損ギミック共通基盤）
	// -------------------------------------------------------------
	void SetModularPartModels(const std::string& bodyModel, const std::string& leftWingModel, const std::string& rightWingModel);

	/// <summary>
	/// 翼Modelsを設定する。
	/// </summary>
	/// <param name="leftWingModel">left翼モデル</param>
	/// <param name="rightWingModel">right翼モデル</param>
	void SetWingModels(const std::string& leftWingModel, const std::string& rightWingModel);

	/// <summary>
	/// 武器AttachmentModelsを設定する。
	/// </summary>
	/// <param name="bodyWeaponModel">body武器モデル</param>
	/// <param name="leftTipModel">leftTipモデル</param>
	/// <param name="rightTipModel">rightTipモデル</param>
	void SetWeaponAttachmentModels(const std::string& bodyWeaponModel, const std::string& leftTipModel, const std::string& rightTipModel);

	/// <summary>
	/// UsingModularパーツかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsUsingModularParts() const { return isUsingModularParts_; }

	// 翼ダメージ・破損・修復API
	bool DamageWing(PlayerPart wingPart, const KHEngine::Vector3* hitPos = nullptr);

	/// <summary>
	/// RepairWings処理を行う。
	/// </summary>
	void RepairWings();

	/// <summary>
	/// 左翼状態を取得する。
	/// </summary>
	/// <returns>取得した左翼状態。</returns>
	WingState GetLeftWingState() const { return wings_[0].state; }

	/// <summary>
	/// 右翼状態を取得する。
	/// </summary>
	/// <returns>取得した右翼状態。</returns>
	WingState GetRightWingState() const { return wings_[1].state; }

	/// <summary>
	/// 左翼HPを取得する。
	/// </summary>
	/// <returns>取得した左翼HP。</returns>
	int GetLeftWingHp() const { return wings_[0].hp; }

	/// <summary>
	/// 右翼HPを取得する。
	/// </summary>
	/// <returns>取得した右翼HP。</returns>
	int GetRightWingHp() const { return wings_[1].hp; }

	/// <summary>
	/// 左翼Brokenかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsLeftWingBroken() const { return wings_[0].state == WingState::kBroken; }

	/// <summary>
	/// 右翼Brokenかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsRightWingBroken() const { return wings_[1].state == WingState::kBroken; }

	/// <summary>
	/// Broken翼を保持しているかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool HasBrokenWing() const { return IsLeftWingBroken() || IsRightWingBroken(); }

	/// <summary>
	/// Broken翼個数を取得する。
	/// </summary>
	/// <returns>取得したBroken翼個数。</returns>
	int GetBrokenWingCount() const
	{
		int c = 0;
		if (wings_[0].state == WingState::kBroken) ++c;
		if (wings_[1].state == WingState::kBroken) ++c;
		return c;
	}

	/// <summary>
	/// Consume翼VFXEvents処理を行う。
	/// </summary>
	/// <returns>処理結果の戻り値。</returns>
	std::vector<WingVfxEvent> ConsumeWingVfxEvents()
	{
		std::vector<WingVfxEvent> events = std::move(pendingWingVfxEvents_);
		pendingWingVfxEvents_.clear();
		return events;
	}

	/// <summary>
	/// Consume武器座標変換VFXEvents処理を行う。
	/// </summary>
	/// <returns>処理結果の戻り値。</returns>
	std::vector<WeaponTransformVfxEvent> ConsumeWeaponTransformVfxEvents()
	{
		std::vector<WeaponTransformVfxEvent> events = std::move(pendingWeaponTransformEvents_);
		pendingWeaponTransformEvents_.clear();
		return events;
	}

	/// <summary>
	/// Consume武器パージVFXEvents処理を行う。
	/// </summary>
	/// <returns>処理結果の戻り値。</returns>
	std::vector<WeaponPurgeVfx::SpawnRequest> ConsumeWeaponPurgeVfxEvents()
	{
		std::vector<WeaponPurgeVfx::SpawnRequest> events = std::move(pendingWeaponPurgeEvents_);
		pendingWeaponPurgeEvents_.clear();
		return events;
	}

	/// <summary>
	/// Power上方ベクトル処理を行う。
	/// </summary>
	void PowerUp();

	/// <summary>
	/// Power上方ベクトルLevelを設定する。
	/// </summary>
	/// <param name="level">level</param>
	void SetPowerUpLevel(int level);

	/// <summary>
	/// Power上方ベクトルLevelを取得する。
	/// </summary>
	/// <returns>取得したPower上方ベクトルLevel。</returns>
	int GetPowerUpLevel() const { return powerUpLevel_; }

	/// <summary>
	/// 死亡状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsDead() const { return isDead_; }

	/// <summary>
	/// 死亡状態を設定する。
	/// </summary>
	/// <param name="dead">dead</param>
	void SetDead(bool dead) { isDead_ = dead; }

	/// <summary>
	/// HPを取得する。
	/// </summary>
	/// <returns>取得したHP。</returns>
	int GetHp() const { return hp_; }
	void SetHp(int hp) { hp_ = hp; if (hp_ <= 0) isDead_ = true; }

	/// <summary>
	/// 最大HPを取得する。
	/// </summary>
	/// <returns>取得した最大HP。</returns>
	int GetMaxHp() const { return maxHp_; }

	/// <summary>
	/// HP割合を取得する。
	/// </summary>
	/// <param name="f">f</param>
	/// <returns>取得したHP割合。</returns>
	float GetHpRatio() const { return maxHp_ > 0 ? std::clamp(static_cast<float>(hp_) / static_cast<float>(maxHp_), 0.0f, 1.0f) : 0.0f; }

	/// <summary>
	/// ダメージ処理Pulse割合を取得する。
	/// </summary>
	/// <param name="f">f</param>
	/// <returns>取得したダメージ処理Pulse割合。</returns>
	float GetDamagePulseRatio() const { return std::clamp(damageEffectTimer_ / 0.35f, 0.0f, 1.0f); }

	/// <summary>
	/// ダメージ処理フラッシュ割合を取得する。
	/// </summary>
	/// <param name="f">f</param>
	/// <returns>取得したダメージ処理フラッシュ割合。</returns>
	float GetDamageFlashRatio() const { return std::clamp(damageFlashTimer_ / 0.15f, 0.0f, 1.0f); }

	/// <summary>
	/// カメラPunchロールを取得する。
	/// </summary>
	/// <returns>取得したカメラPunchロール。</returns>
	float GetCameraPunchRoll() const { return cameraPunchAngle_; }

	/// <summary>
	/// VisualEffectsのクリアを行う。
	/// </summary>
	void ClearVisualEffects();

	/// <summary>
	/// Consumeダメージ処理VFX発動処理を行う。
	/// </summary>
	/// <param name="outHitPos">outヒット位置</param>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool ConsumeDamageVfxTrigger(KHEngine::Vector3& outHitPos)
	{
		if (hasPendingDamageVfx_)
		{
			outHitPos = pendingDamageHitPos_;
			hasPendingDamageVfx_ = false;
			return true;
		}
		return false;
	}

	/// <summary>
	/// ロックオン状態敵個数を取得する。
	/// </summary>
	/// <returns>取得したロックオン状態敵個数。</returns>
	size_t GetLockedEnemyCount() const { return multiLockedEnemies_.size(); }

	/// <summary>
	/// 最大Missilesを取得する。
	/// </summary>
	/// <returns>取得した最大Missiles。</returns>
	int GetMaxMissiles() const { return maxMissiles_; }

	/// <summary>
	/// 最大AllowedMissilesを取得する。
	/// </summary>
	/// <returns>取得した最大AllowedMissiles。</returns>
	static int GetMaxAllowedMissiles() { return kMaxMissiles; }

	/// <summary>
	/// 表示状態を設定する。
	/// </summary>
	/// <param name="visible">表示フラグ</param>
	void SetVisible(bool visible) { isVisible_ = visible; }

	/// <summary>
	/// 表示状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsVisible() const { return isVisible_; }

	/// <summary>
	/// 回転を取得する。
	/// </summary>
	/// <returns>取得した回転。</returns>
	const KHEngine::Vector3& GetRotation() const { return baseRotation_; }

	/// <summary>
	/// ワールド位置を取得する。
	/// </summary>
	/// <returns>取得したワールド位置。</returns>
	KHEngine::Vector3 GetWorldPosition() const
	{
		if (object_)
		{
			const KHEngine::Matrix4x4& wMat = object_->GetmatWorld();
			return { wMat.m[3][0], wMat.m[3][1], wMat.m[3][2] };
		}
		return logicalPosition_;
	}

	/// <summary>
	/// ワールド前方ベクトルを取得する。
	/// </summary>
	/// <returns>取得したワールド前方ベクトル。</returns>
	KHEngine::Vector3 GetWorldForward() const
	{
		if (object_)
		{
			const KHEngine::Matrix4x4& wMat = object_->GetmatWorld();
			KHEngine::Vector3 f = { wMat.m[2][0], wMat.m[2][1], wMat.m[2][2] };
			float len = f.Length();
			if (len > 0.0001f) return f / len;
		}
		return { 0.0f, 0.0f, 1.0f };
	}

	/// <summary>
	/// ワールド上方ベクトルを取得する。
	/// </summary>
	/// <returns>取得したワールド上方ベクトル。</returns>
	KHEngine::Vector3 GetWorldUp() const
	{
		if (object_)
		{
			const KHEngine::Matrix4x4& wMat = object_->GetmatWorld();
			KHEngine::Vector3 u = { wMat.m[1][0], wMat.m[1][1], wMat.m[1][2] };
			float len = u.Length();
			if (len > 0.0001f) return u / len;
		}
		return { 0.0f, 1.0f, 0.0f };
	}

	/// <summary>
	/// ワールド右を取得する。
	/// </summary>
	/// <returns>取得したワールド右。</returns>
	KHEngine::Vector3 GetWorldRight() const
	{
		if (object_)
		{
			const KHEngine::Matrix4x4& wMat = object_->GetmatWorld();
			KHEngine::Vector3 r = { wMat.m[0][0], wMat.m[0][1], wMat.m[0][2] };
			float len = r.Length();
			if (len > 0.0001f) return r / len;
		}
		return { 1.0f, 0.0f, 0.0f };
	}

	// 動的移動制限（ソフトリミット）
	void SetTargetMoveLimits(float limitX, float limitYMin, float limitYMax)
	{
		targetLimitX_ = limitX;
		targetLimitYMin_ = limitYMin;
		targetLimitYMax_ = limitYMax;
	}

	/// <summary>
	/// 移動Limitsのリセットを行う。
	/// </summary>
	void ResetMoveLimits()
	{
		targetLimitX_ = 35.0f;
		targetLimitYMin_ = -4.0f;
		targetLimitYMax_ = 20.0f;
	}

	/// <summary>
	/// LimitXを取得する。
	/// </summary>
	/// <returns>取得したLimitX。</returns>
	float GetLimitX() const { return playerLimitX_; }

	/// <summary>
	/// LimitY最小を取得する。
	/// </summary>
	/// <returns>取得したLimitY最小。</returns>
	float GetLimitYMin() const { return playerLimitYMin_; }

	/// <summary>
	/// LimitY最大を取得する。
	/// </summary>
	/// <returns>取得したLimitY最大。</returns>
	float GetLimitYMax() const { return playerLimitYMax_; }


	/// <summary>
	/// Assistターゲットを設定する。
	/// </summary>
	/// <param name="enemy">敵インスタンス</param>
	void SetAssistTarget(Enemy* enemy) { assistTarget_ = enemy; }


	/// <summary>
	/// Bankingかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsBanking() const;

	/// <summary>
	/// 左翼位置を取得する。
	/// </summary>
	/// <returns>取得した左翼位置。</returns>
	KHEngine::Vector3 GetLeftWingPosition() const;

	/// <summary>
	/// 右翼位置を取得する。
	/// </summary>
	/// <returns>取得した右翼位置。</returns>
	KHEngine::Vector3 GetRightWingPosition() const;

	/// <summary>
	/// FinalBankを取得する。
	/// </summary>
	/// <returns>取得したFinalBank。</returns>
	float GetFinalBank() const { return finalBank_; }

	// 入力有効・無効切り替え（タイムオーバー拘束演出時など）
	void SetEnableInput(bool enable) { isInputEnabled_ = enable; }

	/// <summary>
	/// 入力有効状態かどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsInputEnabled() const { return isInputEnabled_; }

	// 処刑フィニッシャーモード設定（通常弾を抑制し、処刑ミサイル発射に専念）
	void SetExecutionMode(bool active)
	{
		bool wasExecution = isExecutionMode_;
		isExecutionMode_ = active;
		// 処刑モード突入時：装備中メモリーと武器VFX（ビット・ボム・ファンネル等）を即座に解除・消去
		if (active && !wasExecution)
		{
			PurgeMemory();
			weaponManager_.ClearVfx();
		}
	}

	/// <summary>
	/// Executionモードかどうかを判定する。
	/// </summary>
	/// <returns>条件を満たす場合はtrue、それ以外はfalse。</returns>
	bool IsExecutionMode() const { return isExecutionMode_; }

private:


	/// <summary>
	/// 移動処理を行う。
	/// </summary>
	/// <param name="gameSpeed">game速度</param>
	void Move(float gameSpeed);




	/// <summary>
	/// Attack処理を行う。
	/// </summary>
	/// <param name="bullets">bullets</param>
	/// <param name="missiles">missiles</param>
	/// <param name="enemies">enemies</param>
	/// <param name="parentCamera">parentカメラ</param>
	/// <param name="gameSpeed">game速度</param>
	/// <param name="boss">ボスインスタンス</param>
	void Attack(std::list<std::unique_ptr<PlayerBullet>>& bullets, std::list<std::unique_ptr<PlayerMissile>>& missiles, const std::list<std::unique_ptr<Enemy>>& enemies, KHEngine::Object3d* parentCamera, float gameSpeed, ArmoredTrainBoss* boss = nullptr);

private:
	std::unique_ptr<KHEngine::Object3d> object_ = nullptr;
	std::unique_ptr<KHEngine::Object3d> colliderObject_ = nullptr;
	std::unique_ptr<KHEngine::Object3d> reticle_ = nullptr;
	std::unique_ptr<KHEngine::Object3d> frontReticle_ = nullptr;
	std::unique_ptr<KHEngine::Object3d> accessory_ = nullptr;
	std::unique_ptr<KHEngine::Object3d> groundMarkerObject_ = nullptr; // 接地マーカー（プロジェクションシャドウ）
	std::unique_ptr<KHEngine::Object3d> vernierLeft_ = nullptr;        // 左ツインバーニア噴射炎コーン
	std::unique_ptr<KHEngine::Object3d> vernierRight_ = nullptr;       // 右ツインバーニア噴射炎コーン

	// ロール回避残像（アフターイメージ）用データ構造
	struct RollAfterImage
	{
		std::unique_ptr<KHEngine::Object3d> object = nullptr;
		float lifeTimer = 0.0f;
		float maxLife = 12.0f; // 約0.2秒（12フレーム）
		bool active = false;
	};
	static const int kMaxAfterImages = 6;
	std::array<RollAfterImage, kMaxAfterImages> rollAfterImages_;
	float rollAfterImageSpawnTimer_ = 0.0f;

	/// <summary>
	/// GroundMarkerの更新を行う。
	/// </summary>
	void UpdateGroundMarker();

	/// <summary>
	/// Verniersの更新を行う。
	/// </summary>
	/// <param name="gameSpeed">game速度</param>
	void UpdateVerniers(float gameSpeed);

	/// <summary>
	/// ロール残像Imagesの更新を行う。
	/// </summary>
	/// <param name="gameSpeed">game速度</param>
	/// <param name="parentCamera">parentカメラ</param>
	void UpdateRollAfterImages(float gameSpeed, KHEngine::Object3d* parentCamera);

	/// <summary>
	/// Modularパーツの初期化を行う。
	/// </summary>
	void InitializeModularParts();

	/// <summary>
	/// ModularパーツModelsの適用を行う。
	/// </summary>
	void ApplyModularPartModels();

	/// <summary>
	/// 武器パーツModelsの同期を行う。
	/// </summary>
	void SyncWeaponPartModels();

	/// <summary>
	/// 武器座標変換Animの開始を行う。
	/// </summary>
	/// <param name="targetType">target種別</param>
	void StartWeaponTransformAnim(MemoryType targetType);

	/// <summary>
	/// メモリ武器色を取得する。
	/// </summary>
	/// <param name="type">type</param>
	/// <returns>取得したメモリ武器色。</returns>
	KHEngine::Vector4 GetMemoryWeaponColor(MemoryType type) const;

	/// <summary>
	/// Modular翼ObjectsAndCollidersの更新を行う。
	/// </summary>
	/// <param name="gameSpeed">game速度</param>
	void UpdateModularWingObjectsAndColliders(float gameSpeed);

	/// <summary>
	/// 翼Rootワールド位置を取得する。
	/// </summary>
	/// <param name="wingIndex">wingインデックス</param>
	/// <returns>取得した翼Rootワールド位置。</returns>
	KHEngine::Vector3 GetWingRootWorldPosition(int wingIndex) const;

	/// <summary>
	/// パーツローカルBoxを取得する。
	/// </summary>
	/// <param name="part">part</param>
	/// <param name="outLocalOffset">outローカルオフセット</param>
	/// <param name="outSize">outサイズ</param>
	void GetPartLocalBox(PlayerPart part, KHEngine::Vector3& outLocalOffset, KHEngine::Vector3& outSize) const;

	// -------------------------------------------------------------
	// 翼パーツ＆武器換装スロット管理（0: 左翼, 1: 右翼）
	// 親子階層: 本体(object_) -> 胴体武器(bodyWeaponObject_) / 左右翼(modelObject) -> 左右翼端(tipModelObject)
	// -------------------------------------------------------------
	struct WingSlot
	{
		static constexpr int kMaxHp = 2;
		WingState state = WingState::kIntact;
		int hp = kMaxHp;
		float hitCooldown = 0.0f;      // 連続フレームでの多重ダメージ防止（フレーム）
		float breakAnimTimer = 0.0f;   // 破損直後のワイヤーフレーム強調演出タイマー（秒）
		float damageFlashTimer = 0.0f; // 損傷・破損直後の警告フラッシュタイマー（秒）
		float glitchPhase = 0.0f;      // ワイヤーフレーム明滅・グリッチ位相
		float prismEmitTimer = 0.0f;   // 次の間欠ショート放電までの待ちタイマー（秒）
		float shortFlashTimer = 0.0f;  // ショート発生瞬間のワイヤーフレーム閃光＆グリッチタイマー（秒）
		int pendingBurstShorts = 0;    // 「バチバチッ」連発ショート残り回数
		std::unique_ptr<KHEngine::Object3d> modelObject = nullptr;         // 通常翼モデル（胴体の子）
		std::unique_ptr<KHEngine::Object3d> tipModelObject = nullptr;      // 翼端パーツ（翼の子・武器交換で差し替え）
		std::unique_ptr<KHEngine::Object3d> wireframeObject = nullptr;     // 破損時ワイヤーフレーム演出用（翼本体）
		std::unique_ptr<KHEngine::Object3d> tipWireframeObject = nullptr;  // 破損時ワイヤーフレーム演出用（翼端パーツ）
		std::unique_ptr<KHEngine::Object3d> colliderObject = nullptr;      // デバッグ用翼OBB可視化
		bool hasDedicatedModel = false; // 専用翼.objがロードされているか
		bool hasTipModel = false;       // 翼端パーツ.objがロードされているか
	};
	std::array<WingSlot, 2> wings_;
	std::unique_ptr<KHEngine::Object3d> bodyWeaponObject_ = nullptr; // 胴体武器パーツ（胴体の子・武器交換で差し替え）
	bool hasBodyWeaponModel_ = false;
	std::string bodyPartModelName_ = "player_body.obj";
	std::string leftWingModelName_ = "player_wing_L.obj";
	std::string rightWingModelName_ = "player_wing_R.obj";
	std::string bodyWeaponModelName_ = "player_weapon.obj";
	std::string leftWingTipModelName_ = "player_wing_tip_L.obj";
	std::string rightWingTipModelName_ = "player_wing_tip_R.obj";
	bool isUsingModularParts_ = false; // 胴体＋左右翼の3パーツが揃っている場合 true
	float bodyColliderWidth_ = 1.3f;   // 胴体OBBの横幅
	KHEngine::Vector3 wingColliderSize_ = { 1.1f, 0.85f, 2.38f };   // 左右翼OBBのサイズ (幅X, 厚みY, 奥行Z)
	KHEngine::Vector3 wingColliderOffset_ = { 1.2f, 0.0f, -0.2f };  // 左右翼OBBのローカル位置オフセット (Xは左翼で反転)
	float wingInstabilityPhase_ = 0.0f; // 翼破損時の機体不安定揺れ位相
	MemoryType pendingMemoryType_ = MemoryType::kNone; // 翼破損中に拾ったメモリ（データ保持のみ、修復時に自動装備）
	MemoryType lastAppliedWeaponModelType_ = MemoryType::kNone; // 武器モデル同期キャッシュ
	// メモリー取得時の武装換装＆パージ/弾切れ時の変身解除演出ステート
	struct WeaponTransformAnim
	{
		static constexpr float kSwitchTime = 0.28f;          // 取得時：スキャン波が機体中央を通過→モデル差し替え時刻 (秒)
		static constexpr float kScanDuration = 0.52f;        // 取得時：奥(+Z)から手前(-Z)へ機体全体をスキャンし終える時刻 (秒)
		static constexpr float kTotalDuration = 0.66f;       // 取得時：新モデルがメモリ色へ定着完了する時刻 (秒)
		static constexpr float kRevertSwitchTime = 0.16f;    // 解除時：逆スキャンが中央を通過→旧パーツ分離＆通常モデル復帰時刻 (秒)
		static constexpr float kRevertScanDuration = 0.34f;  // 解除時：手前(-Z)から奥(+Z)へスキャンし終える時刻 (秒)
		static constexpr float kRevertTotalDuration = 0.46f; // 解除時：通常色へ定着完了する時刻 (秒)
		bool active = false;
		bool hasSwitchedModel = false;
		bool isRevert = false;
		bool isDepleted = false;
		float timer = 0.0f;
		float emitAccum = 0.0f;
		MemoryType targetType = MemoryType::kNone;
		MemoryType sourceType = MemoryType::kNone;
	};
	WeaponTransformAnim weaponTransformAnim_;
	WingBreakVfxParams wingBreakVfxParams_;
	std::vector<WingVfxEvent> pendingWingVfxEvents_;
	std::vector<WeaponTransformVfxEvent> pendingWeaponTransformEvents_;
	std::vector<WeaponPurgeVfx::SpawnRequest> pendingWeaponPurgeEvents_;

	KHEngine::Object3dCommon* object3dCommon_ = nullptr;
	KHEngine::Input* input_ = nullptr;
	bool isInputEnabled_ = true; // 操作入力フラグ（タイムオーバー時はfalseで移動不能に拘束）
	bool isExecutionMode_ = false; // 処刑フィニッシャー中フラグ（通常弾発射を抑制）

	uint32_t skyboxTexIndex_ = 0;

	KHEngine::Vector3 reticlePosition_ = { 0.0f, 0.0f, 30.0f };
	KHEngine::Vector4 reticleColor_ = { 1.0f, 1.0f, 1.0f, 1.0f };


	float speed_ = 0.45f;
	float reticleSpeed_ = 0.75f;
	float moveLimitX_ = 35.0f;
	float moveLimitY_ = 20.0f;
	float attackInterval_ = 15.0f;
	float rollMaxTime_ = 15.0f;
	float playerLimitX_ = 35.0f;
	float playerLimitYMin_ = -4.0f;
	float playerLimitYMax_ = 20.0f;
	float targetLimitX_ = 35.0f;
	float targetLimitYMin_ = -4.0f;
	float targetLimitYMax_ = 20.0f;
	float followSpeed_ = 0.12f;
	float bulletSpeed_ = 5.5f; // 視認性と当てやすさのバランスを取った弾速 (5.5m/フレーム)
	float terrainKnockbackPower_ = 0.35f; // 壁・地面に当たった時の反発速度
	float terrainPushMargin_ = 0.05f;     // めり込み押し戻しマージン
	float terrainCollisionRadius_ = 0.8f; // 地形・障害物との衝突判定球の半径
	float terrainBlockTimer_ = 0.0f;       // 衝突直後の障害物方向への入力遮断タイマー
	KHEngine::Vector2 terrainBlockDir_ = { 0.0f, 0.0f }; // 遮断する方向ベクトル
	float terrainScrapeTimer_ = 0.0f;      // 平面擦り（グラインド）の蓄積ダメージタイマー（秒）
	bool wasScrapingThisFrame_ = false;    // 今フレームに平面擦りが発生したか

	// 照準のZ深度適応・エイムアシスト・ヒット確信フィードバック用
	void UpdateReticleAndAimAssist(const std::list<std::unique_ptr<Enemy>>& enemies, ArmoredTrainBoss* boss, float gameSpeed);
	Enemy* reticleHoverEnemy_ = nullptr;
	ArmoredTrainBoss* reticleHoverBoss_ = nullptr;
	int reticleHoverCarriage_ = -1;
	KHEngine::Vector3 reticleHoverTargetPos_ = { 0.0f, 0.0f, 0.0f };
	bool isTargetInReticle_ = false;
	bool prevTargetInReticle_ = false;
	float dynamicReticleDistance_ = 45.0f;
	float reticleSnapAnimTimer_ = 0.0f;
	KHEngine::Vector3 baseReticleScale_ = { 1.6f, 1.6f, 1.6f };


	std::string modelName_ = "cube.obj";
	KHEngine::Vector4 color_ = { 1.0f, 1.0f, 1.0f, 1.0f };
	bool reflection_ = false;
	KHEngine::Vector3 modelPosOffset_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 modelRotOffset_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 playerScale_ = { 0.5f, 0.5f, 0.5f };
	KHEngine::Vector3 colliderSize_ = { 4.0f, 4.0f, 4.0f };
	bool isGodMode_ = false;


	float currentPitch_ = 0.0f;
	float currentYaw_ = 0.0f;
	float currentBank_ = 0.0f;
	float currentLocalTurnPitch_ = 0.0f;
	float finalBank_ = 0.0f;
	KHEngine::Quaternion currentQuat_ = KHEngine::Quaternion::Identity();

	// プレイヤーの論理的な位置とベース回転
	KHEngine::Vector3 logicalPosition_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 prevLogicalPosition_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 baseRotation_ = { 0.0f, 0.0f, 0.0f };

	// 攻撃タイマー
	float attackTimer_ = 0.0f;


	KHEngine::Vector2 velocity_ = { 0.0f, 0.0f };


	bool isRolling_ = false;
	float rollTimer_ = 0.0f;
	float rollDirection_ = 0.0f;

	// LB/RB（Q/E）二度押しローリング＆長押し90度傾き（ナイフエッジ）制御用
	float leftShoulderDoubleTapTimer_ = 0.0f;
	float rightShoulderDoubleTapTimer_ = 0.0f;
	const float kDoubleTapWindowFrames_ = 18.0f; // 二度押し受付猶予（約0.3秒）
	bool isTiltingLeft_ = false;
	bool isTiltingRight_ = false;



	bool isLockOn_ = false;
	KHEngine::Vector3 lockOnTargetPos_ = { 0, 0, 0 };
	Enemy* lockOnTargetEnemy_ = nullptr;


	Enemy* assistTarget_ = nullptr;


	bool isBoosting_ = false;
	float boostEnergy_ = 100.0f;
	float maxBoostEnergy_ = 100.0f;
	float boostConsumeRate_ = 1.5f;          // ブースト消費量/フレーム（約1.11秒で枯渇: さらに1/3減少）
	float boostRecoverRate_ = 0.5f;          // ブースト回復量/フレーム（約3.3秒で全回復）
	float boostRecoverDelayTimer_ = 0.0f;    // ブースト解除後の回復遅延タイマー
	const float kBoostRecoverDelay_ = 12.0f; // 約0.2秒のディレイ
	bool isBoostOverheated_ = false;         // エネルギー枯渇時のオーバーヒート状態


	WeaponManager weaponManager_;

	WeaponType currentWeapon_ = WeaponType::kNormal;
	static const int kMaxMissiles = 8;
	int maxMissiles_ = 4;                  // 現在の最大同時ロックオン可能数（初期4、2個目の強化リングで8）
	int powerUpLevel_ = 0;                 // 強化段階 (0: 通常, 1: ダブルショット, 2: ロックオン8 & 高速化)
	std::array<std::unique_ptr<KHEngine::Object3d>, kMaxMissiles> mountedMissiles_;
	std::array<std::unique_ptr<KHEngine::Object3d>, kMaxMissiles> lockOnReticles_;
	struct LockOnTarget
	{
		Enemy* enemy = nullptr;
		ArmoredTrainBoss* boss = nullptr;
		int carriageIndex = -1;
		float lockedTime = 0.0f;
	};
	std::vector<LockOnTarget> multiLockedEnemies_;
	float missileReloadTimer_ = 0.0f;
	float missileReloadTime_ = 120.0f;     // 発射後のリロード時間 (フレーム数)
	float lockOnAnimTimer_ = 0.0f;
	float lockOnDelayTimer_ = 0.0f;
	float lockOnCompleteTime_ = 20.0f;     // ロックオン完了所要時間 (フレーム数)
	float lockOnInterval_ = 60.0f;         // 敵1体を捕捉してから次の敵をロックするまでの間隔 (フレーム数)
	float lockOnMaxDistance_ = 350.0f;     // ロックオン最大射程 (m)
	float defaultLockOnCompleteTime_ = 20.0f;
	float defaultLockOnInterval_ = 60.0f;
	float defaultMissileReloadTime_ = 120.0f;


	bool isDodgeTriggered_ = false;


	int hp_ = 10000;
	int maxHp_ = 10000;
	float invincibilityTimer_ = 0.0f;
	bool isDead_ = false;
	bool isVisible_ = true;
	bool isDoubleShot_ = false;

	// 被弾サイバーパンク演出用（ポストエフェクト・赤フラッシュ・カメラパンチ・3Dプリズム）
	void TriggerDamageFeedback(const KHEngine::Vector3* hitPos);
	float damageEffectTimer_ = 0.0f;   // ポストエフェクト用 (0.35s)
	float damageFlashTimer_ = 0.0f;    // 自機赤フラッシュ＆HUDグリッチ用 (0.15s)
	float cameraPunchAngle_ = 0.0f;    // カメラロール傾き (rad)
	float cameraPunchVelocity_ = 0.0f; // バネ減衰用角速度
	bool isDamageFlashing_ = false;
	bool hasPendingDamageVfx_ = false;
	KHEngine::Vector3 pendingDamageHitPos_ = { 0.0f, 0.0f, 0.0f };

	// カットシーン演出用
	bool isCutsceneActive_ = false;
	bool isCutsceneUseQuat_ = false;
	bool isCutsceneBoosting_ = false;
	KHEngine::Vector3 cutscenePos_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Vector3 cutsceneRot_ = { 0.0f, 0.0f, 0.0f };
	KHEngine::Quaternion cutsceneQuat_ = KHEngine::Quaternion::Identity();

	// デモプレイ自動操縦用
	bool isDemoInputActive_ = false;
	float demoInputX_ = 0.0f;
	float demoInputY_ = 0.0f;
	bool demoRollTrigger_ = false;
	float demoRollDir_ = 1.0f;
};


#define NOMINMAX
#include "EnemyBehaviors.h"
#include <algorithm>
#include <cmath>

using namespace KHEngine;

namespace
{
	// 既存行動パターン用定数（元の Enemy.cpp と完全一致）
	constexpr float kDefaultPatrolHorizontalAmp = 15.0f;
	constexpr float kDefaultPatrolVerticalAmp = 8.0f;
	constexpr float kDefaultHoverAmp = 8.0f;
	constexpr float kDefaultSinWaveAmp = 12.0f;
	constexpr float kWaveFreqScale = 0.04f;
	constexpr float kHoverFreqX = 0.03f;
	constexpr float kHoverFreqY = 0.06f;
	constexpr float kHoverAmpScaleX = 0.3f;
	constexpr float kHoverAmpScaleY = 0.2f;
	constexpr float kStraightSpeedScale = 0.7f;
	constexpr float kDespawnBehindCameraZ = 30.0f;
	constexpr float kTurretAimLerp = 0.1f;

	// スターフォックス流・カメラローカル曲線飛行の共通定数
	constexpr float kTwoPi = 6.2831853f;
	constexpr float kTrainDelayFramesPerUnit = 16.0f; // 時間差トレイン編隊の1機あたり遅延（約0.27秒）
	constexpr float kMaxBankAngle = 0.95f;            // 旋回時の最大バンク角（約54度）
	constexpr float kBankLerp = 0.16f;
	constexpr float kRotLerp = 0.18f;

	Vector3 NormalizeOrDefault(const Vector3& v, const Vector3& fallback)
	{
		float len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
		if (len > 0.0001f)
		{
			return { v.x / len, v.y / len, v.z / len };
		}
		return fallback;
	}

	Vector3 CrossVec(const Vector3& a, const Vector3& b)
	{
		return {
			a.y * b.z - a.z * b.y,
			a.z * b.x - a.x * b.z,
			a.x * b.y - a.y * b.x
		};
	}

	float DotVec(const Vector3& a, const Vector3& b)
	{
		return a.x * b.x + a.y * b.y + a.z * b.z;
	}

	Vector3 LerpVec(const Vector3& a, const Vector3& b, float t)
	{
		return {
			a.x + (b.x - a.x) * t,
			a.y + (b.y - a.y) * t,
			a.z + (b.z - a.z) * t
		};
	}

	// 2次ベジェ曲線評価
	Vector3 EvalQuadBezier(const Vector3& p0, const Vector3& p1, const Vector3& p2, float t)
	{
		float u = 1.0f - t;
		return {
			u * u * p0.x + 2.0f * u * t * p1.x + t * t * p2.x,
			u * u * p0.y + 2.0f * u * t * p1.y + t * t * p2.y,
			u * u * p0.z + 2.0f * u * t * p1.z + t * t * p2.z
		};
	}

	// カメラ基底（Right / Up / Forward）を構築
	void BuildCameraBasis(const Vector3& camForwardIn, Vector3& outRight, Vector3& outUp, Vector3& outForward)
	{
		outForward = NormalizeOrDefault(camForwardIn, { 0.0f, 0.0f, 1.0f });
		Vector3 worldUp = { 0.0f, 1.0f, 0.0f };
		outRight = NormalizeOrDefault(CrossVec(worldUp, outForward), { 1.0f, 0.0f, 0.0f });
		outUp = NormalizeOrDefault(CrossVec(outForward, outRight), { 0.0f, 1.0f, 0.0f });
	}

	// 進行方向と横方向速度から「自動バンク付き機体姿勢」を適用
	void ApplyFlightOrientation(Object3d* object, const Vector3& moveDirWorld, float lateralSpeed, float& currentBank, float extraRoll = 0.0f)
	{
		if (!object) return;
		Vector3 dir = NormalizeOrDefault(moveDirWorld, { 0.0f, 0.0f, 1.0f });
		float targetYaw = std::atan2(dir.x, dir.z);
		float xzLen = std::sqrt(dir.x * dir.x + dir.z * dir.z);
		float targetPitch = std::atan2(-dir.y, (std::max)(xzLen, 0.001f));
		float targetBank = std::clamp(-lateralSpeed * 0.85f, -kMaxBankAngle, kMaxBankAngle);
		currentBank += (targetBank - currentBank) * kBankLerp;

		Vector3 rot = object->GetRotation();
		auto lerpAngle = [](float cur, float target, float rate) {
			float diff = target - cur;
			while (diff > 3.14159265f) diff -= kTwoPi;
			while (diff < -3.14159265f) diff += kTwoPi;
			return cur + diff * rate;
		};
		rot.x = lerpAngle(rot.x, targetPitch, kRotLerp);
		rot.y = lerpAngle(rot.y, targetYaw, kRotLerp);
		rot.z = currentBank + extraRoll;
		object->SetRotation(rot);
	}

	// =========================================================================
	// 既存行動パターン群（下位互換維持）
	// =========================================================================

	enum class PathFlightStyle
	{
		kStandard,    // PATH: 標準・戦術並走（陣形維持＋自然な揺らぎ＋急上昇離脱）
		kSpreadBreak, // PATH_SPREAD_BREAK: 密集進入 -> 陣形展開 -> 左右外側へブレイク散開
		kAssault,     // PATH_ASSAULT: 並走同期なし・高速強襲駆け抜け
		kSpiral,      // PATH_SPIRAL: レール軸を中心にコークスクリュー（らせん）旋回飛行
	};

	class PathBehavior final : public IEnemyBehavior
	{
	public:
		explicit PathBehavior(PathFlightStyle style = PathFlightStyle::kStandard)
			: style_(style)
		{
		}

		bool ShouldClampHeight() const override { return false; }
		float GetActivationDistance() const override
		{
			return (style_ == PathFlightStyle::kAssault) ? 185.0f : 145.0f;
		}

		void Update(Context& ctx) override
		{
			if (!ctx.movePath || !ctx.movePath->IsValid())
			{
				return;
			}

			// 「進入 -> 並走(または高速強襲) -> 撤退離脱」の3区間制御
			constexpr float kPathBaseSpeedScale = 0.95f;
			constexpr float kEntryEnd = 0.22f;
			constexpr float kExitStart = 0.78f;
			constexpr float kBaseTargetLeadDist = 106.0f;    // 直列編隊の先頭機基準距離(m)（5番機=80.0m）
			constexpr float kFormationLeadSpacing = 6.5f;    // 直列編隊の前後間隔(m)
			constexpr float kMinTargetLeadDist = 70.0f;      // 直列編隊の最後尾下限距離(m)
			constexpr float kFormationCenterLeadDist = 92.0f;// 陣形あり編隊の中心基準距離(m)
			constexpr float kDistFollowGain = 0.040f;
			constexpr float kMinCruiseForwardStep = 0.45f;
			constexpr float kMinPlayerSpeedRatio = 0.80f;
			constexpr float kMaxSlowdownPerFrame = 0.18f;
			constexpr float kMaxCatchupPerFrame = 1.60f;
			constexpr float kMaxSyncRailStep = 3.20f;
			constexpr float kSameDirThreshold = 0.25f;
			constexpr float kDefaultPlayerStep = 50.0f / 60.0f;
			constexpr float kStepSmoothLerp = 0.20f;

			// 演出用定数
			constexpr float kEntryOffsetX = 5.5f;
			constexpr float kEntryOffsetY = 3.2f;
			constexpr float kEntryBankAngle = 1.05f;
			constexpr float kWeaveFreq = 0.048f;
			constexpr float kWeavePhasePerUnit = 0.85f;
			constexpr float kWeaveAmpX = 1.8f;
			constexpr float kWeaveAmpY = 0.9f;
			constexpr float kWeaveMaxBank = 0.48f;
			constexpr float kExitLiftY = 5.0f;
			constexpr float kExitBreakBank = 0.95f;
			constexpr float kSpreadBreakOutX = 26.0f;
			constexpr float kSpreadBreakUpY = 7.0f;
			constexpr float kSpiralSpeed = 0.065f;
			constexpr float kSpiralDefaultRadius = 7.5f;
			constexpr float kSpiralBankAngle = 0.78f;

			const int safeFormationIdx = (std::max)(0, ctx.formationIndex);
			// 横・縦方向への広がりがある陣形（V_SHAPE / LINE_H / LINE_V / BOX / CIRCLE）かどうか
			const bool hasFormationShape = (ctx.formationOffset.x * ctx.formationOffset.x + ctx.formationOffset.y * ctx.formationOffset.y > 0.01f);

			// 陣形オフセット（直列TRAIN時は時間差＆距離同期で間隔を保つためオフセットは0、SPREAD_BREAK時はV字補完）
			Vector3 formOff = hasFormationShape ? ctx.formationOffset : Vector3{ 0.0f, 0.0f, 0.0f };
			if (!hasFormationShape && style_ == PathFlightStyle::kSpreadBreak)
			{
				if (safeFormationIdx == 0)
				{
					formOff = { 0.0f, 2.0f, 0.0f };
				}
				else
				{
					int rank = (safeFormationIdx + 1) / 2;
					float side = (safeFormationIdx % 2 == 1) ? -1.0f : 1.0f;
					formOff = { side * static_cast<float>(rank) * 7.5f, 0.0f, -static_cast<float>(rank) * 5.0f };
				}
			}

			// 陣形ありなら全員同じレール基準位置(92m)を保ち陣形を維持、直列なら5番機80m基準で等間隔維持
			const float targetLeadDist = (hasFormationShape || style_ == PathFlightStyle::kSpreadBreak)
				? kFormationCenterLeadDist
				: (std::max)(kMinTargetLeadDist, kBaseTargetLeadDist - static_cast<float>(safeFormationIdx) * kFormationLeadSpacing);

			Vector3 camFwd = NormalizeOrDefault(ctx.cameraForward, { 0.0f, 0.0f, 1.0f });
			float playerForwardStep = kDefaultPlayerStep * ctx.gameSpeed;
			if (hasPrevPlayerPos_)
			{
				Vector3 deltaPlayer = {
					ctx.playerWorldPos.x - prevPlayerPos_.x,
					ctx.playerWorldPos.y - prevPlayerPos_.y,
					ctx.playerWorldPos.z - prevPlayerPos_.z
				};
				float dotStep = DotVec(deltaPlayer, camFwd);
				playerForwardStep = (std::max)(0.0f, dotStep);
			}
			prevPlayerPos_ = ctx.playerWorldPos;
			hasPrevPlayerPos_ = true;

			Vector3 curPos = ctx.movePath->GetPosition(ctx.pathProgress);
			Vector3 curRailFwd = NormalizeOrDefault(ctx.movePath->GetForward(ctx.pathProgress), camFwd);
			float alignForward = DotVec(curRailFwd, camFwd);
			Vector3 toEnemy = {
				curPos.x - ctx.playerWorldPos.x,
				curPos.y - ctx.playerWorldPos.y,
				curPos.z - ctx.playerWorldPos.z
			};
			float forwardDist = DotVec(toEnemy, camFwd);

			float baseStep = ctx.moveSpeed * kPathBaseSpeedScale * ctx.gameSpeed;
			float targetStepDist = baseStep;
			float extraExitRoll = 0.0f;
			float exitProgress = 0.0f;

			if (style_ == PathFlightStyle::kAssault)
			{
				// 高速強襲スタイル：並走同期せず最初から最後まで鋭く駆け抜ける
				float assaultBase = (std::max)(baseStep * 1.65f, playerForwardStep * 1.45f);
				targetStepDist = assaultBase;
				if (ctx.pathProgress > kExitStart)
				{
					exitProgress = std::clamp((ctx.pathProgress - kExitStart) / (1.0f - kExitStart), 0.0f, 1.0f);
					targetStepDist = assaultBase * (1.0f + 0.85f * exitProgress * exitProgress);
				}
			}
			else if (ctx.pathProgress < kEntryEnd)
			{
				// 進入：1.28倍 -> 1.00倍へ滑らかに減速しつつ、近距離なら自機速度を下回らない
				float t = ctx.pathProgress / kEntryEnd;
				float ease = t * t * (3.0f - 2.0f * t);
				float entryMul = 1.28f + (1.00f - 1.28f) * ease;
				targetStepDist = baseStep * entryMul;
				if (alignForward > kSameDirThreshold && forwardDist < targetLeadDist)
				{
					float minKeepStep = playerForwardStep / (std::max)(0.40f, alignForward);
					targetStepDist = (std::max)(targetStepDist, minKeepStep);
				}
			}
			else if (ctx.pathProgress > kExitStart)
			{
				// 撤退：自機速度以上を基準に一気に加速しながら離脱ロール
				exitProgress = std::clamp((ctx.pathProgress - kExitStart) / (1.0f - kExitStart), 0.0f, 1.0f);
				float ease = exitProgress * exitProgress;
				float exitBase = (std::max)(baseStep, playerForwardStep);
				targetStepDist = exitBase * (1.05f + (2.45f - 1.05f) * ease);
				float rollEase = exitProgress * exitProgress * (3.0f - 2.0f * exitProgress);
				extraExitRoll = rollEase * kTwoPi;
			}
			else
			{
				// 並走区間：自機速度の80%以上を保ちつつ自然な加減速で距離同期
				if (alignForward > kSameDirThreshold)
				{
					float distError = targetLeadDist - forwardDist;
					float correction = std::clamp(
						distError * kDistFollowGain * ctx.gameSpeed,
						-kMaxSlowdownPerFrame * ctx.gameSpeed,
						kMaxCatchupPerFrame * ctx.gameSpeed);
					float minSpeedFloor = (std::max)(kMinCruiseForwardStep * ctx.gameSpeed, playerForwardStep * kMinPlayerSpeedRatio);
					float desiredForwardStep = (std::max)(minSpeedFloor, playerForwardStep + correction);
					float railStep = desiredForwardStep / (std::max)(0.40f, alignForward);
					targetStepDist = std::clamp(
						railStep,
						minSpeedFloor,
						kMaxSyncRailStep * ctx.gameSpeed);
				}
				else
				{
					targetStepDist = baseStep * 0.95f;
				}
			}

			if (!hasSmoothedStep_)
			{
				smoothedStepDist_ = targetStepDist;
				hasSmoothedStep_ = true;
			}
			else
			{
				smoothedStepDist_ += (targetStepDist - smoothedStepDist_) * kStepSmoothLerp;
			}

			float totalLen = (std::max)(1.0f, ctx.movePath->GetTotalLength());
			ctx.pathProgress += smoothedStepDist_ / totalLen;
			if (ctx.pathProgress > 1.0f)
			{
				ctx.isDead = true;
				return;
			}

			// レール基準位置とローカル基底（先読み＋慣性スムージングで手動レールの手振れ・ガタつきを解消）
			constexpr float kPosLookAheadT = 0.025f;
			constexpr float kFwdLookAheadT = 0.040f;
			constexpr float kBasisSmoothLerp = 0.16f;
			constexpr float kPosInertiaLerp = 0.24f;
			constexpr float kHeadingSmoothLerp = 0.14f;

			float lookPosT = (std::min)(1.0f, ctx.pathProgress + kPosLookAheadT);
			Vector3 rawPosCur = ctx.movePath->GetPosition(ctx.pathProgress);
			Vector3 rawPosAhead = ctx.movePath->GetPosition(lookPosT);
			Vector3 railPos = LerpVec(rawPosCur, rawPosAhead, 0.35f);

			float lookFwdT = (std::min)(1.0f, ctx.pathProgress + kFwdLookAheadT);
			Vector3 rawFwdCur = NormalizeOrDefault(ctx.movePath->GetForward(ctx.pathProgress), { 0.0f, 0.0f, 1.0f });
			Vector3 rawFwdAhead = NormalizeOrDefault(ctx.movePath->GetForward(lookFwdT), rawFwdCur);
			Vector3 targetRailFwd = NormalizeOrDefault(LerpVec(rawFwdCur, rawFwdAhead, 0.40f), rawFwdCur);

			Vector3 targetRailRight, targetRailUp, normalizedRailFwd;
			BuildCameraBasis(targetRailFwd, targetRailRight, targetRailUp, normalizedRailFwd);
			if (!hasSmoothedBasis_)
			{
				smoothedRailRight_ = targetRailRight;
				smoothedRailUp_ = targetRailUp;
				smoothedRailFwd_ = normalizedRailFwd;
				hasSmoothedBasis_ = true;
			}
			else
			{
				smoothedRailFwd_ = NormalizeOrDefault(LerpVec(smoothedRailFwd_, normalizedRailFwd, kBasisSmoothLerp), normalizedRailFwd);
				BuildCameraBasis(smoothedRailFwd_, smoothedRailRight_, smoothedRailUp_, smoothedRailFwd_);
			}
			const Vector3& railRight = smoothedRailRight_;
			const Vector3& railUp = smoothedRailUp_;
			const Vector3& railFwd = smoothedRailFwd_;

			// --- スタイル別の陣形展開＆アクロバットオフセット算出 ---
			float localOffX = 0.0f;
			float localOffY = 0.0f;
			float localOffZ = 0.0f;
			float extraBank = 0.0f;

			if (style_ == PathFlightStyle::kSpreadBreak)
			{
				// 1) 進入は0.15倍へ密集、並走開始(16%〜34%)でパッと陣形展開＋展開バンク
				float spreadT = std::clamp((ctx.pathProgress - 0.16f) / 0.18f, 0.0f, 1.0f);
				float spreadEase = spreadT * spreadT * (3.0f - 2.0f * spreadT);
				float spreadScale = 0.15f + 0.85f * spreadEase;
				localOffX += formOff.x * spreadScale;
				localOffY += formOff.y * spreadScale;
				localOffZ += formOff.z * spreadScale;

				// 展開中の外側バンク（山なりのベルカーブ）
				float spreadPulse = std::sin(spreadT * 3.14159265f);
				float outSign = (formOff.x > 0.5f) ? 1.0f : ((formOff.x < -0.5f) ? -1.0f : 0.0f);
				extraBank += -outSign * 0.85f * spreadPulse;

				// 2) 並走中の控えめな生き物感ゆらぎ
				if (ctx.pathProgress > 0.25f && ctx.pathProgress < kExitStart)
				{
					float env = std::clamp((ctx.pathProgress - 0.25f) / 0.10f, 0.0f, 1.0f) *
					            std::clamp((kExitStart - ctx.pathProgress) / 0.08f, 0.0f, 1.0f);
					float ph = ctx.activeTimer * kWeaveFreq + static_cast<float>(safeFormationIdx) * kWeavePhasePerUnit;
					localOffX += std::sin(ph) * (kWeaveAmpX * 0.7f) * env;
					localOffY += std::sin(ph * 1.4f + 0.5f) * (kWeaveAmpY * 0.8f) * env;
					extraBank += -std::cos(ph) * (kWeaveMaxBank * 0.75f) * env;
				}

				// 3) 撤退時：左右外側へ鮮やかにブレイク散開（中央機は急上昇）
				if (exitProgress > 0.0f)
				{
					float breakCurve = exitProgress * exitProgress;
					if (std::abs(formOff.x) > 0.5f)
					{
						float breakSign = (formOff.x >= 0.0f) ? 1.0f : -1.0f;
						localOffX += breakSign * kSpreadBreakOutX * breakCurve;
						localOffY += kSpreadBreakUpY * 0.65f * breakCurve;
						extraBank += -breakSign * 1.15f * exitProgress;
						extraExitRoll *= breakSign;
					}
					else
					{
						localOffY += (kSpreadBreakUpY * 1.9f) * breakCurve;
						extraBank += -kExitBreakBank * exitProgress;
					}
				}
			}
			else if (style_ == PathFlightStyle::kSpiral)
			{
				// コークスクリュー（らせん旋回）スタイル
				float env = std::clamp((ctx.pathProgress - 0.08f) / 0.14f, 0.0f, 1.0f) *
				            std::clamp((0.92f - ctx.pathProgress) / 0.12f, 0.0f, 1.0f);
				float angle = ctx.activeTimer * kSpiralSpeed;
				float c = std::cos(angle);
				float s = std::sin(angle);

				if (hasFormationShape)
				{
					// 陣形オフセットの(X, Y)をレール軸周りに回転
					float rotX = formOff.x * c - formOff.y * s;
					float rotY = formOff.x * s + formOff.y * c;
					localOffX += formOff.x + (rotX - formOff.x) * env;
					localOffY += formOff.y + (rotY - formOff.y) * env;
					localOffZ += formOff.z;
				}
				else
				{
					// 陣形未設定なら編隊インデックスごとに位相をずらした円陣らせん
					float unitAngle = angle + static_cast<float>(safeFormationIdx) * 1.256637f;
					localOffX += std::cos(unitAngle) * kSpiralDefaultRadius * env;
					localOffY += std::sin(unitAngle) * (kSpiralDefaultRadius * 0.68f) * env;
				}
				extraBank += -kSpiralBankAngle * env;
				if (exitProgress > 0.0f)
				{
					localOffY += kExitLiftY * exitProgress * exitProgress;
				}
			}
			else if (style_ == PathFlightStyle::kAssault)
			{
				// 高速強襲スタイル：陣形を維持したまま鋭いバンクで駆け抜ける
				localOffX += formOff.x;
				localOffY += formOff.y;
				localOffZ += formOff.z;
			}
			else
			{
				// 標準スタイル（PATH）：陣形を維持＋進入切り込み＋穏やかな揺らぎ＋急上昇離脱
				localOffX += formOff.x;
				localOffY += formOff.y;
				localOffZ += formOff.z;

				if (ctx.pathProgress < kEntryEnd)
				{
					float entryT = ctx.pathProgress / kEntryEnd;
					float remain = (1.0f - entryT) * (1.0f - entryT);
					localOffX += kEntryOffsetX * remain;
					localOffY += kEntryOffsetY * remain;
					extraBank += -kEntryBankAngle * remain;
				}

				if (ctx.pathProgress > 0.14f && ctx.pathProgress < 0.84f)
				{
					float env = std::clamp((ctx.pathProgress - 0.14f) / 0.10f, 0.0f, 1.0f) *
					            std::clamp((0.84f - ctx.pathProgress) / 0.10f, 0.0f, 1.0f);
					float ph = ctx.activeTimer * kWeaveFreq + static_cast<float>(safeFormationIdx) * kWeavePhasePerUnit;
					localOffX += std::sin(ph) * kWeaveAmpX * env;
					localOffY += std::sin(ph * 1.5f + 0.7f) * kWeaveAmpY * env;
					extraBank += -std::cos(ph) * kWeaveMaxBank * env;
				}

				if (exitProgress > 0.0f)
				{
					localOffY += kExitLiftY * exitProgress * exitProgress;
					extraBank += -kExitBreakBank * exitProgress;
				}
			}

			// --- 戦闘リアクション（被弾よろけ＋射撃後回避マニューバ） ---
			constexpr float kDamageReactionFrames = 22.0f;
			constexpr float kEvadeRollFrames = 26.0f;
			constexpr float kEvadeCooldownFrames = 110.0f;
			constexpr float kEvadeSlideDist = 3.6f;

			if (evadeCooldown_ > 0.0f)
			{
				evadeCooldown_ = (std::max)(0.0f, evadeCooldown_ - ctx.gameSpeed);
			}
			if (ctx.justDamaged)
			{
				damageRollTimer_ = kDamageReactionFrames;
				damageRollSign_ = -damageRollSign_;
			}
			if (ctx.justFired && evadeCooldown_ <= 0.0f && style_ != PathFlightStyle::kAssault && exitProgress <= 0.0f)
			{
				evadeRollTimer_ = kEvadeRollFrames;
				evadeCooldown_ = kEvadeCooldownFrames;
				evadeSign_ = ((safeFormationIdx + evadeToggleCount_) % 2 == 0) ? 1.0f : -1.0f;
				++evadeToggleCount_;
				targetEvadeOffsetX_ = std::clamp(targetEvadeOffsetX_ + evadeSign_ * kEvadeSlideDist, -5.5f, 5.5f);
			}

			float reactionRoll = 0.0f;
			if (damageRollTimer_ > 0.0f)
			{
				damageRollTimer_ = (std::max)(0.0f, damageRollTimer_ - ctx.gameSpeed);
				float dtRatio = damageRollTimer_ / kDamageReactionFrames;
				// 被弾直後にビクッと大きくロールして減衰振動しながら立て直す
				reactionRoll += damageRollSign_ * std::sin(dtRatio * 3.14159265f * 2.0f) * 0.95f * dtRatio;
				localOffX += damageRollSign_ * std::sin(dtRatio * 3.14159265f) * 1.4f;
			}
			if (evadeRollTimer_ > 0.0f)
			{
				evadeRollTimer_ = (std::max)(0.0f, evadeRollTimer_ - ctx.gameSpeed);
				float et = 1.0f - (evadeRollTimer_ / kEvadeRollFrames);
				float ease = et * et * (3.0f - 2.0f * et);
				reactionRoll += -evadeSign_ * ease * kTwoPi;
			}
			evadeOffsetX_ += (targetEvadeOffsetX_ - evadeOffsetX_) * 0.10f;
			// 撤退フェーズでは回避オフセットを滑らかに0へ戻す
			if (exitProgress > 0.0f)
			{
				targetEvadeOffsetX_ *= 0.90f;
			}
			localOffX += evadeOffsetX_;

			// レール座標へローカルオフセット（Right / Up / Forward）を合成し、慣性フィルタで滑らかに追従
			Vector3 targetPos = {
				railPos.x + railRight.x * localOffX + railUp.x * localOffY + railFwd.x * localOffZ,
				railPos.y + railRight.y * localOffX + railUp.y * localOffY + railFwd.y * localOffZ,
				railPos.z + railRight.z * localOffX + railUp.z * localOffY + railFwd.z * localOffZ
			};
			if (!hasSmoothedPos_)
			{
				smoothedPos_ = targetPos;
				hasSmoothedPos_ = true;
			}
			else
			{
				smoothedPos_ = LerpVec(smoothedPos_, targetPos, kPosInertiaLerp);
			}
			ctx.position = smoothedPos_;

			// 慣性移動ベクトルと先読みレール方向をブレンドし、機首（Yaw/Pitch）を滑らかに角度補間
			Vector3 moveDir = railFwd;
			if (hasPrevFinalPos_)
			{
				Vector3 deltaPos = {
					smoothedPos_.x - prevFinalPos_.x,
					smoothedPos_.y - prevFinalPos_.y,
					smoothedPos_.z - prevFinalPos_.z
				};
				float lenSq = DotVec(deltaPos, deltaPos);
				if (lenSq > 0.0004f)
				{
					Vector3 velDir = NormalizeOrDefault(deltaPos, railFwd);
					moveDir = NormalizeOrDefault(LerpVec(velDir, railFwd, 0.30f), railFwd);
				}
			}
			prevFinalPos_ = smoothedPos_;
			hasPrevFinalPos_ = true;

			float targetYaw = std::atan2(moveDir.x, moveDir.z);
			float targetPitch = std::asin(std::clamp(-moveDir.y, -1.0f, 1.0f));
			auto lerpAngle = [](float cur, float target, float rate) {
				float diff = target - cur;
				while (diff > 3.14159265f) diff -= kTwoPi;
				while (diff < -3.14159265f) diff += kTwoPi;
				return cur + diff * rate;
			};
			if (!hasSmoothedRot_)
			{
				smoothedYaw_ = targetYaw;
				smoothedPitch_ = targetPitch;
				hasSmoothedRot_ = true;
			}
			else
			{
				smoothedYaw_ = lerpAngle(smoothedYaw_, targetYaw, kHeadingSmoothLerp);
				smoothedPitch_ = lerpAngle(smoothedPitch_, targetPitch, kHeadingSmoothLerp);
			}

			// カーブの旋回角速度バンク ＋ スタイル固有バンクを合成
			float curveBank = 0.0f;
			if (hasPrevYaw_)
			{
				float deltaYaw = smoothedYaw_ - prevYaw_;
				while (deltaYaw > 3.14159265f) deltaYaw -= kTwoPi;
				while (deltaYaw < -3.14159265f) deltaYaw += kTwoPi;
				float bankGain = (style_ == PathFlightStyle::kAssault) ? 28.0f : 22.0f;
				curveBank = std::clamp(-deltaYaw * bankGain, -kMaxBankAngle, kMaxBankAngle);
			}
			prevYaw_ = smoothedYaw_;
			hasPrevYaw_ = true;

			float targetBank = std::clamp(curveBank + extraBank, -1.25f, 1.25f);
			currentBank_ += (targetBank - currentBank_) * kBankLerp;

			if (ctx.object)
			{
				ctx.object->SetRotation({ smoothedPitch_, smoothedYaw_, currentBank_ + reactionRoll + extraExitRoll });
			}
		}

	private:
		PathFlightStyle style_ = PathFlightStyle::kStandard;
		bool hasPrevYaw_ = false;
		float prevYaw_ = 0.0f;
		float currentBank_ = 0.0f;
		bool hasPrevPlayerPos_ = false;
		Vector3 prevPlayerPos_{};
		bool hasPrevFinalPos_ = false;
		Vector3 prevFinalPos_{};
		bool hasSmoothedStep_ = false;
		float smoothedStepDist_ = 0.0f;
		bool hasSmoothedBasis_ = false;
		Vector3 smoothedRailRight_{ 1.0f, 0.0f, 0.0f };
		Vector3 smoothedRailUp_{ 0.0f, 1.0f, 0.0f };
		Vector3 smoothedRailFwd_{ 0.0f, 0.0f, 1.0f };
		bool hasSmoothedPos_ = false;
		Vector3 smoothedPos_{};
		bool hasSmoothedRot_ = false;
		float smoothedYaw_ = 0.0f;
		float smoothedPitch_ = 0.0f;
		float damageRollTimer_ = 0.0f;
		float damageRollSign_ = 1.0f;
		float evadeRollTimer_ = 0.0f;
		float evadeCooldown_ = 0.0f;
		float evadeSign_ = 1.0f;
		int evadeToggleCount_ = 0;
		float evadeOffsetX_ = 0.0f;
		float targetEvadeOffsetX_ = 0.0f;
	};

	class PatrolHorizontalBehavior final : public IEnemyBehavior
	{
	public:
		void Update(Context& ctx) override
		{
			float amp = (ctx.moveAmplitude > 0.0f) ? ctx.moveAmplitude : kDefaultPatrolHorizontalAmp;
			ctx.position.x = ctx.spawnPos.x + std::sin(ctx.activeTimer * ctx.moveSpeed * kWaveFreqScale) * amp;
			ctx.position.y = ctx.spawnPos.y;
			ctx.position.z = ctx.spawnPos.z;
			LookAtPlayer(ctx.object, ctx.position, ctx.playerWorldPos);
			if (ctx.position.z < ctx.cameraPos.z - kDespawnBehindCameraZ) ctx.isDead = true;
		}
	};

	class PatrolVerticalBehavior final : public IEnemyBehavior
	{
	public:
		void Update(Context& ctx) override
		{
			float amp = (ctx.moveAmplitude > 0.0f) ? ctx.moveAmplitude : kDefaultPatrolVerticalAmp;
			ctx.position.x = ctx.spawnPos.x;
			ctx.position.y = ctx.spawnPos.y + std::sin(ctx.activeTimer * ctx.moveSpeed * kWaveFreqScale) * amp;
			ctx.position.z = ctx.spawnPos.z;
			LookAtPlayer(ctx.object, ctx.position, ctx.playerWorldPos);
			if (ctx.position.z < ctx.cameraPos.z - kDespawnBehindCameraZ) ctx.isDead = true;
		}
	};

	class HoverShootBehavior final : public IEnemyBehavior
	{
	public:
		void Update(Context& ctx) override
		{
			float amp = (ctx.moveAmplitude > 0.0f) ? ctx.moveAmplitude : kDefaultHoverAmp;
			ctx.position.x = ctx.spawnPos.x + std::sin(ctx.activeTimer * kHoverFreqX) * (amp * kHoverAmpScaleX);
			ctx.position.y = ctx.spawnPos.y + std::sin(ctx.activeTimer * kHoverFreqY) * (amp * kHoverAmpScaleY);
			ctx.position.z = ctx.spawnPos.z;
			LookAtPlayer(ctx.object, ctx.position, ctx.playerWorldPos);
			if (ctx.position.z < ctx.cameraPos.z - kDespawnBehindCameraZ) ctx.isDead = true;
		}
	};

	class SinWaveBehavior final : public IEnemyBehavior
	{
	public:
		void Update(Context& ctx) override
		{
			float amp = (ctx.moveAmplitude > 0.0f) ? ctx.moveAmplitude : kDefaultSinWaveAmp;
			ctx.position.z -= ctx.moveSpeed * 0.5f * ctx.gameSpeed;
			ctx.position.x = ctx.spawnPos.x + std::sin(ctx.activeTimer * kWaveFreqScale) * amp;
			LookAtPlayer(ctx.object, ctx.position, ctx.playerWorldPos);
			if (ctx.position.z < ctx.cameraPos.z - kDespawnBehindCameraZ) ctx.isDead = true;
		}
	};

	class StraightBehavior final : public IEnemyBehavior
	{
	public:
		void Update(Context& ctx) override
		{
			ctx.position.z -= ctx.moveSpeed * kStraightSpeedScale * ctx.gameSpeed;
			LookAtPlayer(ctx.object, ctx.position, ctx.playerWorldPos);
			if (ctx.position.z < ctx.cameraPos.z - kDespawnBehindCameraZ) ctx.isDead = true;
		}
	};

	class TurretBehavior final : public IEnemyBehavior
	{
	public:
		void Update(Context& ctx) override
		{
			if (!ctx.object) return;
			Vector3 rot = ctx.object->GetRotation();
			Vector3 toPlayer = { ctx.playerWorldPos.x - ctx.position.x, ctx.playerWorldPos.y - ctx.position.y, ctx.playerWorldPos.z - ctx.position.z };
			float yaw = std::atan2(toPlayer.x, toPlayer.z);
			float distXZ = std::sqrt(toPlayer.x * toPlayer.x + toPlayer.z * toPlayer.z);
			float pitch = std::asin(std::clamp(-toPlayer.y / (std::max)(1.0f, std::sqrt(distXZ * distXZ + toPlayer.y * toPlayer.y)), -1.0f, 1.0f));
			rot.y += (yaw - rot.y) * kTurretAimLerp;
			rot.x += (pitch - rot.x) * kTurretAimLerp;
			ctx.object->SetRotation(rot);
			if (ctx.position.z < ctx.cameraPos.z - kDespawnBehindCameraZ) ctx.isDead = true;
		}
		bool ShouldClampHeight() const override { return false; }
	};

	class FallbackBehavior final : public IEnemyBehavior
	{
	public:
		void Update(Context& ctx) override
		{
			ctx.position.z -= ctx.moveSpeed * 0.5f * ctx.gameSpeed;
			if (ctx.object)
			{
				Vector3 toPlayer = { ctx.playerWorldPos.x - ctx.position.x, ctx.playerWorldPos.y - ctx.position.y, ctx.playerWorldPos.z - ctx.position.z };
				float yaw = std::atan2(toPlayer.x, toPlayer.z);
				ctx.object->SetRotation({ 0.0f, yaw, 0.0f });
			}
			if (ctx.position.z < ctx.cameraPos.z - 30.0f) ctx.isDead = true;
		}
	};

	// =========================================================================
	// スターフォックス流：完全ワールド空間・自律飛行の共通基底
	// ・カメラ／プレイヤーへの張り付きを一切行わず、配置地点(spawnPos)基準で自律飛行
	// ・両脇のビルや地面を貫通しないよう、進入・離脱は上空(+Y)を使い、横幅と最低高度を安全に制御
	// =========================================================================

	class StarFoxFlightBase : public IEnemyBehavior
	{
	public:
		bool ShouldClampHeight() const override { return false; } // 上空進入・離脱がmaxY天井に引っかからないよう解除（下限はCommitWorldOffsetで保護）
		float GetActivationDistance() const override { return 260.0f; } // 自機が近づいた編隊から順に上空から飛来

	protected:
		void EnsureInitialized(const Context& ctx)
		{
			if (initialized_) return;
			initialized_ = true;
			// 初回アクティブ時の進行軸（カメラ前方）をワールド空間の基準軸として固定（以後はカメラに追従しない）
			BuildCameraBasis(ctx.cameraForward, anchorRight_, anchorUp_, anchorForward_);
			Vector3 toSpawn = { ctx.spawnPos.x - ctx.cameraPos.x, ctx.spawnPos.y - ctx.cameraPos.y, ctx.spawnPos.z - ctx.cameraPos.z };
			sideSign_ = (DotVec(toSpawn, anchorRight_) >= 0.0f) ? 1.0f : -1.0f;
		}

		// 時間差トレイン用の実効経過秒数を計算（まだ出番前なら負値）
		float ComputeTrainSeconds(const Context& ctx) const
		{
			float speedMul = std::clamp((ctx.moveSpeed > 0.0f) ? ctx.moveSpeed : 1.0f, 0.4f, 2.5f);
			float delayFrames = static_cast<float>((std::max)(0, ctx.formationIndex)) * kTrainDelayFramesPerUnit;
			return ((ctx.activeTimer - delayFrames) / 60.0f) * speedMul;
		}

		// spawnPos基準のワールド空間オフセットを適用し、自律飛行の進行方向＆自動バンク姿勢を更新
		void CommitWorldOffset(Context& ctx, const Vector3& offsetFromSpawn, float extraRoll = 0.0f)
		{
			// 地面・低空障害物へ潜り込まないよう最低高度をガード
			float safeOffsetY = (std::max)(offsetFromSpawn.y, -2.0f);
			Vector3 newWorld = {
				ctx.spawnPos.x + anchorRight_.x * offsetFromSpawn.x + anchorUp_.x * safeOffsetY + anchorForward_.x * offsetFromSpawn.z,
				ctx.spawnPos.y + anchorRight_.y * offsetFromSpawn.x + anchorUp_.y * safeOffsetY + anchorForward_.y * offsetFromSpawn.z,
				ctx.spawnPos.z + anchorRight_.z * offsetFromSpawn.x + anchorUp_.z * safeOffsetY + anchorForward_.z * offsetFromSpawn.z
			};

			Vector3 deltaWorld = hasPrevWorld_
				? Vector3{ newWorld.x - prevWorld_.x, newWorld.y - prevWorld_.y, newWorld.z - prevWorld_.z }
				: Vector3{ -anchorForward_.x, -anchorForward_.y, -anchorForward_.z };
			prevWorld_ = newWorld;
			hasPrevWorld_ = true;

			ctx.position = newWorld;

			// 横方向の曲がり具合から自動バンク角を算出（進行方向を向いて本当に飛んでいる姿勢にする）
			float lateralSpeed = DotVec(deltaWorld, anchorRight_);
			ApplyFlightOrientation(ctx.object, deltaWorld, lateralSpeed * 2.4f, currentBank_, extraRoll);

			// カメラ後方へ完全に抜けたらデスポーン
			Vector3 relCam = { newWorld.x - ctx.cameraPos.x, newWorld.y - ctx.cameraPos.y, newWorld.z - ctx.cameraPos.z };
			if (DotVec(relCam, anchorForward_) < -kDespawnBehindCameraZ)
			{
				ctx.isDead = true;
			}
		}

		bool initialized_ = false;
		float sideSign_ = 1.0f;
		Vector3 anchorRight_ = { 1.0f, 0.0f, 0.0f };
		Vector3 anchorUp_ = { 0.0f, 1.0f, 0.0f };
		Vector3 anchorForward_ = { 0.0f, 0.0f, 1.0f };
		bool hasPrevWorld_ = false;
		Vector3 prevWorld_ = { 0.0f, 0.0f, 0.0f };
		float currentBank_ = 0.0f;
	};

	/// <summary>
	/// ① SF_REAR_OVERTAKE: 上空後方から配置地点へ降下進入→安全な通路内を自律前進飛行→上空へロール離脱
	/// </summary>
	class RearOvertakeBehavior final : public StarFoxFlightBase
	{
	public:
		void Update(Context& ctx) override
		{
			EnsureInitialized(ctx);

			float sec = ComputeTrainSeconds(ctx);
			float amp = std::clamp((ctx.moveAmplitude > 0.0f) ? ctx.moveAmplitude : 8.0f, 2.0f, 14.0f);

			if (sec < 0.0f)
			{
				CommitWorldOffset(ctx, { sideSign_ * (amp * 0.4f), 38.0f, -35.0f });
				return;
			}

			constexpr float kEntryDur = 0.90f;
			constexpr float kCruiseDur = 2.80f;
			constexpr float kExitDur = 1.00f;

			// 途切れず滑らかに飛び続ける軌道（秒速約55mで前方へ自律飛行）
			Vector3 pStart = { sideSign_ * (amp * 0.4f), 42.0f, -40.0f };
			Vector3 pMid = { sideSign_ * (amp * 0.2f), 12.0f, -12.0f };
			Vector3 pCruiseStart = { 0.0f, 3.0f, 0.0f };
			Vector3 pCruiseEnd = { 0.0f, 4.0f, 155.0f };
			Vector3 pExitMid = { -sideSign_ * (amp * 0.4f), 26.0f, 200.0f };
			Vector3 pExitEnd = { -sideSign_ * (amp * 0.8f), 68.0f, 250.0f };

			if (sec < kEntryDur)
			{
				float t = std::clamp(sec / kEntryDur, 0.0f, 1.0f);
				CommitWorldOffset(ctx, EvalQuadBezier(pStart, pMid, pCruiseStart, t));
			}
			else if (sec < kEntryDur + kCruiseDur)
			{
				float t = (sec - kEntryDur) / kCruiseDur;
				Vector3 base = LerpVec(pCruiseStart, pCruiseEnd, t);
				base.x += std::sin(t * kTwoPi) * (amp * 0.55f) * sideSign_;
				base.y += std::sin(t * 3.14159265f) * 3.0f;
				CommitWorldOffset(ctx, base);
			}
			else if (sec < kEntryDur + kCruiseDur + kExitDur)
			{
				float t = std::clamp((sec - kEntryDur - kCruiseDur) / kExitDur, 0.0f, 1.0f);
				CommitWorldOffset(ctx, EvalQuadBezier(pCruiseEnd, pExitMid, pExitEnd, t), sideSign_ * t * kTwoPi);
			}
			else
			{
				ctx.isDead = true;
			}
		}
	};

	/// <summary>
	/// ② SF_CROSS_SWEEP: 上空から斜めに降下しつつ配置地点を滑らかに横切り、上空へ引き上げ離脱（ビル貫通防止）
	/// </summary>
	class CrossSweepBehavior final : public StarFoxFlightBase
	{
	public:
		void Update(Context& ctx) override
		{
			EnsureInitialized(ctx);

			float sec = ComputeTrainSeconds(ctx);
			float amp = std::clamp((ctx.moveAmplitude > 0.0f) ? ctx.moveAmplitude : 10.0f, 2.0f, 14.0f);

			if (sec < 0.0f)
			{
				CommitWorldOffset(ctx, { sideSign_ * (amp * 0.85f), 40.0f, 45.0f });
				return;
			}

			constexpr float kEntryDur = 0.85f;
			constexpr float kSweepDur = 2.10f;
			constexpr float kExitDur = 0.95f;

			// 上空から降りて止まらずそのまま滑空しながら斜めに横切り、上空へ引き上げ離脱（秒速約50m）
			Vector3 pStart = { sideSign_ * (amp * 0.85f), 44.0f, 65.0f };
			Vector3 pEntryMid = { sideSign_ * (amp * 0.70f), 14.0f, 35.0f };
			Vector3 pSweepStart = { sideSign_ * (amp * 0.60f), 3.0f, 12.0f };
			Vector3 pSweepMid = { 0.0f, 2.0f, -42.0f };
			Vector3 pSweepEnd = { -sideSign_ * (amp * 0.60f), 4.0f, -95.0f };
			Vector3 pExitMid = { -sideSign_ * (amp * 0.75f), 26.0f, -128.0f };
			Vector3 pExitEnd = { -sideSign_ * (amp * 0.90f), 64.0f, -165.0f };

			if (sec < kEntryDur)
			{
				float t = std::clamp(sec / kEntryDur, 0.0f, 1.0f);
				CommitWorldOffset(ctx, EvalQuadBezier(pStart, pEntryMid, pSweepStart, t));
			}
			else if (sec < kEntryDur + kSweepDur)
			{
				float t = (sec - kEntryDur) / kSweepDur;
				CommitWorldOffset(ctx, EvalQuadBezier(pSweepStart, pSweepMid, pSweepEnd, t));
			}
			else if (sec < kEntryDur + kSweepDur + kExitDur)
			{
				float t = std::clamp((sec - kEntryDur - kSweepDur) / kExitDur, 0.0f, 1.0f);
				CommitWorldOffset(ctx, EvalQuadBezier(pSweepEnd, pExitMid, pExitEnd, t));
			}
			else
			{
				ctx.isDead = true;
			}
		}
	};

	/// <summary>
	/// ③ SF_TOP_DIVE: 配置地点の上空から急降下→低空を水平滑空しながら接近→上空へ急上昇離脱
	/// </summary>
	class TopDiveBehavior final : public StarFoxFlightBase
	{
	public:
		void Update(Context& ctx) override
		{
			EnsureInitialized(ctx);

			float sec = ComputeTrainSeconds(ctx);
			float amp = std::clamp((ctx.moveAmplitude > 0.0f) ? ctx.moveAmplitude : 8.0f, 2.0f, 12.0f);

			if (sec < 0.0f)
			{
				CommitWorldOffset(ctx, { 0.0f, 48.0f, 35.0f });
				return;
			}

			constexpr float kDiveDur = 0.85f;
			constexpr float kGlideDur = 2.00f;
			constexpr float kClimbDur = 0.95f;

			Vector3 pStart = { sideSign_ * (amp * 0.35f), 52.0f, 55.0f };
			Vector3 pDiveMid = { sideSign_ * (amp * 0.20f), 16.0f, 22.0f };
			Vector3 pGlideStart = { 0.0f, 2.5f, 0.0f };
			Vector3 pGlideEnd = { -sideSign_ * (amp * 0.35f), 2.5f, -110.0f };
			Vector3 pClimbMid = { -sideSign_ * (amp * 0.50f), 28.0f, -145.0f };
			Vector3 pClimbEnd = { -sideSign_ * (amp * 0.65f), 68.0f, -185.0f };

			if (sec < kDiveDur)
			{
				float t = std::clamp(sec / kDiveDur, 0.0f, 1.0f);
				CommitWorldOffset(ctx, EvalQuadBezier(pStart, pDiveMid, pGlideStart, t));
			}
			else if (sec < kDiveDur + kGlideDur)
			{
				float t = (sec - kDiveDur) / kGlideDur;
				Vector3 pos = LerpVec(pGlideStart, pGlideEnd, t);
				pos.x += std::sin(t * 3.14159265f) * (amp * 0.40f) * sideSign_;
				CommitWorldOffset(ctx, pos);
			}
			else if (sec < kDiveDur + kGlideDur + kClimbDur)
			{
				float t = std::clamp((sec - kDiveDur - kGlideDur) / kClimbDur, 0.0f, 1.0f);
				CommitWorldOffset(ctx, EvalQuadBezier(pGlideEnd, pClimbMid, pClimbEnd, t));
			}
			else
			{
				ctx.isDead = true;
			}
		}
	};

	/// <summary>
	/// ④ SF_ESCORT_WAVE: 上空から配置地点へ降下合流→通路内で穏やかにウェーブしながら自律前進→上空へロール離脱
	/// </summary>
	class EscortWaveBehavior final : public StarFoxFlightBase
	{
	public:
		void Update(Context& ctx) override
		{
			EnsureInitialized(ctx);

			float sec = ComputeTrainSeconds(ctx);
			float amp = std::clamp((ctx.moveAmplitude > 0.0f) ? ctx.moveAmplitude : 9.0f, 2.0f, 13.0f);

			if (sec < 0.0f)
			{
				CommitWorldOffset(ctx, { 0.0f, 36.0f, 20.0f });
				return;
			}

			constexpr float kEntryDur = 0.85f;
			constexpr float kWaveDur = 3.00f;
			constexpr float kExitDur = 1.00f;

			Vector3 pStart = { sideSign_ * (amp * 0.35f), 40.0f, -28.0f };
			Vector3 pMid = { sideSign_ * (amp * 0.20f), 14.0f, -10.0f };
			Vector3 pWaveStart = { 0.0f, 3.0f, 0.0f };
			Vector3 pWaveEnd = { 0.0f, 4.0f, 150.0f }; // 秒速50mで途切れずウェーブ自律前進
			Vector3 pExitEnd = { sideSign_ * (amp * 0.70f), 64.0f, 210.0f };

			if (sec < kEntryDur)
			{
				float t = std::clamp(sec / kEntryDur, 0.0f, 1.0f);
				CommitWorldOffset(ctx, EvalQuadBezier(pStart, pMid, pWaveStart, t));
			}
			else if (sec < kEntryDur + kWaveDur)
			{
				float t = (sec - kEntryDur) / kWaveDur;
				Vector3 pos = LerpVec(pWaveStart, pWaveEnd, t);
				pos.x += std::sin(t * kTwoPi * 1.5f) * (amp * 0.55f) * sideSign_;
				pos.y += std::sin(t * kTwoPi) * 2.5f;
				CommitWorldOffset(ctx, pos);
			}
			else if (sec < kEntryDur + kWaveDur + kExitDur)
			{
				float t = std::clamp((sec - kEntryDur - kWaveDur) / kExitDur, 0.0f, 1.0f);
				CommitWorldOffset(ctx, LerpVec(pWaveEnd, pExitEnd, t), -sideSign_ * t * kTwoPi);
			}
			else
			{
				ctx.isDead = true;
			}
		}
	};
} // namespace

std::unique_ptr<IEnemyBehavior> CreateEnemyBehavior(const std::string& behavior)
{
	if (behavior == "PATH") return std::make_unique<PathBehavior>(PathFlightStyle::kStandard);
	if (behavior == "PATH_SPREAD_BREAK") return std::make_unique<PathBehavior>(PathFlightStyle::kSpreadBreak);
	if (behavior == "PATH_ASSAULT") return std::make_unique<PathBehavior>(PathFlightStyle::kAssault);
	if (behavior == "PATH_SPIRAL") return std::make_unique<PathBehavior>(PathFlightStyle::kSpiral);
	if (behavior == "PATROL_H") return std::make_unique<PatrolHorizontalBehavior>();
	if (behavior == "PATROL_V") return std::make_unique<PatrolVerticalBehavior>();
	if (behavior == "HOVER_SHOOT" || behavior == "HOVER") return std::make_unique<HoverShootBehavior>();
	if (behavior == "SIN_WAVE") return std::make_unique<SinWaveBehavior>();
	if (behavior == "STRAIGHT") return std::make_unique<StraightBehavior>();
	if (behavior == "TURRET" || behavior == "STAY") return std::make_unique<TurretBehavior>();

	// スターフォックス流・カメラローカル曲線飛行4パターン
	if (behavior == "SF_REAR_OVERTAKE") return std::make_unique<RearOvertakeBehavior>();
	if (behavior == "SF_CROSS_SWEEP") return std::make_unique<CrossSweepBehavior>();
	if (behavior == "SF_TOP_DIVE") return std::make_unique<TopDiveBehavior>();
	if (behavior == "SF_ESCORT_WAVE") return std::make_unique<EscortWaveBehavior>();

	return std::make_unique<FallbackBehavior>();
}

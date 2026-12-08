#pragma once
#include "Particle.h"
#include <list>
#include <random>
#include <string>
#include <memory>

namespace KHEngine {


/**
 * @brief パーティクルの生成・更新・管理を行うクラス
 * 従来の ParticleEmitter と ParticleSystem を統合し、シンプルにしました。
 */
class ParticleEmitter
{
public:
    static constexpr uint32_t kMaxInstances = 1024;

    /// <summary>
    /// ParticleEmitterのコンストラクタ。
    /// </summary>
    ParticleEmitter();

    // 更新処理
    void Update(float dt);

    // インスタンシング用バッファの構築
    uint32_t FillInstancingBuffer(ParticleForGPU* outBuffer, uint32_t maxInstances,
        const Matrix4x4& viewMatrix, const Matrix4x4& projectionMatrix, const Matrix4x4& billboardMatrix);

    // 設定
    void SetParameter(const ParticleEmitterParameter& param) { parameter_ = param; }

    /// <summary>
    /// Parameterを取得する。
    /// </summary>
    /// <returns>取得したParameter。</returns>
    const ParticleEmitterParameter& GetParameter() const { return parameter_; }

    /// <summary>
    /// テクスチャ名前を設定する。
    /// </summary>
    /// <param name="name">名前</param>
    void SetTextureName(const std::string& name) { textureName_ = name; }

    /// <summary>
    /// テクスチャ名前を取得する。
    /// </summary>
    /// <returns>取得したテクスチャ名前。</returns>
    const std::string& GetTextureName() const { return textureName_; }

    /// <summary>
    /// Blendモードを設定する。
    /// </summary>
    /// <param name="mode">mode</param>
    void SetBlendMode(BlendMode mode) { blendMode_ = mode; }

    /// <summary>
    /// Blendモードを取得する。
    /// </summary>
    /// <returns>取得したBlendモード。</returns>
    BlendMode GetBlendMode() const { return blendMode_; }

    /// <summary>
    /// 位置を設定する。
    /// </summary>
    /// <param name="pos">座標</param>
    void SetPosition(const Vector3& pos) { position_ = pos; }

    /// <summary>
    /// UseBillboardを設定する。
    /// </summary>
    /// <param name="use">use</param>
    void SetUseBillboard(bool use) { useBillboard_ = use; }
    
    // 親行列設定（親子関係の構築）
    void SetParentMatrix(const Matrix4x4* parentMatrix) { parentMatrix_ = parentMatrix; }

    /// <summary>
    /// Parent行列を取得する。
    /// </summary>
    /// <returns>取得したParent行列。</returns>
    const Matrix4x4* GetParentMatrix() const { return parentMatrix_; }

    // パーティクルのクリア
    void Clear() { particles_.clear(); }

    // 既存パーティクルの座標を一括オフセット（ループ座標リセット時の位置同期用）
    void OffsetParticles(const Vector3& offset)
    {
        for (auto& p : particles_)
        {
            p.transform.translate += offset;
        }
    }

    // フィールド設定
    void SetAccelerationField(const AccelerationField& field) { accelField_ = field; }

    // 直接パーティクルを追加（バースト生成など）
    void Emit(uint32_t count);

    // --- プリセット（エフェクトの Primitive） ---
    
    // 炎
    static ParticleEmitterParameter CreateFirePreset();
    // 雪
    static ParticleEmitterParameter CreateSnowPreset();
    // 爆発
    static ParticleEmitterParameter CreateExplosionPreset();
    // スラッシュ（画像のような細長いヒットエフェクト）
    static ParticleEmitterParameter CreateSlashPreset();

    /// <summary>
    /// リングプリセットの生成を行う。
    /// </summary>
    /// <returns>処理結果の戻り値。</returns>
    static ParticleEmitterParameter CreateRingPreset();
    // シリンダー (オーラなど)
    static ParticleEmitterParameter CreateCylinderPreset();
    // 互換性用（Slash と同じ）
    static ParticleEmitterParameter CreateCirclePreset() { return CreateSlashPreset(); }

private:
    // 単体生成
    Particle MakeNewParticle();

    // メンバ変数
    std::list<Particle> particles_;
    ParticleEmitterParameter parameter_;
    AccelerationField accelField_;
    
    Vector3 position_ = { 0, 0, 0 };
    std::string textureName_ = "white";
    BlendMode blendMode_ = BlendMode::kAlpha;
    bool useBillboard_ = true;
    const Matrix4x4* parentMatrix_ = nullptr;

    float frequencyTimer_ = 0.0f;
    std::mt19937 randomEngine_;
};

} // namespace KHEngine

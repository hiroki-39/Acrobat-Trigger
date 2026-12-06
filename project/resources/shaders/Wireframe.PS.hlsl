#include "Object3d.hlsli"

#define float32_t4 float4
#define float32_t3 float3
#define float32_t4x4 float4x4
#define int32_t int

struct Material
{
    float32_t4 color;
    int32_t enableLighting;
    float32_t3 padding0;
    float32_t4x4 uvTransform;
    int32_t selectLightings;
    float shininess;
    float environmentCoefficient;
    float fresnelF0;
    float32_t3 specularColor;
};

ConstantBuffer<Material> gMaterial : register(b0);

struct PixelShaderOutput
{
    float32_t4 color : SV_TARGET0;
};

PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;

    // 翼の部分崩壊ワイヤーフレームマスク（gMaterial.fresnelF0 > 1.01f のときのみ有効。デフォルト0.04と完全分離）
    // 装甲がまだ残っている根元側ではワイヤーフレームを隠し、崩壊して剥がれた先端側だけクッキリ露出させる
    if (gMaterial.fresnelF0 > 1.01f)
    {
        float wingDecay = saturate(gMaterial.fresnelF0 - 1.0f);
        float tipRatio = saturate((abs(input.localPosition.x) - 1.05f) / 2.59f);
        float3 blockCell = floor(input.localPosition * 4.8f);
        float blockNoise = frac(sin(dot(blockCell, float32_t3(12.9898f, 78.233f, 45.164f))) * 43758.5453f);
        float decayMetric = tipRatio + (blockNoise - 0.5f) * 0.24f;
        // 装甲の剥がれ境界よりわずかに根元側(0.05)からワイヤーが見え始めるようにして継ぎ目を自然に接続
        float wireStart = lerp(0.96f, 0.36f, wingDecay) - 0.05f;
        if (decayMetric < wireStart)
        {
            discard;
        }
    }
    
    // マテリアルカラーが白（デフォルト）の場合は鮮やかな蛍光グリーンで発光表示
    // マテリアルカラーが指定されている場合（コライダーの水色や残像・破損警告ワイヤーなど）はその色を採用
    float3 col = gMaterial.color.rgb;
    float alpha = gMaterial.color.a;
    if (col.r > 0.85f && col.g > 0.85f && col.b > 0.85f)
    {
        output.color = float32_t4(0.1f, 1.0f, 0.35f, alpha); // 鮮やかな蛍光ライムグリーン
    }
    else
    {
        output.color = float32_t4(col, alpha);
    }
    
    return output;
}

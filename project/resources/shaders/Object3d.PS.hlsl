#include "Object3d.hlsli"
#define float32_t4 float4
#define float32_t4x4 float4x4
#define int32_t int
#define float32_t float

struct Material
{
    float32_t4 color;
    int32_t enableLighting;
    float32_t3 padding0;
    float32_t4x4 uvTransform;
    int32_t selectLightings;
    float32_t shininess;
    float32_t environmentCoefficient;
    float32_t fresnelF0;
    float32_t3 specularColor;
};

struct DirectionlLight
{
    float32_t4 color;
    float32_t3 direction;
    float intensity;
};

struct PointLight
{
    float32_t4 color;
    float32_t3 direction;
    float intensity;
    float radius;
    float decry;
};

struct SpotLight
{
    float32_t4 color;
    float32_t3 position;
    float32_t intensity;
    float32_t3 direction;
    float32_t distance;
    float32_t decay;
    float32_t cosAngle;
    float32_t padding[2];
};

struct Camera
{
   float32_t3 worldPosition;
};

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<DirectionlLight> gDirectionlLight : register(b1);
ConstantBuffer<Camera> gCamera : register(b2);
ConstantBuffer<PointLight> gPointLight : register(b3);
ConstantBuffer<SpotLight> gSpotLight : register(b4);

Texture2D<float32_t4> gTexture : register(t0);
TextureCube<float32_t4> gEnvironmentMap : register(t1);
SamplerState gSampler : register(s0);

struct PixelShaderOutput
{
    float32_t4 color : SV_TARGET0;
};

PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;
    float4 transformedUV = mul(float32_t4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float32_t4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);
    
    float32_t3 normal = normalize(input.normal);
    float32_t3 toEye = normalize(gCamera.worldPosition - input.worldPosition);

    float32_t3 reflectLight = reflect(gDirectionlLight.direction, normal);
    float RdotE = dot(reflectLight, toEye);
    
    float32_t3 halfVector = normalize(-gDirectionlLight.direction + toEye);
    float NdotH = dot(normal, halfVector);
    float specularPow = pow(saturate(NdotH), gMaterial.shininess);
    
    float cos;
    float NdotL;
    
    switch (gMaterial.selectLightings)
    {
        case 0:
            output.color = gMaterial.color * textureColor;
            break;
        case 1:
            cos = saturate(dot(normal, -gDirectionlLight.direction));
            output.color.rgb = gMaterial.color.rgb * textureColor.rgb * gDirectionlLight.color.rgb * cos * gDirectionlLight.intensity;
            output.color.a = gMaterial.color.a * textureColor.a;
            break;
        case 2:
            NdotL = dot(normal, -gDirectionlLight.direction);
            cos = pow(NdotL * 0.5f + 0.5f, 2.0f);
            output.color.rgb = gMaterial.color.rgb * textureColor.rgb * gDirectionlLight.color.rgb * cos * gDirectionlLight.intensity;
            output.color.a = gMaterial.color.a * textureColor.a;
            break;
       
        case 3:
            NdotL = dot(normal, -gDirectionlLight.direction);
            cos = pow(NdotL * 0.5f + 0.5f, 2.0f);
            {
                float32_t3 ambient = gMaterial.color.rgb * textureColor.rgb * 0.2f; // 環境光を追加
                float32_t3 diffuse = gMaterial.color.rgb * textureColor.rgb * gDirectionlLight.color.rgb * cos * gDirectionlLight.intensity;
                float32_t3 specular = gDirectionlLight.color.rgb * gDirectionlLight.intensity * specularPow * float32_t3(1.0f, 1.0f, 1.0f);
                output.color.rgb = ambient + diffuse + specular;
                output.color.a = gMaterial.color.a * textureColor.a;
            }
            break;
        case 4:
            {
                // DirectionalLight
                float32_t3 diffuseDirectionalLight = {0,0,0};
                float32_t3 specularDirectionalLight = {0,0,0};
                if (gDirectionlLight.intensity > 0.0f)
                {
                    NdotL = dot(normal, -gDirectionlLight.direction);
                    cos = pow(NdotL * 0.5f + 0.5f, 2.0f);
                    diffuseDirectionalLight = gMaterial.color.rgb * textureColor.rgb * gDirectionlLight.color.rgb * cos * gDirectionlLight.intensity;
                    specularDirectionalLight = gDirectionlLight.color.rgb * gDirectionlLight.intensity * specularPow * float32_t3(1.0f, 1.0f, 1.0f);
                }
                
                // ===== PointLight =====
                float32_t3 diffusePointLight = {0,0,0};
                float32_t3 specularPointLight = {0,0,0};
                float32_t distance = length(gPointLight.direction - input.worldPosition);
                
                if (gPointLight.intensity > 0.0f && distance <= gPointLight.radius)
                {
                    float32_t3 pointLightDirection = normalize(input.worldPosition - gPointLight.direction);
                    float32_t factor = pow(saturate(-distance / gPointLight.radius + 1.0), gPointLight.decry);
                    
                    // Diffuse
                    float NdotL_Point = dot(normal, -pointLightDirection);
                    float cosPoint = pow(NdotL_Point * 0.5f + 0.5f, 2.0f);
                    diffusePointLight = gMaterial.color.rgb * textureColor.rgb * gPointLight.color.rgb * cosPoint * gPointLight.intensity * factor;

                    // Blinn-Phong Specular
                    float32_t3 halfVectorPoint = normalize(-pointLightDirection + toEye);
                    float NdotH_Point = dot(normal, halfVectorPoint);
                    float specularPowPoint = pow(saturate(NdotH_Point), gMaterial.shininess);
                    specularPointLight = gPointLight.color.rgb * gPointLight.intensity * specularPowPoint * float32_t3(1.0f, 1.0f, 1.0f) * factor;
                }

                // ===== 全部足す =====
                output.color.rgb = diffuseDirectionalLight + specularDirectionalLight + diffusePointLight + specularPointLight;
                output.color.a = gMaterial.color.a * textureColor.a;
            }
            break;
        case 5:
            {
             // ===== SpotLight =====
                float32_t3 diffuseSpotLight = {0,0,0};
                float32_t3 specularSpotLight = {0,0,0};
                float32_t distance = length(gSpotLight.position - input.worldPosition);
                
                if (gSpotLight.intensity > 0.0f && distance <= gSpotLight.distance)
                {
                    // 表面 → 光源方向
                    float32_t3 spotLightDirection = normalize(input.worldPosition - gSpotLight.position);
                    float32_t attenuation = pow(saturate(-distance / gSpotLight.distance + 1.0f), gSpotLight.decay);

                    // 角度（Falloff）
                    float cosAngle = dot(spotLightDirection, gSpotLight.direction);
                    float falloffFactor = saturate((cosAngle - gSpotLight.cosAngle) / (1.0f - gSpotLight.cosAngle));

                    if (falloffFactor > 0.0f)
                    {
                        // ===== Diffuse =====
                        float NdotL = dot(normal, -spotLightDirection);
                        float cosDiffuse = pow(NdotL * 0.5f + 0.5f, 2.0f);
                        diffuseSpotLight = gMaterial.color.rgb * textureColor.rgb * gSpotLight.color.rgb * cosDiffuse * gSpotLight.intensity * attenuation * falloffFactor;

                        // ===== Specular (Blinn-Phong) =====
                        float32_t3 halfVector = normalize(-spotLightDirection + toEye);
                        float NdotH = dot(normal, halfVector);
                        float specularPow = pow(saturate(NdotH), gMaterial.shininess);
                        specularSpotLight = gSpotLight.color.rgb * gSpotLight.intensity * specularPow * float32_t3(1.0f, 1.0f, 1.0f) * attenuation * falloffFactor;
                    }
                }

                // ===== 出力 =====
                output.color.rgb = diffuseSpotLight + specularSpotLight;
                output.color.a = gMaterial.color.a * textureColor.a;
            }
            break;
        case 6:
            {
                // ===== ビーム・高エネルギー発光（ホワイトハイライト + 高輝度ネオンプラズマ） =====
                // 両面・全角度から中心軸付近に鋭い光芯が入るように abs を取る
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                
                // コア（超高エネルギーハイライト）：中心線を太く力強く白熱させる
                float32_t core = pow(NdotV, 2.5f);
                
                // リム（輪郭のプラズマ膜）：輪郭部に鮮やかなネオン光をまとう
                float32_t rim = pow(1.0f - NdotV, 1.8f);
                
                // ベースとなるネオンカラー
                float32_t3 baseColor = gMaterial.color.rgb;
                
                // 中心線は純白に近く白熱、外周は鮮烈なネオンカラーをブースト発光
                float32_t3 glowColor = lerp(baseColor * 1.45f, float32_t3(1.0f, 1.0f, 1.0f), core * 0.88f);
                glowColor += baseColor * (rim * 0.95f);
                glowColor *= 1.55f;
                
                output.color.rgb = glowColor * textureColor.rgb;
                output.color.a = gMaterial.color.a * textureColor.a;
            }
            break;
        case 7:
            {
                // ===== スターフォックス風 サイバー仮想空間（ホログラム都市・デジタルグリッド地面） =====
                float32_t3 wp = input.worldPosition;
                float32_t dist = length(wp - gCamera.worldPosition);

                // カメラからの奥行きに応じた地平線エメラルドフォグ（遠方のビルがシルエット化して光に溶ける）
                float32_t fogFactor = saturate((dist - 120.0f) / 780.0f);

                // 視線と法線によるホログラム・リム発光（建物のエッジや輪郭がシアンに透けて光る）
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                float32_t rim = pow(1.0f - NdotV, 2.2f);

                // 地面判定（水平かつ高度が低いフラットフロアのみ。傾斜のある山のふもとは山岳として等高線描画）
                bool isGroundSurface = (normal.y > 0.96f && wp.y < 2.0f);

                float32_t3 holoColor = float32_t3(0.0f, 0.0f, 0.0f);
                float wireFrameMesh = 0.0f;
                float cleanWireMesh = 0.0f;

                if (isGroundSurface)
                {
                    // --- 1. 仮想空間の地面（ダークティール面 ＋ サイバーグリッド ＆ 滑走路ドット列） ---
                    float32_t3 groundBase = float32_t3(0.015f, 0.14f, 0.16f);

                    // メイングリッド（20m間隔の鋭いエメラルドライン）
                    float2 gMain = abs(frac(wp.xz / 20.0f - 0.5f) - 0.5f) / max(fwidth(wp.xz / 20.0f), 0.001f);
                    float mainLine = 1.0f - saturate(min(gMain.x, gMain.y));

                    // サブグリッド（5m間隔の繊細なデジタルメッシュ）
                    float2 gSub = abs(frac(wp.xz / 5.0f - 0.5f) - 0.5f) / max(fwidth(wp.xz / 5.0f), 0.001f);
                    float subLine = (1.0f - saturate(min(gSub.x, gSub.y))) * 0.35f;

                    wireFrameMesh = saturate(mainLine * 0.9f + subLine);

                    // [Clean Wireframe Mesh for Terrain Ground]
                    float2 gClean = abs(frac(wp.xz / 20.0f - 0.5f) - 0.5f) / max(fwidth(wp.xz / 20.0f), 0.0005f);
                    float cleanLineMain = saturate(2.2f - min(gClean.x, gClean.y));
                    float2 gCleanSub = abs(frac(wp.xz / 5.0f - 0.5f) - 0.5f) / max(fwidth(wp.xz / 5.0f), 0.0005f);
                    float cleanLineSub = saturate(1.4f - min(gCleanSub.x, gCleanSub.y)) * 0.40f;
                    cleanWireMesh = saturate(cleanLineMain + cleanLineSub) * smoothstep(750.0f, 150.0f, dist);

                    // 進行方向（Z軸）へ伸びる滑走路ガイドライン＆発光ドット列
                    float32_t runwayMask = smoothstep(2.2f, 0.2f, abs(frac(wp.x / 28.0f + 0.5f) - 0.5f) * 28.0f);
                    // 中央の列（X=0付近）のみをピンポイントで除外するマスク（左右端 X=±28m はそのまま維持）
                    float32_t centerMask = smoothstep(5.0f, 15.0f, abs(wp.x));
                    float32_t dotPattern = smoothstep(0.35f, 0.75f, sin(wp.z * 1.8f)) * smoothstep(280.0f, 30.0f, dist);
                    float32_t guideDots = runwayMask * dotPattern * centerMask * 0.85f;

                    // 遠方でグリッドのジャギーを抑えつつ美しい光面に収束
                    float32_t gridFade = smoothstep(550.0f, 60.0f, dist);
                    float32_t totalGrid = wireFrameMesh * gridFade;

                    float32_t3 neonCyan = float32_t3(0.20f, 0.98f, 0.88f);
                    float32_t3 brightWhiteCyan = float32_t3(0.65f, 1.0f, 0.96f);

                    holoColor = groundBase + neonCyan * totalGrid * 0.75f + brightWhiteCyan * guideDots;
                }
                else
                {
                    // --- 2. 仮想空間のビル群・橋・山岳（半透明感あるホログラムシルエット ＋ デジタル階層ライン） ---
                    // 高さに応じたグラデーション（根元はエメラルドの光、上層はクールなディープシアン）
                    float32_t heightGrad = saturate(wp.y / 65.0f);
                    float32_t3 bldgBase = lerp(float32_t3(0.03f, 0.24f, 0.27f), float32_t3(0.02f, 0.11f, 0.18f), heightGrad);

                    // 水平方向のホログラムスキャンライン（4m間隔の等高線・フロアライン）
                    float32_t hScan = pow(saturate(sin(wp.y * 1.6f) * 0.5f + 0.5f), 6.0f) * 0.45f;

                    // 垂直方向のエッジ・グリッドライン（建物の立体的なワイヤーフレーム感）
                    // ※山の斜面では垂直グリッドを抑え、等高線（hScan）を主役にして山の起伏を綺麗に表現
                    float2 vGrid = abs(frac(wp.xz / 8.0f - 0.5f) - 0.5f) / max(fwidth(wp.xz / 8.0f), 0.001f);
                    float vLine = (1.0f - saturate(min(vGrid.x, vGrid.y))) * smoothstep(450.0f, 80.0f, dist) * 0.40f;
                    float wallFactor = saturate(1.0f - saturate(normal.y) * 1.5f);

                    wireFrameMesh = saturate(hScan + vLine * wallFactor);

                    // [Clean Wireframe Skeleton for Buildings and Structures]
                    float2 bldgXZ = abs(frac(wp.xz / 8.0f - 0.5f) - 0.5f) / max(fwidth(wp.xz / 8.0f), 0.0005f);
                    float vWire = saturate(2.2f - min(bldgXZ.x, bldgXZ.y));

                    float bldgY = abs(frac(wp.y / 6.0f - 0.5f) - 0.5f) / max(fwidth(wp.y / 6.0f), 0.0005f);
                    float hWire = saturate(2.2f - bldgY);

                    // Normal discontinuity edge
                    float3 dNormal = fwidth(normal);
                    float sharpEdge = saturate(length(dNormal) * 4.0f);

                    float wireStructure = saturate(max(max(vWire, hWire), sharpEdge));
                    cleanWireMesh = wireStructure * smoothstep(800.0f, 150.0f, dist);

                    // 法線による面ごとの明暗コントラスト（ホログラムの多面体らしさ）
                    float32_t faceShade = 0.65f + 0.35f * abs(normal.x - normal.z * 0.5f);

                    float32_t3 rimNeon = float32_t3(0.28f, 1.0f, 0.92f) * (rim * 0.95f);
                    float32_t3 lineNeon = float32_t3(0.18f, 0.92f, 0.84f) * (hScan + vLine * wallFactor);

                    holoColor = bldgBase * faceShade + rimNeon + lineNeon;

                    // 地上付近（Y=0〜8m）の接地部が地平線の光と溶け合うボトムグロー
                    float32_t bottomGlow = exp(-max(0.0f, wp.y - 1.0f) * 0.16f);
                    holoColor += float32_t3(0.15f, 0.85f, 0.78f) * (bottomGlow * 0.32f);
                }

                // 遠方の地平線エメラルドグローへ美しくフェード（画像の奥のビル群が光の中に浮かぶ表現）
                float32_t3 horizonFogColor = float32_t3(0.12f, 0.72f, 0.68f);
                output.color.rgb = lerp(holoColor, horizonFogColor, fogFactor * 0.68f);
                output.color.a = 1.0f;

                // ===== 仮想空間マテリアライズ・スキャンウェーブ（地形形成演出） =====
                // gMaterial.color.a が 1.0 未満のとき、2段階の光の波が奔り、世界が形成される！
                // 段階 1: 完全な虚空（何もない） -> 先行波によりワイヤーフレームが形成される
                // 段階 2: 後続のスキャン波によりワイヤーフレームにテクスチャ（面）が張られて実体化する
                if (gMaterial.color.a < 0.999f)
                {
                    float materializeProgress = saturate(gMaterial.color.a); // 0.0 -> 1.0

                    // 1. Advance Wireframe Construction Wave
                    float wireT = saturate(materializeProgress * 1.82f);
                    float scanDistWire = lerp(-40.0f, 980.0f, wireT);

                    // 2. Trailing Solid Texture Scan Wave
                    float solidT = saturate((materializeProgress - 0.54f) / 0.46f);
                    float scanDistSolid = lerp(-60.0f, 850.0f, solidT);

                    float zDist = wp.z - gCamera.worldPosition.z;
                    float heightDelay = max(0.0f, wp.y) * 1.5f;
                    float scanCoord = zDist + heightDelay;

                    // [Stage 1: Void]
                    if (scanCoord > scanDistWire)
                    {
                        discard;
                    }

                    // [Stage 2: Pure Wireframe Construction Phase (No black solid surfaces!)]
                    if (scanCoord > scanDistSolid)
                    {
                        // 1. Advance construction laser wave
                        float wireFrontDelta = abs(scanCoord - scanDistWire);
                        float wireFrontPulse = smoothstep(28.0f, 0.0f, wireFrontDelta);

                        // Discard all solid faces completely so no black occlusion blocks the background!
                        if (cleanWireMesh < 0.05f && wireFrontPulse < 0.12f)
                        {
                            discard;
                        }

                        // 2. Vertical rising beam on building columns
                        float beamRise = frac(wp.y * 0.08f - materializeProgress * 6.0f);
                        float beamPulse = pow(beamRise, 4.0f) * (isGroundSurface ? 0.0f : 1.0f);

                        // 3. Photon pulse running along grid lines
                        float gridPulse = sin(wp.z * 0.25f - materializeProgress * 30.0f) * 0.5f + 0.5f;
                        float runningLight = pow(gridPulse, 3.0f);

                        // 4. Wireframe energy boost
                        float wireAge = saturate((scanDistWire - scanCoord) / 120.0f);
                        float energyBoost = lerp(3.0f, 1.4f, wireAge);

                        // Wireframe skeleton (Emerald green for ground, cyber cyan for buildings)
                        float32_t3 wireBaseColor = isGroundSurface ? float32_t3(0.08f, 1.0f, 0.72f) : float32_t3(0.12f, 0.95f, 1.0f);
                        float32_t3 wireColor = wireBaseColor * (cleanWireMesh * energyBoost);
                        wireColor += float32_t3(0.25f, 1.0f, 0.95f) * (cleanWireMesh * runningLight * 1.8f);
                        wireColor += float32_t3(0.15f, 1.0f, 0.70f) * (cleanWireMesh * beamPulse * 2.5f);

                        // Frontier laser wave (Vibrant electric cyan-emerald)
                        float32_t3 frontLaser = float32_t3(0.30f, 1.0f, 0.90f) * (wireFrontPulse * 4.0f);

                        output.color.rgb = wireColor + frontLaser;
                        output.color.a = 1.0f;
                    }
                    else
                    {
                        // [Stage 3: Solid Dissolve Transition Phase]
                        float solidDelta = scanDistSolid - scanCoord;
                        const float kSolidBandWidth = 32.0f;

                        // Laser frontier edge
                        float frontPulse = smoothstep(16.0f, 0.0f, abs(scanCoord - scanDistSolid));
                        float scanStripe = sin(scanCoord * 1.8f) * 0.5f + 0.5f;
                        float32_t3 frontGlow = float32_t3(0.22f, 0.98f, 0.92f) * (frontPulse * (3.0f + scanStripe * 1.5f));

                        if (solidDelta < kSolidBandWidth)
                        {
                            float32_t3 buildBlock = floor(wp.xyz * 0.45f);
                            float blockSeed = frac(sin(dot(buildBlock, float32_t3(12.9898f, 78.233f, 45.164f))) * 43758.5453f);
                            float buildProgress = solidDelta / kSolidBandWidth;

                            // Unmaterialized blocks: completely discard faces, wire only!
                            if (buildProgress < blockSeed)
                            {
                                if (cleanWireMesh < 0.05f && frontPulse < 0.12f)
                                {
                                    discard;
                                }
                                float32_t3 activeWire = (isGroundSurface ? float32_t3(0.08f, 1.0f, 0.72f) : float32_t3(0.15f, 0.95f, 1.0f)) * saturate(cleanWireMesh * 2.6f);
                                output.color.rgb = activeWire + frontGlow;
                                output.color.a = 1.0f;
                            }
                            else
                            {
                                float blockEdge = saturate(1.0f - abs(buildProgress - blockSeed) * 10.0f);
                                float32_t3 blockFlash = float32_t3(0.30f, 1.0f, 0.78f) * (blockEdge * 3.0f);

                                float trailPulse = exp(-solidDelta * 0.08f) * saturate(wireFrameMesh * 1.5f + 0.15f);
                                float32_t3 trailGlow = float32_t3(0.12f, 0.98f, 0.75f) * (trailPulse * 2.2f);

                                output.color.rgb = output.color.rgb + frontGlow + blockFlash + trailGlow;
                            }
                        }
                        else
                        {
                            output.color.rgb = output.color.rgb;
                        }
                    }
                }
            }
            break;
        case 8:
            {
                // ===== スターフォックス風 サイバー仮想空間 自機（ホログラム装甲・ネオンパネル・ポリゴン消滅ディゾルブ） =====
                float32_t3 wp = input.worldPosition;
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                // 輪郭のエメラルド／シアンのネオンリム発光
                float32_t rim = pow(1.0f - NdotV, 2.2f);

                // 基本装甲カラー：ハイテクなサイバーディープティール＆ネイビー
                float32_t3 cyberHull = float32_t3(0.04f, 0.20f, 0.26f);
                // 上面・側面の立体的な陰影
                float32_t shade = 0.55f + 0.45f * saturate(dot(normal, float32_t3(0.0f, 1.0f, 0.4f)));

                // 鮮やかなネオンシアン＆エメラルドの発光色
                float32_t3 neonCyan = float32_t3(0.20f, 1.0f, 0.90f);
                float32_t3 neonEmerald = float32_t3(0.05f, 0.95f, 0.72f);

                // 輪郭ネオンリム発光
                float32_t3 rimLight = neonCyan * (rim * 1.5f);

                // 機体表面の幾何学デジタルスキャンライン＆ワイヤーフレーム
                float2 uvMesh = abs(frac(input.texcoord * 18.0f - 0.5f) - 0.5f);
                float wireLine = (1.0f - saturate(min(uvMesh.x, uvMesh.y) * 12.0f)) * 0.45f;
                // 機体を流れるエナジーパルス（奥から手前へ走る光の波）
                float pulse = pow(saturate(sin(wp.z * 1.4f - wp.y * 2.5f) * 0.5f + 0.5f), 7.0f) * 0.60f;

                float32_t3 shipGlow = (cyberHull * shade) + rimLight + (neonEmerald * wireLine) + (neonCyan * pulse);

                // 【点火・結合時の強烈フラッシュ発光ブースト】：
                // gMaterial.color.rgb が 1.0 を超えているオーバーブースト時、エッジとコアを白熱超発光！
                float maxCol = max(gMaterial.color.r, max(gMaterial.color.g, gMaterial.color.b));
                if (maxCol > 1.05f)
                {
                    float flashIntensity = maxCol - 1.0f;
                    float32_t3 whiteCoreFlash = float32_t3(0.92f, 1.0f, 1.0f) * (flashIntensity * (rim * 3.5f + pulse * 2.5f + 1.2f));
                    shipGlow += whiteCoreFlash;
                }

                output.color.rgb = shipGlow * gMaterial.color.rgb;
                output.color.a = 1.0f;

                // ===== 翼破損時の先端デジタル崩壊（根元側は装甲を残し、先端側だけ剥がしてワイヤーフレームを露出） =====
                // gMaterial.fresnelF0: 1.01以上でのみ有効（通常のデフォルト0.04と完全分離）
                //   wingDecay = fresnelF0 - 1.0 (0.35=1回目損傷で先端が欠け始め, 1.0=破損で先端約60%が崩壊)
                // gMaterial.shininess: グリッチ時間位相
                if (gMaterial.fresnelF0 > 1.01f)
                {
                    float wingDecay = saturate(gMaterial.fresnelF0 - 1.0f);
                    float glitchTime = gMaterial.shininess;

                    // 翼ローカルX座標: 根元(|X|<=1.05) -> 0.0、先端(|X|>=3.64) -> 1.0
                    float absX = abs(input.localPosition.x);
                    float tipRatio = saturate((absX - 1.05f) / 2.59f);

                    // モデル空間ベースのデジタルブロックノイズでギザギザした剥がれ境界を生成
                    float3 blockCell = floor(input.localPosition * 4.8f);
                    float blockNoise = frac(sin(dot(blockCell, float32_t3(12.9898f, 78.233f, 45.164f))) * 43758.5453f);
                    float timeTick = floor(glitchTime * 10.0f);
                    float flicker = frac(sin(dot(blockCell.xz, float2(39.346f, 11.135f)) + timeTick * 0.43f) * 24634.6345f);

                    // 根元から先端への崩壊判定値（先端ほど大きく、ブロックごとにランダムにギザつく）
                    float decayMetric = tipRatio + (blockNoise - 0.5f) * 0.24f + (flicker > 0.86f ? 0.07f : 0.0f);
                    // 崩壊境界しきい値: 1回目損傷では先端寄り(0.75)、2回目破損では中ほど(0.36)から先端側が崩壊
                    float cutoff = lerp(0.96f, 0.36f, wingDecay);

                    if (decayMetric > cutoff)
                    {
                        discard;
                    }

                    // 装甲が剥がれた境界エッジ（焼け目）を高輝度ネオンオレンジ〜レッドで発光させる
                    float edgeDist = cutoff - decayMetric;
                    if (edgeDist < 0.16f)
                    {
                        float edgeFactor = saturate(1.0f - edgeDist / 0.16f);
                        float hotCore = pow(edgeFactor, 3.0f);
                        float32_t3 burnOrange = float32_t3(1.0f, 0.42f, 0.06f);
                        float32_t3 burnRed    = float32_t3(1.0f, 0.12f, 0.18f);
                        float32_t3 burnWhite  = float32_t3(1.0f, 0.92f, 0.65f);
                        output.color.rgb = lerp(output.color.rgb, burnOrange * 1.4f, edgeFactor * 0.65f);
                        output.color.rgb += lerp(burnRed, burnOrange, blockNoise) * (edgeFactor * 2.2f) + burnWhite * (hotCore * 2.4f);
                    }
                }

                // ===== 繧ｭ繝･繝ｼ繝匁・闖ｯ繝ｻ蝙ら峩繧ｹ繧ｭ繝｣繝ｳ繝ｩ繧､繝ｳ繝・ぅ繧ｾ繝ｫ繝匁ｶ域ｻ・=====
                // ===== Voxel Dissolve & Vertical Scanline =====
                if (gMaterial.color.a < 0.999f)
                {
                    float dissolveProgress = 1.0f - gMaterial.color.a;

                    float32_t3 wireColor = float32_t3(0.40f, 0.95f, 1.0f) * (wireLine * 3.5f + 0.35f);
                    float32_t3 whiteGrid = float32_t3(1.0f, 1.0f, 1.0f) * (wireLine * 2.5f);
                    output.color.rgb = lerp(output.color.rgb, wireColor + whiteGrid, saturate(dissolveProgress * 3.0f));

                    // 3D voxel noise pattern
                    float32_t3 blockCoord = floor(wp.xyz * 8.0f);
                    float voxelNoise = frac(sin(dot(blockCoord, float32_t3(12.9898f, 78.233f, 45.164f))) * 43758.5453f) * 0.25f;
                    float dissolveVal = dissolveProgress + voxelNoise;

                    if (dissolveVal > 0.95f || (dissolveProgress > 0.05f && voxelNoise + (dissolveProgress * 1.2f) > 1.0f))
                    {
                        discard;
                    }

                    // Bright neon edge
                    float edge = saturate(1.0f - abs(dissolveVal - 0.90f) * 8.0f);
                    output.color.rgb += float32_t3(0.50f, 0.95f, 1.0f) * (edge * 4.0f) + float32_t3(1.0f, 1.0f, 1.0f) * (edge * 3.0f);
                }
            }
            break;
        case 9:
            {
                // ===== スターフォックス風 サイバー仮想空間 装甲列車ボス（重装甲サイバーハル・ネオンバイオレットサーキット・輪郭発光） =====
                float32_t3 wp = input.worldPosition;
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                
                // HP1瀕死（処刑待機）時のテクスチャ崩壊＆レッドグリッチパラメータ
                bool isCriticalGlitch = (gMaterial.fresnelF0 > 0.5f);
                float gTime = gMaterial.shininess;

                // テクスチャ・座標グリッチ（HP1時は水平走査線単位でUVとパネル座標が崩壊してズレる）
                float2 glitchUV = input.texcoord;
                float32_t3 glitchWp = wp;
                float critHoleEdge = 0.0f;
                float critRedFlash = 0.0f;
                float critNoiseFlash = 0.0f;

                if (isCriticalGlitch)
                {
                    // 高速タイムステップでパチパチ切り替わるグリッチシード
                    float timeTick = floor(gTime * 11.0f);
                    float bandY = floor(wp.y * 1.6f);
                    float bandNoise = frac(sin(dot(float2(bandY, timeTick), float2(12.9898f, 78.233f))) * 43758.5453f);
                    if (bandNoise > 0.78f)
                    {
                        float shift = (bandNoise - 0.78f) * 1.4f;
                        glitchUV.x += shift * 0.25f;
                        glitchWp.x += shift * 1.8f;
                        glitchWp.z -= shift * 1.8f;
                    }

                    // ところどころテクスチャ・装甲が欠損して穴が開くデジタル崩壊
                    float3 crackBlock = floor(wp.xyz * 0.85f);
                    float crackSeed = frac(sin(dot(crackBlock, float32_t3(19.31f, 47.17f, 83.43f))) * 24634.6345f);
                    float crackFlicker = frac(sin(dot(crackBlock.xy, float2(12.9898f, 78.233f)) + timeTick * 0.37f) * 43758.5453f);
                    // 静的な崩壊箇所(約14%) + 明滅する一時的な欠損箇所(約6%)
                    float holeMetric = crackSeed + (crackFlicker > 0.88f ? 0.12f : 0.0f);
                    if (holeMetric > 0.90f && gMaterial.color.a >= 0.999f)
                    {
                        discard;
                    }
                    // 崩壊穴の周囲（フチ）を赤・マゼンタで熱く発光させる
                    if (holeMetric > 0.82f)
                    {
                        critHoleEdge = saturate((holeMetric - 0.82f) / 0.08f);
                    }

                    // モデル自体にノイズを入れて一瞬真っ赤になるエラーフラッシュ
                    float pulseA = sin(gTime * 17.3f) * sin(gTime * 39.7f + 1.1f);
                    float pulseB = sin(gTime * 7.1f + 0.5f) * sin(gTime * 23.0f + 1.5707963f);
                    float globalSpike = pow(saturate(max(pulseA, pulseB)), 5.0f);
                    float microNoise = frac(sin(dot(floor(wp.xyz * 2.2f), float32_t3(12.9898f, 78.233f, 45.164f)) + timeTick) * 43758.5453f);
                    float scanRedBand = pow(saturate(sin(wp.y * 1.3f - gTime * 18.0f)), 6.0f);
                    critRedFlash = saturate(globalSpike * 1.35f + (bandNoise > 0.86f ? 0.65f : 0.0f) + scanRedBand * 0.55f);
                    critNoiseFlash = (microNoise > 0.82f) ? (microNoise - 0.82f) * 4.5f : 0.0f;
                }

                // 輪郭のネオンリム発光（威圧感のあるエレクトリックパープル＆サイバーインディゴのフレネル発光）
                float32_t rim = pow(1.0f - NdotV, 2.5f);

                // 基本装甲カラー：ハイテクな重装甲ダークチタンスレート＆ディープネイビー
                float32_t3 cyberHull = float32_t3(0.040f, 0.055f, 0.090f);
                // 上面・側面・前面の立体的な陰影（ディレクショナルライトと環境光の合成）
                float32_t NdotL = dot(normal, -gDirectionlLight.direction);
                float32_t lightFactor = pow(saturate(NdotL * 0.5f + 0.5f), 1.6f);
                float32_t shade = 0.38f + 0.62f * lightFactor;

                // 敵ボスの象徴的なネオン発光カラー（弾丸のイエローと被らない重厚なパープル＆インディゴ）
                // メイン：エレクトリックバイオレット（紫電サイバー回路ライン）
                float32_t3 neonViolet = float32_t3(0.76f, 0.12f, 1.0f);
                // サブ：サイバーディープインディゴ（大型パネルライン）
                float32_t3 neonIndigo = float32_t3(0.18f, 0.45f, 0.95f);

                // 輪郭ネオンリム発光
                float32_t3 rimLight = lerp(neonViolet, neonIndigo, rim * 0.5f) * (rim * 1.60f);

                // 1. 車体表面の幾何学デジタルスキャンライン＆ワイヤーフレーム
                float2 uvMesh = abs(frac(glitchUV * 16.0f - 0.5f) - 0.5f);
                float wireLine = (1.0f - saturate(min(uvMesh.x, uvMesh.y) * 11.0f)) * 0.42f;

                // 2. 装甲板の継ぎ目（ワールド座標ベースのハイテク大型装甲プレートライン）
                float panelZ = abs(frac(glitchWp.z / 3.5f - 0.5f) - 0.5f) / max(fwidth(glitchWp.z / 3.5f), 0.001f);
                float panelY = abs(frac(glitchWp.y / 2.2f - 0.5f) - 0.5f) / max(fwidth(glitchWp.y / 2.2f), 0.001f);
                float panelLine = (1.0f - saturate(min(panelZ, panelY))) * 0.30f;

                // 3. 静的なサイバー警戒スキャナー（パルスなしの洗練されたハイテク装甲パターン）
                float hazard = saturate(sin((glitchWp.x + glitchWp.y + glitchWp.z * 0.5f) * 2.2f) * 6.0f) * 0.12f * (1.0f - rim);

                // 発光コンポーネントの合成（サイバーパルスは撤去し、安定した重厚感を演出）
                float32_t3 circuitGlow = (neonViolet * wireLine) + (neonIndigo * panelLine) + (neonViolet * hazard);

                // 装甲ハルとサイバー発光の合成
                float32_t3 bossGlow = (cyberHull * shade) + rimLight + circuitGlow;

                // HP1瀕死時のレッドフラッシュ＆崩壊エッジ発光を合成
                if (isCriticalGlitch)
                {
                    float32_t3 dangerRed = float32_t3(1.0f, 0.07f, 0.09f);
                    float32_t3 glitchMagenta = float32_t3(1.0f, 0.15f, 0.45f);
                    // 崩壊穴のフチ発光
                    bossGlow += lerp(glitchMagenta, dangerRed, critHoleEdge) * (critHoleEdge * 2.4f);
                    // モデル全体・走査線・ノイズによる一瞬の赤いエラーフラッシュ
                    float redMix = saturate(critRedFlash * 0.85f + critNoiseFlash * 0.55f);
                    bossGlow = lerp(bossGlow, dangerRed * (1.35f + rim * 1.5f), redMix);
                }

                // 【被弾時フラッシュ発光ブースト】：
                // gMaterial.color.rgb が 1.0 を超えているオーバーブースト時、エッジとコアを白熱超発光！
                float maxCol = max(gMaterial.color.r, max(gMaterial.color.g, gMaterial.color.b));
                if (maxCol > 1.05f)
                {
                    float flashIntensity = maxCol - 1.0f;
                    float32_t3 whiteCoreFlash = float32_t3(1.0f, 0.95f, 0.90f) * (flashIntensity * (rim * 3.5f + 1.4f));
                    bossGlow += whiteCoreFlash;
                }

                // gMaterial.color（破壊時の煤けた黒焦げ 0.15 乗算、およびカラーティント）を適用
                output.color.rgb = bossGlow * gMaterial.color.rgb;
                output.color.a = 1.0f;

                // ===== ボス撃破時：上から下へ走るデジタル・グリッド・ディゾルブ（データ崩壊演出） =====
                if (gMaterial.color.a < 0.999f)
                {
                    float dissolveProgress = saturate(1.0f - gMaterial.color.a); // 0.0(開始) -> 1.0(完全消滅)

                    // 1. 3Dデジタル・グリッドメッシュ（車体を覆う高精細ホログラム格子）
                    float3 g3d = abs(frac(wp.xyz * 1.25f - 0.5f) - 0.5f) / max(fwidth(wp.xyz * 1.25f), 0.001f);
                    float grid3D = 1.0f - saturate(min(min(g3d.x, g3d.y), g3d.z));
                    float digitalGrid = saturate(max(grid3D, max(wireLine * 2.0f, panelLine * 2.5f)));

                    // 2. 上から下へ降りていくディゾルブ・スキャンライン高度
                    // カメラ高度を基準にボスの上端(+18m)から下端(-20m)へスキャン境界が降下
                    float relY = wp.y - gCamera.worldPosition.y;
                    float scanHeight = lerp(18.0f, -20.0f, dissolveProgress);

                    // 3Dデジタルボクセル（四角いデータブロック）ごとのランダム遅延シード
                    float3 voxelBlock = floor(wp.xyz * 1.8f);
                    float voxelNoise = frac(sin(dot(voxelBlock, float32_t3(12.9898f, 78.233f, 45.164f))) * 43758.5453f);

                    // スキャン境界からの上方距離（正の値＝すでにスキャン線が通過した上部領域）
                    float aboveScan = (relY - scanHeight) + (voxelNoise - 0.5f) * 3.5f;

                    // [段階A: 完全データ消去領域] スキャン線より一定以上上の領域は完全にdiscard
                    if (aboveScan > 4.5f || dissolveProgress >= 0.98f)
                    {
                        discard;
                    }

                    // [段階B: デジタル・グリッド分解領域 (0.0 < aboveScan <= 4.5f)]
                    // 装甲のソリッド面が剥がれ落ち、ネオンシアン＆マゼンタのデジタルグリッド線だけが残って順次消えていく
                    if (aboveScan > 0.0f)
                    {
                        float gridStage = aboveScan / 4.5f; // 0.0(境界直後) -> 1.0(消滅直前)

                        // ボクセル単位でグリッドも徐々に欠落して消えていく
                        if (digitalGrid < 0.15f || gridStage > voxelNoise * 0.85f + 0.15f)
                        {
                            discard;
                        }

                        // 残存デジタルグリッドは鮮烈なネオンシアン＆マゼンタで発光
                        float32_t3 cyberCyan = float32_t3(0.0f, 0.95f, 1.0f);
                        float32_t3 cyberMagenta = float32_t3(1.0f, 0.15f, 0.55f);
                        float32_t3 gridCol = lerp(cyberCyan, cyberMagenta, voxelNoise);
                        output.color.rgb = gridCol * 3.2f + float32_t3(1.0f, 1.0f, 1.0f) * 0.8f;
                    }
                    else
                    {
                        // [段階C: スキャン境界直下のレーザーエッジ＆グリッド浮き上がり (-3.5f <= aboveScan <= 0.0f)]
                        float frontier = saturate(1.0f - abs(aboveScan) / 3.5f);
                        float laserLine = pow(frontier, 3.0f);

                        // 境界付近で装甲表面にデジタルグリッドが浮き上がる
                        float32_t3 gridOverlay = float32_t3(0.1f, 0.95f, 1.0f) * (digitalGrid * frontier * 2.8f);
                        // 境界線の白熱マゼンタ・シアンレーザー
                        float32_t3 laserGlow = float32_t3(1.0f, 0.25f, 0.65f) * (laserLine * 3.5f)
                                             + float32_t3(0.85f, 1.0f, 1.0f) * (pow(frontier, 8.0f) * 4.0f);

                        output.color.rgb += gridOverlay + laserGlow;
                    }
                }
            }
            break;
        case 10:
            {
                // 超高輝度・純粋自己発光（背景と混ざってくすまない鮮烈ネオン発光）
                float32_t NdotV10 = saturate(abs(dot(normal, toEye)));
                float32_t centerCore = pow(NdotV10, 1.4f);
                output.color.rgb = gMaterial.color.rgb * (1.65f + 0.65f * centerCore);
                output.color.a = gMaterial.color.a;
            }
            break;
        case 11:
            {
                // ===== サイバー仮想空間 高エネルギーミサイル専用シェーダー =====
                float32_t3 wp = input.worldPosition;
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                float32_t rim = pow(1.0f - NdotV, 2.0f);

                // ダークサイバー合金ボディ
                float32_t3 darkHull = float32_t3(0.055f, 0.085f, 0.16f);
                float32_t NdotL = dot(normal, -gDirectionlLight.direction);
                float32_t shade = 0.45f + 0.55f * saturate(NdotL * 0.5f + 0.5f);

                // ミサイル本体に沿ったネオンサーキットライン＆エネルギーリング
                float2 uvGrid = abs(frac(input.texcoord * 8.0f - 0.5f) - 0.5f);
                float circuitLine = 1.0f - saturate(min(uvGrid.x, uvGrid.y) * 9.0f);
                float bodyBand = pow(saturate(sin(input.texcoord.y * 18.0f)), 4.0f);

                // ネオンカラー（gMaterial.color をベースにエッジと回路が高輝度発光）
                float32_t3 neonCore = gMaterial.color.rgb;
                float32_t3 whiteHot = float32_t3(0.92f, 0.98f, 1.0f);

                float32_t3 finalCol = (darkHull * shade)
                                    + neonCore * (rim * 2.2f + circuitLine * 0.85f + bodyBand * 0.75f + 0.25f)
                                    + whiteHot * (pow(rim, 3.0f) * 0.65f);

                output.color.rgb = finalCol;
                output.color.a = gMaterial.color.a;
            }
            break;
        case 12:
            {
                // ===== サイバーボム外枠ケージ（bom_1.obj）用シェーダー（細枠でも視認できるホログラムフレーム） =====
                float32_t3 wp = input.worldPosition;
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                float32_t rim = pow(1.0f - NdotV, 1.8f);

                float32_t NdotL = dot(normal, -gDirectionlLight.direction);
                float32_t facetShade = 0.55f + 0.45f * saturate(NdotL * 0.5f + 0.5f);

                // 細枠が消えない穏やかなホログラムスキャンライン
                float32_t scan = 0.78f + 0.22f * sin(wp.y * 22.0f);

                float32_t3 baseCol = gMaterial.color.rgb * (facetShade * 0.85f);
                float32_t3 rimCol  = gMaterial.color.rgb * (rim * 0.75f);

                output.color.rgb = (baseCol + rimCol) * scan;
                output.color.a = gMaterial.color.a;
            }
            break;
        case 13:
            {
                // ===== サイバーボム多面体コア（bom_core.obj）用シェーダー（高輝度ホログラム多面体コア） =====
                float32_t3 wp = input.worldPosition;
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                float32_t rim = pow(1.0f - NdotV, 1.8f);

                // 多面体の立体感を保ちつつ明度をしっかり確保
                float32_t NdotL = dot(normal, -gDirectionlLight.direction);
                float32_t facetShade = 0.40f + 0.60f * saturate(NdotL * 0.5f + 0.5f);

                // ホログラム走査線
                float32_t scan = 0.74f + 0.26f * sin(wp.y * 28.0f + wp.x * 8.0f);
                float32_t3 edgeLight = float32_t3(0.95f, 0.88f, 1.0f) * (pow(rim, 2.5f) * 0.45f);

                output.color.rgb = (gMaterial.color.rgb * (facetShade * 1.15f + rim * 1.25f) + edgeLight) * scan;
                output.color.a = gMaterial.color.a;
            }
            break;
        case 14:
            {
                // ===== 通常敵撃破時：ボスと同一のデジタル・グリッド・ディゾルブ（上から下へデータ崩壊） =====
                float32_t3 wp = input.worldPosition;
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                float32_t rim = pow(1.0f - NdotV, 2.2f);
                float32_t NdotL = dot(normal, -gDirectionlLight.direction);
                float32_t shade = saturate(NdotL * 0.5f + 0.5f);

                float32_t3 baseRgb = textureColor.rgb * gMaterial.color.rgb * (0.45f + 0.55f * shade);
                baseRgb += float32_t3(0.4f, 0.2f, 0.9f) * (rim * 0.5f);
                output.color.rgb = baseRgb;
                output.color.a = 1.0f;

                if (gMaterial.color.a < 0.999f)
                {
                    float dissolveProgress = saturate(1.0f - gMaterial.color.a);

                    // 1. 3Dデジタル・グリッドメッシュ
                    float3 g3d = abs(frac(wp.xyz * 2.2f - 0.5f) - 0.5f) / max(fwidth(wp.xyz * 2.2f), 0.001f);
                    float grid3D = 1.0f - saturate(min(min(g3d.x, g3d.y), g3d.z));
                    float digitalGrid = saturate(grid3D);

                    // 2. 敵中心Y（gMaterial.shininess）を基準に上から下へスキャンラインが降下
                    float relY = wp.y - gMaterial.shininess;
                    float scanHeight = lerp(7.5f, -7.5f, dissolveProgress);

                    float3 voxelBlock = floor(wp.xyz * 3.0f);
                    float voxelNoise = frac(sin(dot(voxelBlock, float32_t3(12.9898f, 78.233f, 45.164f))) * 43758.5453f);

                    float aboveScan = (relY - scanHeight) + (voxelNoise - 0.5f) * 1.6f;

                    if (aboveScan > 2.2f || dissolveProgress >= 0.98f)
                    {
                        discard;
                    }

                    if (aboveScan > 0.0f)
                    {
                        float gridStage = aboveScan / 2.2f;
                        if (digitalGrid < 0.15f || gridStage > voxelNoise * 0.85f + 0.15f)
                        {
                            discard;
                        }
                        float32_t3 cyberCyan = float32_t3(0.0f, 0.95f, 1.0f);
                        float32_t3 cyberMagenta = float32_t3(1.0f, 0.15f, 0.55f);
                        float32_t3 gridCol = lerp(cyberCyan, cyberMagenta, voxelNoise);
                        output.color.rgb = gridCol * 3.2f + float32_t3(1.0f, 1.0f, 1.0f) * 0.8f;
                    }
                    else
                    {
                        float frontier = saturate(1.0f - abs(aboveScan) / 1.8f);
                        float laserLine = pow(frontier, 3.0f);
                        float32_t3 gridOverlay = float32_t3(0.1f, 0.95f, 1.0f) * (digitalGrid * frontier * 2.8f);
                        float32_t3 laserGlow = lerp(float32_t3(0.2f, 0.95f, 1.0f), float32_t3(1.0f, 0.25f, 0.70f), voxelNoise) * (laserLine * 3.5f);
                        output.color.rgb += gridOverlay + laserGlow;
                    }
                }
            }
            break;
        case 15:
            {
                // ===== メモリ（データチップ）専用ホログラム・サイバーシェーダー =====
                float32_t3 wp = input.worldPosition;
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                float32_t rim = pow(1.0f - NdotV, 1.9f);
                float32_t NdotL = dot(normal, -gDirectionlLight.direction);
                float32_t shade = saturate(NdotL * 0.45f + 0.65f);

                // gMaterial.shininess をアニメーション時間として使用
                float animTime = gMaterial.shininess;

                // 1. 表面の微細デジタル回路グリッド
                float3 g3d = abs(frac(wp.xyz * 5.5f - 0.5f) - 0.5f) / max(fwidth(wp.xyz * 5.5f), 0.001f);
                float microGrid = 1.0f - saturate(min(min(g3d.x, g3d.y), g3d.z));

                // 2. 上方向に流れるデータスキャンライン
                float scanPhase = frac(wp.y * 1.4f - animTime * 1.8f);
                float scanBeam = pow(1.0f - abs(scanPhase - 0.5f) * 2.0f, 6.0f);
                float fineScan = 0.88f + 0.12f * sin(wp.y * 36.0f - animTime * 10.0f);

                // 3. ベース発光色＋フレネルエッジ白発光＋スキャン輝線
                float32_t3 baseCol = textureColor.rgb * gMaterial.color.rgb * shade * fineScan;
                float32_t3 edgeCol = lerp(gMaterial.color.rgb, float32_t3(1.0f, 1.0f, 1.0f), 0.65f) * (rim * 1.85f);
                float32_t3 circuitCol = gMaterial.color.rgb * (microGrid * 0.45f + scanBeam * 1.1f) + float32_t3(1.0f, 1.0f, 1.0f) * (scanBeam * 0.45f);

                output.color.rgb = baseCol * 1.25f + edgeCol + circuitCol;
                output.color.a = gMaterial.color.a;
            }
            break;
        case 16:
            {
                // ===== 武装換装演出専用シェーダー（変換する武装の色 → 白色へのグラデーション変化） =====
                // gMaterial.color.rgb : 変換後の武装カラー
                // gMaterial.shininess : 換装進捗 progress (0.0 -> 1.0)
                float32_t progress = saturate(gMaterial.shininess);
                float32_t NdotV = saturate(abs(dot(normal, toEye)));
                float32_t rim = pow(1.0f - NdotV, 2.0f);
                float32_t NdotL = dot(normal, -gDirectionlLight.direction);
                float32_t shade = 0.45f + 0.55f * saturate(NdotL * 0.5f + 0.5f);

                // モデルローカルZ（奥=機首側+2.4 -> 手前=機尾側-3.2）に沿って奥から手前へスキャン進行
                float32_t zNorm = saturate((2.4f - input.localPosition.z) / 5.6f);
                float32_t scanFront = lerp(-0.35f, 1.35f, progress);

                // スキャン波に沿った空間グラデーション（奥側=白色, 手前側=武装色）と時間グラデーションを合成
                float32_t spatialGrad = smoothstep(scanFront + 0.42f, scanFront - 0.42f, zNorm);
                float32_t timeGrad = smoothstep(0.06f, 0.85f, progress);
                float32_t colorGrad = saturate(lerp(spatialGrad, timeGrad, 0.35f));

                // 鮮やかな武装色発光（開始側）から白色発光（変換先）へ滑らかにグラデーション補間
                float32_t3 weaponNeon = gMaterial.color.rgb * (0.95f + 0.60f * shade + rim * 1.35f);
                float32_t3 endWhite = float32_t3(1.18f, 1.18f, 1.24f) * (0.95f + 0.25f * NdotV);
                float32_t3 gradGlow = lerp(weaponNeon, endWhite, colorGrad);

                // スキャン境界付近に細く鋭い武装色〜白色のハイライトラインを走らせる
                float32_t frontier = exp(-pow((zNorm - scanFront) * 4.5f, 2.0f)) * (1.0f - smoothstep(0.82f, 1.0f, progress));
                gradGlow += lerp(float32_t3(1.0f, 1.0f, 1.0f), gMaterial.color.rgb, 0.55f) * (frontier * 0.75f);

                // 終盤は装備定着状態（case 11 のサイバー武装シェーダー）へシームレスに遷移
                float32_t3 darkHull = float32_t3(0.055f, 0.085f, 0.16f);
                float2 uvGrid = abs(frac(input.texcoord * 8.0f - 0.5f) - 0.5f);
                float circuitLine = 1.0f - saturate(min(uvGrid.x, uvGrid.y) * 9.0f);
                float bodyBand = pow(saturate(sin(input.texcoord.y * 18.0f)), 4.0f);
                float32_t3 settledCol = (darkHull * shade)
                                      + gMaterial.color.rgb * (rim * 2.2f + circuitLine * 0.85f + bodyBand * 0.75f + 0.25f)
                                      + float32_t3(0.92f, 0.98f, 1.0f) * (pow(rim, 3.0f) * 0.65f);

                float32_t settleBlend = smoothstep(0.74f, 1.0f, progress);
                output.color.rgb = lerp(gradGlow, settledCol, settleBlend);
                output.color.a = gMaterial.color.a;
            }
            break;
    }

    // 環境マッピング（仮想空間シェーダー case 7〜16 時は独自のホログラム発光を維持するため除外）
    if (gMaterial.environmentCoefficient > 0.0f && gMaterial.selectLightings != 7 && gMaterial.selectLightings != 8 && gMaterial.selectLightings != 9 && gMaterial.selectLightings != 10 && gMaterial.selectLightings != 11 && gMaterial.selectLightings != 12 && gMaterial.selectLightings != 13 && gMaterial.selectLightings != 14 && gMaterial.selectLightings != 15 && gMaterial.selectLightings != 16)
    {
        // 視線ベクトル（表面からカメラへ）
        float32_t3 toEye = normalize(gCamera.worldPosition - input.worldPosition);
        // 反射ベクトル（入射ベクトルを法線で反射させる。reflectの第1引数は「光源から表面へ」なので-toEye）
        float32_t3 reflectVector = reflect(-toEye, normal);
        
        // 環境マップをサンプリング
        float32_t3 environmentColor = gEnvironmentMap.Sample(gSampler, reflectVector).rgb;
        
        // フレネル反射 (Schlick近似)
        float cosTheta = saturate(dot(toEye, normal));
        float f0 = gMaterial.fresnelF0;
        float fresnel = f0 + (1.0f - f0) * pow(1.0f - cosTheta, 5.0f);
        
        // 環境マップの色を加算（フレネルを適用）
        output.color.rgb += environmentColor * gMaterial.environmentCoefficient * fresnel;
    }    // 半透明のピクセル（アンチエイリアスのフチなど）も破棄して黒いフチを消す
    if (output.color.a <= 0.5f) {
        discard;
    }

    return output;
}

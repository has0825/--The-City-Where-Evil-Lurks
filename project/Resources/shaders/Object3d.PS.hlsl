#include "Object3d.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<DirectionalLight> gDirectionalLight : register(b2);
ConstantBuffer<Camera> gCamera : register(b3);

Texture2D<float32_t4> gTexture : register(t0);
TextureCube<float32_t4> gEnvironmentTexture : register(t1); // 【追加】環境マップ用テクスチャ
SamplerState gSampler : register(s0);

struct PixelShaderOutput
{
    float32_t4 color : SV_TARGET0;
};

PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;
    
    // UVトランスフォームの適用
    float4 transformedUV = mul(float32_t4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float32_t4 textureColor = gTexture.Sample(gSampler, transformedUV.xy);
    
    // 透過ピクセルの破棄（アルファクリッピング）
    if (textureColor.a < 0.05f)
    {
        discard;
    }

    // ── 【追加】ディザリングによる半透明（消滅）フェード ──
    // 4x4 のバイエル行列パターンを使ってピクセルを間引き、奥が透けない半透明化を実現する
    float dither[4][4] = {
        { 1.0f/17.0f,  9.0f/17.0f,  3.0f/17.0f, 11.0f/17.0f },
        { 13.0f/17.0f, 5.0f/17.0f, 15.0f/17.0f,  7.0f/17.0f },
        { 4.0f/17.0f,  12.0f/17.0f, 2.0f/17.0f, 10.0f/17.0f },
        { 16.0f/17.0f, 8.0f/17.0f, 14.0f/17.0f,  6.0f/17.0f }
    };
    int x = int(input.position.x) % 4;
    int y = int(input.position.y) % 4;
    if (input.color.a < dither[x][y])
    {
        discard;
    }
    
    // ライティング計算
    if (gMaterial.enableLighting != 0)
    {
        // --- 既存 of Punctual Light (Directional Light) の計算 ---
        float32_t3 dirLightingColor = float32_t3(0.0f, 0.0f, 0.0f);
        if (gDirectionalLight.intensity > 0.0f) {
            float NdotL = dot(normalize(input.normal), -gDirectionalLight.direction);
            float cos = pow(NdotL * 0.5f + 0.5f, 2.0f); // Half Lambert
            dirLightingColor = gDirectionalLight.color.rgb * gDirectionalLight.intensity * cos;
        }

        // --- スポットライト의 計算 ---
        float32_t3 spotLightingColor = float32_t3(0.0f, 0.0f, 0.0f);
        if (gDirectionalLight.enableSpotLight != 0)
        {
            float32_t3 spotLightDirection = normalize(gDirectionalLight.spotLightPos - input.worldPosition);
            float distance = length(gDirectionalLight.spotLightPos - input.worldPosition);
            float cosAngle = dot(-spotLightDirection, normalize(gDirectionalLight.spotLightDir));
            
            if (cosAngle > gDirectionalLight.spotLightCosAngle)
            {
                // 距離減衰
                float attenuation = saturate(1.0f - (distance / gDirectionalLight.spotLightRange));
                // コーンの境界付近を滑らかにする (フォールオフ)
                float angleFalloff = saturate((cosAngle - gDirectionalLight.spotLightCosAngle) / (1.0f - gDirectionalLight.spotLightCosAngle));
                
                // 拡散反射
                float NdotLSpot = dot(normalize(input.normal), spotLightDirection);
                float cosSpot = pow(NdotLSpot * 0.5f + 0.5f, 2.0f);
                
                spotLightingColor = gDirectionalLight.spotLightColor.rgb * gDirectionalLight.spotLightIntensity * cosSpot * attenuation * angleFalloff;
            }
        }
        
        float32_t3 lampLightingColor = float32_t3(0.0f, 0.0f, 0.0f);
        if (gDirectionalLight.numStreetLamps > 0u && gDirectionalLight.streetLampRange > 0.01f)
        {
            uint32_t lampCount = min(gDirectionalLight.numStreetLamps, 8u);
            float32_t3 N = normalize(input.normal);
            for (uint32_t li = 0u; li < lampCount; ++li)
            {
                float32_t3 toLamp = gDirectionalLight.streetLampPositions[li].xyz - input.worldPosition;
                float32_t dist = length(toLamp);
                if (dist < gDirectionalLight.streetLampRange)
                {
                    float32_t3 L = toLamp / max(dist, 0.001f);
                    float32_t normDist = dist / gDirectionalLight.streetLampRange;
                    float32_t atten = pow(saturate(1.0f - normDist), 2.0f);
                    float32_t ndotl = saturate(dot(N, L) * 0.65f + 0.35f);
                    lampLightingColor += gDirectionalLight.streetLampColor * gDirectionalLight.streetLampIntensity * atten * ndotl;
                }
            }
        }

        float32_t3 lightingColor = dirLightingColor + spotLightingColor + lampLightingColor;

        // 夜ステージ用：ビルの部屋の明かり / 街灯電球の自己発光
        float32_t3 nightEmissive = float32_t3(0.0f, 0.0f, 0.0f);
        if (gDirectionalLight.enableNightEmissive == 1u)
        {
            // ビルの暖かい窓明かり（RがBより高く明るいピクセル）を抽出し、夜でも光らせる
            float32_t warmth = saturate((textureColor.r - textureColor.b) * 3.5f);
            float32_t lum = dot(textureColor.rgb, float32_t3(0.299f, 0.587f, 0.114f));
            float32_t windowMask = warmth * smoothstep(0.14f, 0.45f, lum);
            nightEmissive = textureColor.rgb * windowMask * 1.35f;
        }
        else if (gDirectionalLight.enableNightEmissive == 2u)
        {
            // 街灯の電球カバー部分（明るいクリーム〜黄白色）を発光させる
            float32_t bulbLum = dot(textureColor.rgb, float32_t3(0.299f, 0.587f, 0.114f));
            float32_t bulbMask = smoothstep(0.38f, 0.70f, bulbLum);
            nightEmissive = textureColor.rgb * bulbMask * 2.2f;
        }
        else if (gDirectionalLight.enableNightEmissive == 3u)
        {
            // ボスの目・赤色エネルギーラインの自己発光と機能停止時の消灯減衰
            float32_t redness = saturate((textureColor.r - max(textureColor.g, textureColor.b)) * 3.0f - 0.25f);
            float32_t eyePower = saturate(gDirectionalLight.emissiveIntensity);
            nightEmissive = float32_t3(1.0f, 0.12f, 0.08f) * redness * 2.4f * eyePower;
            // 機能停止に伴い、赤い目部分のベース色自体も暗く落とす
            float32_t eyeDim = lerp(1.0f, 0.08f, (1.0f - eyePower) * redness);
            textureColor.rgb *= eyeDim;
        }
        else if (gDirectionalLight.enableNightEmissive == 4u)
        {
            // 道路・地面用：巨大ボスの歩行によるリアルなアスファルト地割れ＆陥没（streetLampPositions[8..15] に xyz=中心, w=半径）
            float32_t maxCrack = 0.0f;
            float32_t maxCrackEdge = 0.0f;
            float32_t centerDent = 0.0f;
            float32_t2 totalNormalOffset = float32_t2(0.0f, 0.0f);
            float32_t rimHeight = 0.0f;
            float32_t shardShade = 1.0f;

            float32_t3 viewDirW = normalize(gCamera.worldPosition - input.worldPosition);
            float32_t2 lightDirXZ = normalize(float32_t2(0.35f, -0.65f));

            // ワールド座標ベースの2段階ボロノイ破砕（大破片＋中破片）
            float32_t2 pLarge = input.worldPosition.xz * 0.24f;
            float32_t2 iLarge = floor(pLarge);
            float32_t2 fLarge = frac(pLarge);
            float32_t d1L = 8.0f, d2L = 8.0f;
            float32_t2 bestCellL = float32_t2(0.0f, 0.0f);
            [unroll]
            for (int oy = -1; oy <= 1; ++oy)
            {
                [unroll]
                for (int ox = -1; ox <= 1; ++ox)
                {
                    float32_t2 nb = float32_t2((float)ox, (float)oy);
                    float32_t2 cell = iLarge + nb;
                    float32_t2 rnd = frac(sin(float32_t2(dot(cell, float32_t2(127.1f, 311.7f)), dot(cell, float32_t2(269.5f, 183.3f)))) * 43758.5453f);
                    float32_t2 diff = nb + (0.15f + 0.70f * rnd) - fLarge;
                    float32_t d = dot(diff, diff);
                    if (d < d1L) { d2L = d1L; d1L = d; bestCellL = cell; }
                    else if (d < d2L) { d2L = d; }
                }
            }
            float32_t voroEdgeL = sqrt(d2L) - sqrt(d1L);
            float32_t cellTilt = frac(sin(dot(bestCellL, float32_t2(41.3f, 289.1f))) * 43758.5453f);

            float32_t2 pSmall = input.worldPosition.xz * 0.58f + float32_t2(3.7f, 8.2f);
            float32_t2 iSmall = floor(pSmall);
            float32_t2 fSmall = frac(pSmall);
            float32_t d1S = 8.0f, d2S = 8.0f;
            [unroll]
            for (int sy = -1; sy <= 1; ++sy)
            {
                [unroll]
                for (int sx = -1; sx <= 1; ++sx)
                {
                    float32_t2 nb = float32_t2((float)sx, (float)sy);
                    float32_t2 cell = iSmall + nb;
                    float32_t2 rnd = frac(sin(float32_t2(dot(cell, float32_t2(113.5f, 271.9f)), dot(cell, float32_t2(241.3f, 157.7f)))) * 43758.5453f);
                    float32_t2 diff = nb + (0.15f + 0.70f * rnd) - fSmall;
                    float32_t d = dot(diff, diff);
                    if (d < d1S) { d2S = d1S; d1S = d; }
                    else if (d < d2S) { d2S = d; }
                }
            }
            float32_t voroEdgeS = sqrt(d2S) - sqrt(d1S);

            for (uint32_t ci = 8u; ci < 16u; ++ci)
            {
                float32_t4 crack = gDirectionalLight.streetLampPositions[ci];
                if (crack.w <= 0.1f) continue;
                float32_t2 rawDXZ = input.worldPosition.xz - crack.xz;
                float32_t rawDistSq = dot(rawDXZ, rawDXZ);
                if (rawDistSq >= crack.w * crack.w) continue;

                float32_t rawDist = sqrt(rawDistSq);
                float32_t rawNormR = rawDist / crack.w;

                // すり鉢状の陥没プロファイル
                float32_t bowl = pow(saturate(1.0f - rawNormR / 0.55f), 1.8f);
                float32_t rim = sin(saturate((rawNormR - 0.50f) / 0.42f) * 3.14159265f) * 0.12f;

                float32_t2 dXZ = rawDXZ - viewDirW.xz * (bowl * 0.40f);
                float32_t dist = length(dXZ);
                float32_t normR = saturate(dist / crack.w);
                float32_t angle = atan2(dXZ.y, dXZ.x);

                // 鋭利な折れ線（トライアングル波）による放射状亀裂（丸い波模様を排除）
                float32_t zig = abs(frac(normR * 3.5f + cellTilt * 0.5f) - 0.5f) * 0.24f;
                float32_t sectorPhase = frac((angle / 6.2831853f) * 9.0f + zig + crack.x * 0.07f);
                float32_t radialDist = abs(sectorPhase - 0.5f) * 2.0f;
                float32_t radialCrack = 1.0f - smoothstep(0.01f, 0.09f + (1.0f - normR) * 0.06f, radialDist);

                // ボロノイ破砕エッジ（多角形の舗装割れ）
                float32_t shatterL = 1.0f - smoothstep(0.01f, 0.085f, voroEdgeL);
                float32_t shatterS = (1.0f - smoothstep(0.01f, 0.065f, voroEdgeS)) * 0.65f;

                float32_t fadeOut = 1.0f - smoothstep(0.32f, 1.0f, normR);
                float32_t crackVal = saturate((radialCrack * 0.95f + shatterL * 0.85f + shatterS * 0.65f) * fadeOut);
                maxCrack = max(maxCrack, crackVal);

                // 砕けたアスファルト断面エッジハイライト
                float32_t edgeMask = saturate(((1.0f - smoothstep(0.07f, 0.15f, voroEdgeL)) - shatterL) + ((1.0f - smoothstep(0.07f, 0.15f, radialDist)) - radialCrack) * 0.7f) * fadeOut;
                maxCrackEdge = max(maxCrackEdge, edgeMask);

                // 砕けた破片ごとのランダムな傾き明暗
                float32_t shardFactor = lerp(1.0f, 0.78f + cellTilt * 0.34f, fadeOut);
                shardShade = min(shardShade, shardFactor);

                centerDent = max(centerDent, bowl * 0.36f);
                rimHeight = max(rimHeight, rim);

                if (rawDist > 0.001f)
                {
                    float32_t2 radialDir = rawDXZ / rawDist;
                    float32_t innerSlope = -smoothstep(0.0f, 0.45f, rawNormR) * (1.0f - smoothstep(0.45f, 0.72f, rawNormR));
                    float32_t outerSlope = (1.0f - smoothstep(0.65f, 0.95f, rawNormR)) * smoothstep(0.55f, 0.72f, rawNormR) * 0.28f;
                    totalNormalOffset += radialDir * (innerSlope * 0.50f + outerSlope);
                }
            }
            if (maxCrack > 0.001f || centerDent > 0.001f || rimHeight > 0.001f)
            {
                float32_t slopeLit = dot(totalNormalOffset, lightDirXZ);
                float32_t shadeFactor = saturate((1.0f + slopeLit * 0.35f + rimHeight * 0.14f - centerDent) * shardShade);
                textureColor.rgb *= shadeFactor;

                // 割れた舗装の縁をわずかに明るくし、亀裂の奥底を黒く落とす
                textureColor.rgb = lerp(textureColor.rgb, textureColor.rgb * 1.24f + float32_t3(0.025f, 0.025f, 0.03f), maxCrackEdge * 0.45f);
                textureColor.rgb = lerp(textureColor.rgb, float32_t3(0.012f, 0.012f, 0.016f), maxCrack * 0.94f);
            }
        }

        output.color.rgb = textureColor.rgb * gMaterial.color.rgb * lightingColor + nightEmissive;
        output.color.a = textureColor.a * gMaterial.color.a;

        if (gDirectionalLight.enableNightEmissive == 6u)
        {
            // 蜘蛛の糸（ビルボード・リボン）：フレネル反射 + 異方性ハイライト + 逆光透過キラッと感
            float32_t radial = input.texcoord.y * 2.0f - 1.0f;
            float32_t profile = sqrt(saturate(1.0f - radial * radial));
            float32_t3 V = normalize(gCamera.worldPosition - input.worldPosition);
            float32_t3 N = normalize(input.normal);
            float32_t3 L = normalize(-gDirectionalLight.direction);
            float32_t3 H = normalize(L + V);

            float32_t fresnel = pow(saturate(1.0f - profile * abs(dot(N, V))), 2.2f);
            float32_t backLight = pow(saturate(dot(V, -L)), 3.0f);
            float32_t anisoBand = pow(saturate(1.0f - abs(dot(N, H) - 0.65f)), 10.0f) + pow(saturate(dot(N, H)), 18.0f);
            float32_t glint = saturate(anisoBand * (0.45f + 0.85f * backLight));
            float32_t fiber = 0.82f + 0.18f * sin(input.texcoord.x * 160.0f + input.texcoord.y * 12.0f);

            float32_t3 silkBase = float32_t3(0.78f, 0.80f, 0.84f) * lightingColor * fiber;
            output.color.rgb = silkBase + float32_t3(0.95f, 0.97f, 1.0f) * (fresnel * 0.55f + glint * 0.90f);
            output.color.a = saturate((0.18f + fresnel * 0.45f + glint * 0.55f) * profile * gMaterial.color.a);
        }
        else if (gDirectionalLight.enableNightEmissive == 7u)
        {
            // 立体繭（cocoonModel_）：フレネル反射 + 繊維の異方性ハイライト + 織り目感
            float32_t3 V = normalize(gCamera.worldPosition - input.worldPosition);
            float32_t3 N = normalize(input.normal);
            float32_t3 L = normalize(-gDirectionalLight.direction);
            float32_t3 H = normalize(L + V);

            float32_t fresnel = pow(saturate(1.0f - abs(dot(N, V))), 2.8f);
            float32_t3 T = normalize(cross(N, float32_t3(0.0f, 1.0f, 0.0f)) + float32_t3(0.001f, 0.0f, 0.0f));
            float32_t TdotH = dot(T, H);
            float32_t sinTH = sqrt(saturate(1.0f - TdotH * TdotH));
            float32_t aniso = pow(sinTH, 20.0f);
            float32_t weave = 0.88f + 0.12f * sin(input.texcoord.x * 95.0f + input.texcoord.y * 55.0f) * cos(input.texcoord.y * 80.0f - input.texcoord.x * 40.0f);

            output.color.rgb = output.color.rgb * weave + float32_t3(0.92f, 0.90f, 0.86f) * (fresnel * 0.42f + aniso * 0.38f);
        }

        // --- 【追加】環境マップ (Environment Map) の計算 ---
        if (gMaterial.environmentCoefficient > 0.0f)
        {
            // カメラからピクセルへのベクトル
            float32_t3 cameraToPosition = normalize(input.worldPosition - gCamera.worldPosition);
            // 法線を使ってベクトルを反射
            float32_t3 reflectedVector = reflect(cameraToPosition, normalize(input.normal));
            // 環境マップからサンプリング
            float32_t4 environmentColor = gEnvironmentTexture.Sample(gSampler, reflectedVector);
            
            // 映り込みの強さ（スケール）を掛けて加算
            output.color.rgb += environmentColor.rgb * gMaterial.environmentCoefficient;
        }
        
    }
    else
    {
        // ライティングなし
        output.color = textureColor * gMaterial.color;
    }

    return output;
}
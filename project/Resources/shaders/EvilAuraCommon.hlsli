#include "Particle.hlsli"

ConstantBuffer<Material> gMaterial : register(b0);
Texture2D<float32_t4> gTexture : register(t0); // R: 5oct FBM, G: WarpX, B: WarpY (シームレスノイズ)
SamplerState gSampler : register(s0);

struct PixelShaderOutput
{
    float32_t4 color : SV_Target0;
};

// =========================================================================
// 超軽量・邪悪なオーラ計算（シームレスFBMテクスチャ×4フェッチ）
// - 2レイヤーUVスクロール（速く上に立ち上る層 ＋ ゆっくり斜めにうねる層）
// - ドメインワーピング（ノイズのG/BチャンネルでUV座標自体を歪める）
// =========================================================================
void EvaluateEvilAura(float2 uv, float time, float seed, out float outDensity, out float outWarpGlow, out float outEdgeMask)
{
    float2 p = float2(uv.x * 2.0f - 1.0f, 1.0f - uv.y);

    // 1. 第1段ドメインワーピング用ノイズ取得（ゆっくり斜めにうねる層）
    float2 warpUV1 = uv * float2(0.85f, 0.95f) + float2(time * 0.14f + seed * 0.37f, time * 0.32f + seed * 0.19f);
    float3 nWarp1  = gTexture.Sample(gSampler, warpUV1).rgb;
    float2 q       = nWarp1.gb - 0.5f;

    // 2. 第2段ドメインワーピング（qで歪めた座標から粘り気のある渦・うねりを取得）
    float2 warpUV2 = uv * float2(1.15f, 1.25f) + q * 0.42f + float2(-time * 0.11f + seed * 0.61f, time * 0.58f);
    float3 nWarp2  = gTexture.Sample(gSampler, warpUV2).rgb;
    float2 r       = nWarp2.gb - 0.5f;

    // 3. 2レイヤーFBM合成（速く上に立ち上る層 ＋ ゆっくり斜めにうねる層）
    float2 fastUV = uv * float2(1.30f, 1.45f) + r * 0.48f + float2(seed * 0.23f, time * 0.88f);
    float2 slowUV = uv * float2(0.90f, 1.05f) + q * 0.35f + float2(time * 0.18f + seed * 0.47f, time * 0.44f);
    float fFast   = gTexture.Sample(gSampler, fastUV).r;
    float fSlow   = gTexture.Sample(gSampler, slowUV).r;
    float fluidNoise = fFast * 0.65f + fSlow * 0.35f;

    // 4. 炎・瘴気シルエットの距離関数（輪郭自体もドメインワーピングで激しく揺らぐ）
    float2 warpedP = p;
    warpedP.x += q.x * 0.62f + r.x * 0.48f;
    warpedP.y += r.y * 0.24f;

    float taper = lerp(0.76f, 0.24f, saturate(p.y * 0.95f));
    float radialDist = abs(warpedP.x) / max(taper, 0.12f);

    float bottomMask = smoothstep(0.02f, 0.24f, p.y);
    float topMask    = smoothstep(0.98f, 0.32f, p.y + (fluidNoise - 0.45f) * 0.52f);
    float silhouette = saturate(1.0f - smoothstep(0.26f, 1.04f, radialDist)) * bottomMask * topMask;

    float edgeSafeX = smoothstep(1.0f, 0.82f, abs(p.x));
    float edgeSafeY = smoothstep(0.0f, 0.08f, uv.y) * smoothstep(1.0f, 0.90f, uv.y);

    outDensity  = saturate((silhouette * 1.18f + (fluidNoise - 0.44f) * 0.68f * silhouette) * edgeSafeX * edgeSafeY);
    outWarpGlow = saturate(length(r) * 2.1f + fFast * 0.52f);
    outEdgeMask = saturate(smoothstep(0.06f, 0.34f, outDensity) * (1.0f - smoothstep(0.42f, 0.78f, outDensity)));
}

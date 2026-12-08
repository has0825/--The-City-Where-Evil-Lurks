#include "EvilAuraCommon.hlsli"

// パス1: 通常アルファブレンド（漆黒コア ＋ 濃紫 ＋ 鮮烈マゼンタ・ピンク縁）
PixelShaderOutput main(VertexShaderOutput input)
{
    PixelShaderOutput output;

    float time      = input.color.r;
    float seed      = input.color.g;
    float intensity = max(input.color.b, 0.5f);
    float fadeAlpha = input.color.a;

    if (fadeAlpha <= 0.002f)
    {
        discard;
    }

    float density, warpGlow, edgeMask;
    EvaluateEvilAura(input.texcoord, time, seed, density, warpGlow, edgeMask);

    float alpha = saturate(smoothstep(0.05f, 0.30f, density) * 0.94f * fadeAlpha);
    if (alpha <= 0.004f)
    {
        discard;
    }

    float3 colOuterGlow = float3(1.00f, 0.14f, 0.82f); // 鮮烈ネオンマゼンタ・ピンク
    float3 colMidViolet = float3(0.48f, 0.03f, 0.78f); // 濃い妖紫
    float3 colDarkCore  = float3(0.03f, 0.00f, 0.06f); // 漆黒〜極暗紫

    float tMid  = smoothstep(0.10f, 0.44f, density);
    float tCore = smoothstep(0.42f, 0.78f, density);

    float3 auraCol = lerp(colOuterGlow, colMidViolet, tMid);
    auraCol = lerp(auraCol, colDarkCore, tCore);

    float vein = smoothstep(0.62f, 0.92f, warpGlow) * (1.0f - tCore * 0.55f);
    auraCol += float3(1.00f, 0.16f, 0.86f) * (edgeMask * 0.85f + vein * 0.42f) * intensity;

    output.color = float4(auraCol, alpha);
    return output;
}

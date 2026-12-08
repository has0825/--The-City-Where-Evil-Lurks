#include "EvilAuraCommon.hlsli"

// パス2: 加算合成（外周のネオンマゼンタ・ピンク発光ブースト）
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

    float outerHalo = smoothstep(0.03f, 0.26f, density) * (1.0f - smoothstep(0.32f, 0.62f, density));
    float hotVein   = smoothstep(0.66f, 0.96f, warpGlow) * smoothstep(0.10f, 0.45f, density) * (1.0f - smoothstep(0.68f, 0.92f, density));
    float glowAmt   = (outerHalo * 0.75f + edgeMask * 0.55f + hotVein * 0.65f) * fadeAlpha * intensity;

    if (glowAmt <= 0.004f)
    {
        discard;
    }

    float3 glowCol = lerp(float3(0.75f, 0.04f, 1.00f), float3(1.00f, 0.22f, 0.78f), saturate(warpGlow));
    output.color = float4(glowCol * glowAmt, glowAmt);
    return output;
}

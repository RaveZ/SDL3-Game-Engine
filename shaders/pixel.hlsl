Texture2D diffuseTexture : register(t0, space2);
SamplerState textureSampler : register(s0, space2);

struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

float4 main(PSInput input) : SV_Target
{
    float2 center = float2(0.5f, 0.5f);
    float dist = distance(input.uv, center);
    float light = saturate(1.0f - dist * 2.0f);

    float4 color = diffuseTexture.Sample(textureSampler, input.uv);

    return color * (light + 0.3f);
}
Texture2D diffuseTexture : register(t0, space2);
SamplerState textureSampler : register(s0, space2);

struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

float4 main(PSInput input) : SV_Target
{
    return diffuseTexture.Sample(textureSampler, input.uv);
}
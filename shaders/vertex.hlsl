struct VSInput
{
    float3 position : TEXCOORD0;
    float2 uv : TEXCOORD1;
};

struct VSOutput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

cbuffer MVPBuffer : register(b0, space1)
{
    float4x4 mvp;
};

VSOutput main(VSInput input)
{
    VSOutput output;

    output.position = mul(mvp, float4(input.position, 1.0f));
    output.uv = input.uv;

    return output;
}
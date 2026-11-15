
StructuredBuffer<float4x4> cameraMatrix : register(t0);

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

VSOutput main(VSInput input)
{
    VSOutput output;
    float4x4 mvp = cameraMatrix[0];
    output.position = mul(mvp, float4(input.position, 1.0f));
    output.uv = input.uv;
    return output;
}
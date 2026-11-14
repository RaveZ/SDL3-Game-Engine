struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

float4 main(PSInput input) : SV_Target
{
    return float4(1.0f, 0.5f, 0.2f, 1.0f);
}
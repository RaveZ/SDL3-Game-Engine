struct PSInput
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

float4 main(PSInput input) : SV_Target
{
    // Fake a circular spotlight for now
    float2 center = float2(0.5f, 0.5f);
    float dist = distance(input.uv, center);
    float light = saturate(1.0f - dist * 2.0f);
    return float4(0.5f, 0.25f, 0.1f, 1.0f) * (light + 0.3f);
}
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
    
    float3 baseColor = float3(1.0f, 0.5f, 0.2f); // Orange
    return float4(baseColor * (light + 0.2f), 1.0f); 
}
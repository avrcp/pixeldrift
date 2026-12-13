Texture2D<float4> source : register(t0);

float4 VSMain(uint id : SV_VertexID) : SV_Position
{
    float2 uv = float2((id << 1) & 2, id & 2);
    return float4(uv * float2(2, -2) + float2(-1, 1), 0, 1);
}

float4 PSMain(float4 position : SV_Position) : SV_Target
{
    // BGRX input has a zero alpha byte; the composition surface is opaque.
    return float4(source.Load(int3(int2(position.xy), 0)).rgb, 1);
}

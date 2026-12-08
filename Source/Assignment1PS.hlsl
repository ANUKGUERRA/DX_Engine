Texture2D colourTex : register(t0);
SamplerState wrapBilinear : register(s0);
SamplerState clampBilinear : register(s1);
SamplerState wrapPoint : register(s2);
SamplerState clampPoint : register(s3);

cbuffer SamplerConstants : register(b1)
{
    uint samplerIndex;
};

float4 main(float2 coords : TEXCOORD) : SV_TARGET
{
    switch (samplerIndex)
    {
        case 0:
            return colourTex.Sample(wrapBilinear, coords);
        case 1:
            return colourTex.Sample(clampBilinear, coords);
        case 2:
            return colourTex.Sample(wrapPoint, coords);
        case 3:
            return colourTex.Sample(clampPoint, coords);
        default:
            return colourTex.Sample(wrapBilinear, coords);
    }   
}
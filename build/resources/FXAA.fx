// interpreted from opengl implemetation at:
// https://blog.simonrodriguez.fr/articles/2016/07/implementing_fxaa.html

Texture2D gScreen : Screen;
float gWidth;
float gHeight;

static const float EDGE_THRESHOLD_MIN = .0312f;
static const float EDGE_THRESHOLD_MAX = .125f;
static const uint  ITERATIONS = 12;
static const float SUBPIXEL_QUALITY = .75f;

// outputs for values 1-12 respectively :
// 1, 1, 1, 1, 1, 1.5, 2, 2, 2, 2, 4, 8
static float QUALITY(uint i)
{
    if (i < 6)
        return 1.f;
    if (i == 6)
        return 1.5f;
    else
        return pow(2.f, (uint(i / 10) * (i % 10) + 1));
};

RasterizerState gRasterizerState
{
    CullMode = back;
    FrontCounterClockwise = false;
};

BlendState gBlendState
{
    BlendEnable[0] = false;
};

DepthStencilState gDepthStencilState
{
    DepthEnable = true;
};

SamplerState gLinearSampler
{
    Filter = MIN_MAG_MIP_LINEAR;
    AddressU = Wrap;
    AddressV = Wrap;
};

float toLuma(float3 color)
{
    return sqrt(dot(color, float3(0.299f, 0.587f, 0.114f)));
};

struct VS_OUTPUT
{
    float4 Position : SV_Position;
    float2 UV       : TEXCOORD;
};

struct PS_INPUT
{
    float4 Position : SV_Position;
    float2 UV       : TEXCOORD;
};

VS_OUTPUT VS(uint id : SV_VertexID)
{
    VS_OUTPUT output;
    output.UV = float2((id << 1) & 2, id & 2);
    output.Position = float4(output.UV * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f), 0.0f, 1.0f);
    return output;
}

float4 FXAAShader(PS_INPUT input) : SV_TARGET
{
    const float2 inverseScreenSize = float2(1.f / gWidth, 1.f / gHeight);

    const float3 pixelColor = gScreen.Sample(gLinearSampler, input.UV).rgb;
    
    // luma value of the current pixel
    const float pixelLuma = toLuma(pixelColor);
    
    // luma values of the direct neighbours
    const float downLuma    = toLuma(gScreen.Sample(gLinearSampler, input.UV, int2( 0, -1)).rgb);
    const float upLuma      = toLuma(gScreen.Sample(gLinearSampler, input.UV, int2( 0,  1)).rgb);
    const float leftLuma    = toLuma(gScreen.Sample(gLinearSampler, input.UV, int2(-1,  0)).rgb);
    const float rightLuma   = toLuma(gScreen.Sample(gLinearSampler, input.UV, int2( 1,  0)).rgb);
    
    // find highest and lowest luma value around pixel
    const float minLuma = min(pixelLuma, min(min(downLuma, upLuma), min(leftLuma, rightLuma)));
    const float maxLuma = max(pixelLuma, max(max(downLuma, upLuma), max(leftLuma, rightLuma)));
    
    const float delta = maxLuma - minLuma;
    
    // compare delta with threshold, skip if smaller
    if (delta < max(EDGE_THRESHOLD_MIN, maxLuma * EDGE_THRESHOLD_MAX))
        return float4(pixelColor, 1.f);
    
    // luma values of cornering neighbours
    const float downLeftLuma    = toLuma(gScreen.Sample(gLinearSampler, input.UV, int2(-1, -1)).rgb);
    const float downRightLuma   = toLuma(gScreen.Sample(gLinearSampler, input.UV, int2( 1, -1)).rgb);
    const float upLeftLuma      = toLuma(gScreen.Sample(gLinearSampler, input.UV, int2(-1,  1)).rgb);
    const float upRightLuma     = toLuma(gScreen.Sample(gLinearSampler, input.UV, int2( 1,  1)).rgb);
    
    // combine edges lumas
    const float downUpLuma      = downLuma + upLuma;
    const float leftRightLuma   = leftLuma + rightLuma;
    
    const float leftCornersLuma     = downLeftLuma + upLeftLuma;
    const float rightCornersLuma    = downRightLuma + upRightLuma;
    const float downCornersLuma     = downLeftLuma + downRightLuma;
    const float upCornersLuma       = upLeftLuma + upRightLuma;
    
    // estimation of the gradent along te horizontal and vertical axis
    const float edgeHorizontal  = abs(-2.f * leftLuma + leftCornersLuma) + abs(-2.f * pixelLuma + downUpLuma)    * 2.f + abs(-2.f * rightLuma + rightCornersLuma);
    const float edgeVertical    = abs(-2.f * upLuma   + upCornersLuma)   + abs(-2.f * pixelLuma + leftRightLuma) * 2.f + abs(-2.f * downLuma  + downCornersLuma);
    
    // check whether edge is horizontal or vertical
    const bool isHorizontal = (edgeHorizontal >= edgeVertical);
    
    // select luma values orthogonal to the edge
    const float luma1 = (isHorizontal) * downLuma + (!isHorizontal) * leftLuma;
    const float luma2 = (isHorizontal) * upLuma   + (!isHorizontal) * rightLuma;
    
    // compute gradient
    const float gradient1 = luma1 - pixelLuma;
    const float gradient2 = luma2 - pixelLuma;
    
    // determine steepest direction
    const bool is1Steeper = abs(gradient1) >= abs(gradient2);
    
    // normalized gradient in corresponding direction
    const float gradientScaled = .25 * max(abs(gradient1), abs(gradient2));
    
    // choose step according to edge direction
    const float step = (is1Steeper * (-2) + 1) * ((isHorizontal) * inverseScreenSize.y 
                                               + (!isHorizontal) * inverseScreenSize.x);
    
    const float localAverageLuma = ( is1Steeper) * .5f * (luma1 + pixelLuma)
                                 + (!is1Steeper) * .5f * (luma2 + pixelLuma);
    
    const float2 currentUV = float2(input.UV.x + (!isHorizontal) * step * .5f,
                                    input.UV.y + ( isHorizontal) * step * .5f);
    
    // offset for each iteration step in the right direction
    const float2 offset = ( isHorizontal) * float2(inverseScreenSize.x, .0f) 
                        + (!isHorizontal) * float2(.0f, inverseScreenSize.y);
    
    // uvs to explore on each side of the edge
    float2 uv1 = currentUV - offset;
    float2 uv2 = currentUV + offset;
    
    // read lumas at both extremities of the segment and compute delta to local average
    float endLuma1 = toLuma(gScreen.Sample(gLinearSampler, uv1).rgb) - localAverageLuma;
    float endLuma2 = toLuma(gScreen.Sample(gLinearSampler, uv2).rgb) - localAverageLuma;
    
    // if the lumas at extremities are larger that the local gradient, we have found the edge
    bool reached1 = abs(endLuma1) >= gradientScaled;
    bool reached2 = abs(endLuma2) >= gradientScaled;
    bool reachedBoth = reached1 && reached2;
    
    // if the edge is not reached, continue;
    uv1 -= (!reached1) * offset;
    uv2 += (!reached2) * offset;
    
    if (!reachedBoth)
    {
        for (uint index = 2; index < ITERATIONS; ++index)
        {
            endLuma1 = (!reached1) * (toLuma(gScreen.Sample(gLinearSampler, uv1).rgb) - localAverageLuma)
                     + ( reached1) * endLuma1;
            endLuma2 = (!reached2) * (toLuma(gScreen.Sample(gLinearSampler, uv2).rgb) - localAverageLuma)
                     + ( reached2) * endLuma2;
            
            reached1 = abs(endLuma1) >= gradientScaled;
            reached2 = abs(endLuma2) >= gradientScaled;
            
            reachedBoth = reached1 && reached2;
            
            uv1 -= (!reached1) * offset * QUALITY(index);
            uv2 += (!reached2) * offset * QUALITY(index);
            
            if (reachedBoth)
                break;
        }
    }
    
    // distanced to found extremities
    const float distance1 = (isHorizontal) ? (input.UV.x - uv1.x) : (input.UV.y - uv1.y);
    const float distance2 = (isHorizontal) ? (uv2.x - input.UV.x) : (uv2.y - input.UV.y);
    
    // closest extremity
    const bool  isDirection1  = distance1 < distance2;
    const float finalDistance = min(distance1, distance2);
    
    // edge length
    const float edgeLength = (distance1 + distance2);
    
    // offset: closest side of the edge
    const float pixelOffset = -finalDistance / edgeLength + .5f;
    
    // check that variations at extremeties are coherent    
    const bool isPixelLumaSmaller = pixelLuma < localAverageLuma;
    
    // If the luma at center is smaller than at its neighbour, the delta luma at each end should be positive (same variation)
    // (in the direction of the closer side of the edge)
    const bool correctVariation = (((isDirection1) ? endLuma1 : endLuma2) < .0f) != isPixelLumaSmaller;
    
    float finalOffset = correctVariation ? pixelOffset : .0f;
    
    // sub-pixel shifting
    // full weighted average of the luma over the 3x3 neighbourhood
    const float averageLuma = (1.f / 12.f) * (2.f * (downUpLuma + leftRightLuma) + leftCornersLuma + rightCornersLuma);
    
    const float subPixelOffset1 = clamp(abs(averageLuma - pixelLuma) / delta, .0f, 1.f);
    const float subPixelOffset2 = (-2.f * subPixelOffset1 + 3.f) * subPixelOffset1 * subPixelOffset1;
    
    const float finalSubPixelOffset = subPixelOffset2 * subPixelOffset2 * SUBPIXEL_QUALITY;
    
    finalOffset = max(finalOffset, finalSubPixelOffset);
    
    const float2 finalUV = float2(input.UV.x + (!isHorizontal) * finalOffset * step,
                                  input.UV.y + ( isHorizontal) * finalOffset * step);
    
    return gScreen.Sample(gLinearSampler, finalUV);
}

technique11 DefaultTechnique
{
    pass P0
    {
        SetRasterizerState(gRasterizerState);
        SetDepthStencilState(gDepthStencilState, 0);
        SetBlendState(gBlendState, float4(.0f, .0f, .0f, .0f), 0xFFFFFFFF);
        SetVertexShader(CompileShader(vs_5_0, VS()));
        SetGeometryShader(NULL);
        SetPixelShader(CompileShader(ps_5_0, FXAAShader()));
    }
}
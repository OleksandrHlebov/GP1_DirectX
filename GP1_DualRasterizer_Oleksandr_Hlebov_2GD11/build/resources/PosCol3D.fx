
float3    gCamera        : CAMERA;
float4x4  gWorldViewProj : WorldViewProjection;
float4x4  gWorld         : WORLD;
Texture2D gDiffuseMap    : DiffuseMap;
Texture2D gNormalMap     : NormalMap;
Texture2D gSpecularMap   : SpecularMap;
Texture2D gGlossMap      : GlossMap;

static const float PI = 3.14159265358979323846264338327950288;

static const float3  gAmbient        = float3(.025f, .025f, .025f);
static const float3  gLightDirection = float3(.577f, -.577f, .577f);
static const float   gLightIntensity = 7.f;
static const float   gShininess      = 25.f;
static const float   gFalloffFactor   = 2.f;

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

SamplerState gPointSampler
{
    Filter = MIN_MAG_MIP_POINT;
    AddressU = Wrap;
    AddressV = Wrap;
};

SamplerState gSampler
{  
    Filter   = MIN_MAG_MIP_POINT;
    AddressU = Wrap;
    AddressV = Wrap;
    MaxAnisotropy = 1;
};

struct VS_INPUT
{
    float3 Position : POSITION;
    float2 UV       : TEXCOORD;
    float3 Normal   : NORMAL;
    float3 Tangent  : TANGENT;
};

struct VS_OUTPUT
{
    float4 Position      : SV_POSITION;
    float4 WorldPosition : WORLD;
    float2 UV            : TEXCOORD;
    float3 Normal        : NORMAL;
    float3 Tangent       : TANGENT;
};

VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output = (VS_OUTPUT) 0;
    output.Position      = mul(float4(input.Position, 1.f), gWorldViewProj);
    output.WorldPosition = mul(float4(input.Position, 1.f), gWorld);
    output.UV            = input.UV;
    output.Normal        = mul(float4(input.Normal , 0.f), gWorld).xyz;
    output.Tangent       = mul(float4(input.Tangent, 0.f), gWorld).xyz;
    
    return output;
}

float3 CalculateLambertDiffuse(VS_OUTPUT input)
{
    float3 colorDiffuse = gDiffuseMap.Sample(gSampler, input.UV).xyz;
    return (gLightIntensity * colorDiffuse / PI);
}

float3 CalculateSampledNormal(VS_OUTPUT input)
{
    const float3 sampledNormal = 2 * gNormalMap.Sample(gPointSampler, input.UV).xyz - float3(1, 1, 1);
    const float3 binormal      = cross(input.Normal, input.Tangent);
    
    float4x4 tangentSpaceAxis = (float4x4) 0;
    tangentSpaceAxis[0] = float4(input.Tangent, 0.f);
    tangentSpaceAxis[1] = float4(binormal, 0.f);
    tangentSpaceAxis[2] = float4(input.Normal, 0.f);
    tangentSpaceAxis[3] = float4((float3) 0, 1.f);

    return mul(float4(sampledNormal, 0.f), tangentSpaceAxis).xyz;
}

float3 CalculatePhong(VS_OUTPUT input, float3 viewDirection, float3 normal)
{
    const float3 r        = normalize(reflect(gLightDirection, normal));
    const float  cos      = max(dot(r, viewDirection), 0.f);
    
    const float3 specular = gSpecularMap.Sample(gPointSampler, input.UV).xyz;
    const float  gloss    = gGlossMap.Sample(gPointSampler, input.UV).r;
    
    return specular * pow(cos, gloss * gShininess);
}

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    const float3 viewDirection    = -normalize(input.WorldPosition.xyz - gCamera);
    const float3 lambertDiffuse   = CalculateLambertDiffuse(input);
    const float3 sampledNormal    = CalculateSampledNormal(input);
    const float3 phong            = CalculatePhong(input, viewDirection, sampledNormal);
    const float  observedArea     = pow(max(dot(-gLightDirection, sampledNormal), 0.f), gFalloffFactor);
    const float3 finalColor       = saturate((lambertDiffuse + phong + gAmbient) * observedArea);
    return float4(finalColor, 1.f);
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
        SetPixelShader(CompileShader(ps_5_0, PS()));
    }
}
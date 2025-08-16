float4x4 gWorldViewProj : WorldViewProjection;
Texture2D gDiffuseMap : DiffuseMap;

RasterizerState gRasterizerState
{
    CullMode = none;
    FrontCounterClockwise = false;
};

DepthStencilState gDepthStencilStateNoWrite
{
    DepthEnable = true;
    DepthWriteMask = zero;
    DepthFunc = less;
};

BlendState gBlendStateEnabled
{
    BlendEnable[0]           = true;
    SrcBlend                 = src_alpha;
    DestBlend                = inv_src_alpha;
    BlendOp                  = add;
    SrcBlendAlpha            = zero;
    DestBlendAlpha           = zero;
    BlendOpAlpha             = add;
    RenderTargetWriteMask[0] = 0x0F;
};

SamplerState gSampler
{
    Filter = MIN_MAG_MIP_POINT;
    AddressU = Wrap;
    AddressV = Wrap;
    MaxAnisotropy = 1;
};

struct VS_INPUT
{
    float3 Position : POSITION;
    float2 UV : TEXCOORD;
    float3 Normal : NORMAL;
    float3 Tangent : TANGENT;
};

struct VS_OUTPUT
{
    float4 Position : SV_POSITION;
    float2 UV : TEXCOORD;
};

VS_OUTPUT VS(VS_INPUT input)
{
    VS_OUTPUT output = (VS_OUTPUT) 0;
    output.Position = mul(float4(input.Position, 1.f), gWorldViewProj);
    output.UV = input.UV;
    
    return output;
}

float4 PS(VS_OUTPUT input) : SV_TARGET
{
    return gDiffuseMap.Sample(gSampler, input.UV);
}

technique11 DefaultTechnique
{
    pass P0
    {
        SetRasterizerState(gRasterizerState);
        SetDepthStencilState(gDepthStencilStateNoWrite, 0);
        SetBlendState(gBlendStateEnabled, float4(.0f, .0f, .0f, .0f), 0xFFFFFFFF);
        SetVertexShader(CompileShader(vs_5_0, VS()));
        SetGeometryShader(NULL);
        SetPixelShader(CompileShader(ps_5_0, PS()));
    }
}
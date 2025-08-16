#include "FlatEffect.h"

FlatEffect::FlatEffect(ID3D11Device* pDevice, const std::wstring& assetFile) :
	BaseEffect(pDevice, assetFile),
	m_pDiffuseMapVariable{ m_pEffect->GetVariableByName("gDiffuseMap")->AsShaderResource() },
	m_pRasterizerVariable{ m_pEffect->GetVariableByName("gRasterizerState")->AsRasterizer() },
	m_pMatWorldViewProjVariable{ m_pEffect->GetVariableByName("gWorldViewProj")->AsMatrix() },
	m_pSamplerVariable{ m_pEffect->GetVariableByName("gSampler")->AsSampler() }
{
	if (!m_pSamplerVariable->IsValid())
	{
		std::wcout << L"m_pSamplerVariable not valid \n";
	}
	if (!m_pMatWorldViewProjVariable->IsValid())
	{
		std::wcout << L"m_pMatWorldViewProjVariable not valid \n";
	}
	if (!m_pRasterizerVariable->IsValid())
	{
		std::wcout << L"m_pRasterizerVariable not valid! \n";
	}
	if (!m_pDiffuseMapVariable->IsValid())
	{
		std::wcout << L"m_pDiffuseMapVariable not valid! \n";
	}
}

void FlatEffect::SetDiffuseMap(Texture* pDiffuseTexture)
{
	if (m_pDiffuseMapVariable)
		m_pDiffuseMapVariable->SetResource(pDiffuseTexture->GetSRV());
}

void FlatEffect::SetWorldViewProjMatrix(const Matrix& matrix)
{
	m_pMatWorldViewProjVariable->SetMatrix(reinterpret_cast<const float*>(&matrix));
}

void FlatEffect::SetFilterMode(ID3D11Device* pDevice, D3D11_FILTER filter)
{
	ID3D11SamplerState* sampState;
	D3D11_SAMPLER_DESC sampDesc;

	m_pSamplerVariable->GetSampler(0, &sampState);
	sampState->GetDesc(&sampDesc);
	sampState->Release();

	sampDesc.Filter = filter;

	pDevice->CreateSamplerState(&sampDesc, &sampState);
	m_pSamplerVariable->SetSampler(0, sampState);
	sampState->Release();
}

void FlatEffect::SetAnisotropy(ID3D11Device* pDevice, int newValue)
{
	ID3D11SamplerState* sampState;
	D3D11_SAMPLER_DESC sampDesc;

	m_pSamplerVariable->GetSampler(0, &sampState);
	sampState->GetDesc(&sampDesc);
	sampState->Release();

	sampDesc.MaxAnisotropy = newValue;

	pDevice->CreateSamplerState(&sampDesc, &sampState);
	m_pSamplerVariable->SetSampler(0, sampState);
	sampState->Release();
}

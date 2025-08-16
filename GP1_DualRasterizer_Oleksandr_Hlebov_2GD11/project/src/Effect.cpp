#include "Effect.h"

FullEffect::FullEffect(ID3D11Device* pDevice, const std::wstring& assetFile) :
	FlatEffect(pDevice, assetFile),
	m_pMatWorldVariable			{ m_pEffect->GetVariableByName("gWorld")->AsMatrix() },
	m_pVecCameraVariable		{ m_pEffect->GetVariableByName("gCamera")->AsVector() },
	m_pNormalMapVariable		{ m_pEffect->GetVariableByName("gNormalMap")->AsShaderResource() },
	m_pSpecularMapVariable		{ m_pEffect->GetVariableByName("gSpecularMap")->AsShaderResource() },
	m_pGlossMapVariable			{ m_pEffect->GetVariableByName("gGlossMap")->AsShaderResource() }
{
	if (!m_pGlossMapVariable->IsValid())
	{
		std::wcout << L"m_pGlossMapVariable not valid \n";
	}
	if (!m_pSpecularMapVariable->IsValid())
	{
		std::wcout << L"m_pSpecularMapVariable not valid \n";
	}
	if (!m_pNormalMapVariable->IsValid())
	{
		std::wcout << L"m_pNormalMapVariable not valid \n";
	}
	if (!m_pVecCameraVariable->IsValid())
	{
		std::wcout << L"m_pVecCameraVariable not valid \n";
	}
	if (!m_pMatWorldVariable->IsValid())
	{
		std::wcout << L"m_pMatWorldVariable not valid \n";
	}
}

void FullEffect::SetWorldMatrix(const Matrix& matrix)
{
	m_pMatWorldVariable->SetMatrix(reinterpret_cast<const float*>(&matrix));
}

void FullEffect::SetCameraPosition(const Vector3& position)
{
	m_pVecCameraVariable->SetRawValue(reinterpret_cast<const float*>(&position), 0, 12);
}

void FullEffect::SetNormalMap(Texture* pNormalTexture)
{
	if (m_pNormalMapVariable)
		m_pNormalMapVariable->SetResource(pNormalTexture->GetSRV());
}

void FullEffect::SetSpecularMap(Texture* pSpecularTexture)
{
	if (m_pSpecularMapVariable)
		m_pSpecularMapVariable->SetResource(pSpecularTexture->GetSRV());
}

void FullEffect::SetGlossMap(Texture* pGlossTexture)
{
	if (m_pGlossMapVariable)
		m_pGlossMapVariable->SetResource(pGlossTexture->GetSRV());
}

void FullEffect::SetCullMode(ID3D11Device* pDevice, D3D11_CULL_MODE cullmode)
{
	D3D11_RASTERIZER_DESC pDesc{};
	m_pRasterizerVariable->GetBackingStore(0, &pDesc);

	pDesc.CullMode = cullmode;

	ID3D11RasterizerState* state;

	pDevice->CreateRasterizerState(&pDesc, &state);

	m_pRasterizerVariable->SetRasterizerState(0, state);
	state->Release();
}


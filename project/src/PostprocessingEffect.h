#pragma once
#include "pch.h"
// for fxaa source implementation
// references used:
// https://github.com/choi303/FXAA
// https://gamedev.stackexchange.com/questions/114088/full-screen-quad-in-the-hlsl-directx-11

class PostprocessingEffect final : public BaseEffect
{
public:
	PostprocessingEffect(ID3D11Device* pDevice, const std::wstring& assetFile) :
		BaseEffect(pDevice, assetFile),
		m_pSRVVariable		{ m_pEffect->GetVariableByName("gScreen")->AsShaderResource() },
		m_pWidthVariable	{ m_pEffect->GetVariableByName("gWidth") },
		m_pHeightVariable	{ m_pEffect->GetVariableByName("gHeight") }
	{
		if (!m_pHeightVariable->IsValid())
			std::wcout << L"m_pHeightVariable is not valid \n";
		if (!m_pWidthVariable->IsValid())
			std::wcout << L"m_pWidthVariable is not valid \n";
		if (!m_pSRVVariable->IsValid())
			std::wcout << L"m_pSRVVariable is not valid \n";
	}
	~PostprocessingEffect() = default;
	
	PostprocessingEffect(const PostprocessingEffect&) 				= delete;
	PostprocessingEffect(PostprocessingEffect&&) noexcept 			= delete;
	PostprocessingEffect& operator=(const PostprocessingEffect&) 	 	= delete;
	PostprocessingEffect& operator=(PostprocessingEffect&&) noexcept 	= delete;

	void SetResource(ID3D11ShaderResourceView* pSRV)
	{
		m_pSRVVariable->SetResource(pSRV);
	}

	void SetWidth(float width) { m_pWidthVariable->SetRawValue(&width, 0, 4); }
	void SetHeight(float height) { m_pHeightVariable->SetRawValue(&height, 0, 4); }

private:
	ID3DX11EffectShaderResourceVariable* m_pSRVVariable;
	ID3DX11EffectVariable* m_pWidthVariable;
	ID3DX11EffectVariable* m_pHeightVariable;
};
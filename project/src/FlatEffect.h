#pragma once
#include "pch.h"
#include "BaseEffect.h"
#include "Texture.h"

class FlatEffect : public BaseEffect
{
public:
	FlatEffect(ID3D11Device* pDevice, const std::wstring& assetFile);
	~FlatEffect() = default;
	
	FlatEffect(const FlatEffect&) 					= delete;
	FlatEffect(FlatEffect&&) noexcept 				= delete;
	FlatEffect& operator=(const FlatEffect&) 	 	= delete;
	FlatEffect& operator=(FlatEffect&&) noexcept 	= delete;

	void SetDiffuseMap(Texture* pDiffuseTexture);
	void ToggleAntiAliasing(ID3D11Device* pDevice);

	void SetWorldViewProjMatrix(const Matrix& matrix);

	void SetFilterMode(ID3D11Device* pDevice, D3D11_FILTER filter);
	void SetAnisotropy(ID3D11Device* pDevice, int newValue);

protected:
	ID3DX11EffectShaderResourceVariable* m_pDiffuseMapVariable;
	ID3DX11EffectRasterizerVariable* m_pRasterizerVariable;
	ID3DX11EffectMatrixVariable* m_pMatWorldViewProjVariable;
	ID3DX11EffectSamplerVariable* m_pSamplerVariable;
};
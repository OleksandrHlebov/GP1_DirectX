#pragma once
#include "pch.h"
#include "FlatEffect.h"
#include "Matrix.h"
#include "Texture.h"

using namespace dae;

class FullEffect final : public FlatEffect
{
public:
	FullEffect(ID3D11Device* pDevice, const std::wstring& assetFile);
	
	FullEffect(const FullEffect&) 				 = delete;
	FullEffect(FullEffect&&) noexcept 			 = delete;
	FullEffect& operator=(const FullEffect&) 	 = delete;
	FullEffect& operator=(FullEffect&&) noexcept = delete;

	void SetWorldMatrix(const Matrix& matrix);
	void SetCameraPosition(const Vector3& position);
	void SetNormalMap(Texture* pNormalTexture);
	void SetSpecularMap(Texture* pSpecularTexture);
	void SetGlossMap(Texture* pGlossTexture);
	void SetCullMode(ID3D11Device* pDevice, D3D11_CULL_MODE cullmode);
	
private:
	ID3DX11EffectMatrixVariable*		 m_pMatWorldVariable;
	ID3DX11EffectVectorVariable*		 m_pVecCameraVariable;
	ID3DX11EffectShaderResourceVariable* m_pNormalMapVariable;
	ID3DX11EffectShaderResourceVariable* m_pSpecularMapVariable;
	ID3DX11EffectShaderResourceVariable* m_pGlossMapVariable;
};
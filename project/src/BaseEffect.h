#pragma once
#include "pch.h"
#include "Matrix.h"

using namespace dae;

class BaseEffect
{
public:
	BaseEffect(ID3D11Device* pDevice, const std::wstring& assetFile);
	virtual ~BaseEffect();
	
	BaseEffect(const BaseEffect&) 					= delete;
	BaseEffect(BaseEffect&&) noexcept 				= delete;
	BaseEffect& operator=(const BaseEffect&) 	 	= delete;
	BaseEffect& operator=(BaseEffect&&) noexcept 	= delete;

	static ID3DX11Effect* LoadEffect(ID3D11Device* pDevice, const std::wstring& assetFile);

	ID3DX11Effect*			GetEffect()		{ return m_pEffect; }
	ID3DX11EffectTechnique* GetTechnique()	{ return m_pTechnique; }


protected:
	ID3DX11Effect* m_pEffect;
	ID3DX11EffectTechnique* m_pTechnique;
};
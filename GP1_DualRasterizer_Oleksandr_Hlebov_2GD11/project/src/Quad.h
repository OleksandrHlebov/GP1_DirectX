#pragma once
#include "pch.h"
#include "PostprocessingEffect.h"

class Quad
{
public:
	Quad(ID3D11Device* pDevice, int width, int height) :
		m_pEffect{ new PostprocessingEffect(pDevice, L"resources/FXAA.fx") },
		m_Width{ width },
		m_Height{ height }
	{
		m_pEffect->SetWidth((float)width);
		m_pEffect->SetHeight((float)height);

		D3D11_TEXTURE2D_DESC textureDesc = {};
		textureDesc.Width = m_Width;
		textureDesc.Height = m_Height;
		textureDesc.MipLevels = 1;
		textureDesc.ArraySize = 1;
		textureDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Usage = D3D11_USAGE_DEFAULT;
		textureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
		textureDesc.CPUAccessFlags = 0;
		textureDesc.MiscFlags = 0;

		HRESULT hr = pDevice->CreateTexture2D(&textureDesc, nullptr, &m_pTexture);
		if (FAILED(hr))
			return;

		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc;
		srvDesc.Format = textureDesc.Format;
		srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MostDetailedMip = 0;
		srvDesc.Texture2D.MipLevels = 1;
		hr = pDevice->CreateShaderResourceView(m_pTexture, &srvDesc, &m_pTextureView);
		if (FAILED(hr))
			return;

		D3D11_RENDER_TARGET_VIEW_DESC rtvDesc{};
		rtvDesc.Format = textureDesc.Format;
		rtvDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
		rtvDesc.Texture2D = D3D11_TEX2D_RTV{ 0 };
		hr = pDevice->CreateRenderTargetView(m_pTexture, &rtvDesc, &m_pRenderTargetView);
		if (FAILED(hr))
			return;
	}
	~Quad()
	{
		m_pRenderTargetView->Release();
		m_pTextureView->Release();
		m_pTexture->Release();
		delete m_pEffect;
	}
	
	Quad(const Quad&) 					= delete;
	Quad(Quad&&) noexcept 				= delete;
	Quad& operator=(const Quad&) 	 	= delete;
	Quad& operator=(Quad&&) noexcept 	= delete;

	void Render(ID3D11DeviceContext* pDeviceContext) const
	{
		// set texture view to which the scene was rendered to as a resource
		m_pEffect->SetResource(m_pTextureView);

		D3DX11_TECHNIQUE_DESC techDesc{};
		m_pEffect->GetTechnique()->GetDesc(&techDesc);
		for (UINT p = 0; p < techDesc.Passes; ++p)
		{
			m_pEffect->GetTechnique()->GetPassByIndex(p)->Apply(0, pDeviceContext);
			// "quad" is actually a large triangle that goes past screen
			// proof of performance benefit
			// https://wallisc.github.io/rendering/2021/04/18/Fullscreen-Pass.html
			pDeviceContext->Draw(3, 0);
		}
	}

	ID3D11RenderTargetView** GetRenderTarget() { return &m_pRenderTargetView; }

private:
	int m_Width;
	int m_Height;

	PostprocessingEffect* m_pEffect;

	ID3D11Texture2D* m_pTexture;

	ID3D11ShaderResourceView* m_pTextureView;
	ID3D11RenderTargetView* m_pRenderTargetView;
};

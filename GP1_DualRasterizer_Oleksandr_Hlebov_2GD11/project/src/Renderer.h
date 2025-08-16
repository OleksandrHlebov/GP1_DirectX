#pragma once
#include "Camera.h"
#include "Texture.h"
#include "Datatypes.h"
#include "Quad.h"

struct SDL_Window;
struct SDL_Surface;

enum class FilterMode
{
	Point, Linear, Anisotropic
};

enum class ShadingMode 
{
	OA, Diffuse, Specular, Combined
};

enum class CullMode
{
	None, Backface, Frontface
};

namespace dae
{
	class Renderer final
	{
	public:
		Renderer(SDL_Window* pWindow);
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer(Renderer&&) noexcept = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer& operator=(Renderer&&) noexcept = delete;

		void Update(const Timer* pTimer);

		void ToggleRotation();
		void ToggleUniformColor();
		void CycleCullMode();

		// directx
		void RenderHardware() const;

		void SwitchFilterMode();
		void SwitchAnisotropy();
		void ToggleFireFX();
		void ToggleFXAA();

		// software
		void RenderSoftware() const;

		void ToggleNormalMap();
		void ToggleDepth();
		void ToggleBoundingBoxes();
		void CycleShadingMode();

	private:
		//Shared
		SDL_Window* m_pWindow{};

		int m_Width{};
		int m_Height{};

		bool m_IsInitialized{ false };
		bool m_Rotate{ true };
		bool m_UseUniformColor{};

		float m_Rotation{};

		inline static const float UNIFORM_COLOR[4]{ .1f, .1f, .1f, 1.f };

		Mesh*		m_pVehicleMesh;
		Camera		m_Camera;
		Texture*	m_pVehicleDiffuse;
		Texture*	m_pVehicleNormal;
		Texture*	m_pVehicleSpecular;
		Texture*	m_pVehicleGloss;
		CullMode	m_Cullmode{ CullMode::Backface };

		//DIRECTX
		HRESULT InitializeDirectX();
		//...
		ID3D11Device*			m_pDevice;
		ID3D11DeviceContext*	m_pDeviceContext;
		ID3D11Texture2D*		m_pDepthStencilBuffer;
		ID3D11DepthStencilView* m_pDepthStencilView;
		IDXGISwapChain*			m_pSwapChain;
		ID3D11Resource*			m_pRenderTargetBuffer;
		ID3D11RenderTargetView* m_pRenderTargetView;

		bool		m_RenderFireFX{ true };
		Quad*		m_pQuad;
		Mesh*		m_pFireMesh;
		Texture*	m_pFireDiffuse;
		UINT	    m_MaxAnisotropy{ 1 };
		FilterMode  m_FilterMode{};

		//Software
		void VertexTransformationFunction(Mesh& mesh) const;
		void TransformToScreenspace(Vertex_Out& vertex) const;
		void ShadePixel(const Vertex_Out& v) const;

		float* m_pDepthBufferPixels{};
		bool m_RenderBoundingBoxes{};
		bool m_DrawDepth{ false };
		bool m_UseNormalMap{ true };
		SDL_Surface* m_pFrontBuffer{ nullptr };
		SDL_Surface* m_pBackBuffer{ nullptr };
		uint32_t* m_pBackBufferPixels{};
		ShadingMode m_ShadingMode{ ShadingMode::Combined };
		Matrix m_Translation{};
		bool m_EnableFXAA{ false };
	};
}

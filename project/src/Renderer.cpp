#include "pch.h"
#include "Renderer.h"
#include "Datatypes.h"
#include "Utils.h"

namespace dae {

	Renderer::Renderer(SDL_Window* pWindow) :
		m_pWindow(pWindow)
	{
		//Initialize
		SDL_GetWindowSize(pWindow, &m_Width, &m_Height);

		//Initialize software
		m_pFrontBuffer = SDL_GetWindowSurface(pWindow);
		m_pBackBuffer = SDL_CreateRGBSurface(0, m_Width, m_Height, 32, 0, 0, 0, 0);
		m_pBackBufferPixels = (uint32_t*)m_pBackBuffer->pixels;

		m_pDepthBufferPixels = new float[m_Width * m_Height];

		//Initialize DirectX pipeline
		const HRESULT result = InitializeDirectX();
		if (result == S_OK)
		{
			m_IsInitialized = true;
			std::cout << "DirectX is initialized and ready!\n";
		}
		else
		{
			std::cout << "DirectX initialization failed!\n";
		}

		m_pVehicleDiffuse	= Texture::LoadFromFile("resources/vehicle_diffuse.png"	, m_pDevice);
		m_pVehicleNormal	= Texture::LoadFromFile("resources/vehicle_normal.png"	, m_pDevice);
		m_pVehicleSpecular	= Texture::LoadFromFile("resources/vehicle_specular.png", m_pDevice);
		m_pVehicleGloss		= Texture::LoadFromFile("resources/vehicle_gloss.png"	, m_pDevice);
		m_pFireDiffuse		= Texture::LoadFromFile("resources/fireFX_diffuse.png"	, m_pDevice);

		m_pDeviceContext->GenerateMips(m_pVehicleDiffuse->GetSRV());
		m_pVehicleMesh = new Mesh(EffectType::Full);
		Utils::ParseOBJ("resources/vehicle.obj", m_pVehicleMesh->vertices, m_pVehicleMesh->indices);
		m_pVehicleMesh->Initialize(m_pDevice);
		m_pVehicleMesh->SetDiffuse(m_pVehicleDiffuse);
		m_pVehicleMesh->SetNormal(m_pVehicleNormal);
		m_pVehicleMesh->SetSpecular(m_pVehicleSpecular);
		m_pVehicleMesh->SetGloss(m_pVehicleGloss);
		m_Translation = Matrix::CreateTranslation(0, 0, 50.f);

		m_pFireMesh = new Mesh(EffectType::Transparency);
		Utils::ParseOBJ("resources/fireFX.obj", m_pFireMesh->vertices, m_pFireMesh->indices);
		m_pFireMesh->Initialize(m_pDevice);
		m_pFireMesh->SetDiffuse(m_pFireDiffuse);

		m_pQuad = new Quad{ m_pDevice, m_Width, m_Height };

		m_Camera.Initialize(45.f, { .0f, .0f, .0f }, m_Width / (float)m_Height);
	}

	Renderer::~Renderer()
	{
		delete[] m_pDepthBufferPixels;
		m_pRenderTargetView->Release();
		m_pRenderTargetBuffer->Release();
		m_pSwapChain->Release();
		m_pDepthStencilView->Release();
		m_pDepthStencilBuffer->Release();

		if (m_pDeviceContext)
		{
			m_pDeviceContext->ClearState();
			m_pDeviceContext->Flush();
			m_pDeviceContext->Release();
		}
		m_pDevice->Release();
		delete m_pFireDiffuse;
		delete m_pVehicleGloss;
		delete m_pVehicleSpecular;
		delete m_pVehicleNormal;
		delete m_pVehicleDiffuse;
		delete m_pFireMesh;
		delete m_pQuad;
		delete m_pVehicleMesh;
	}

	void Renderer::Update(const Timer* pTimer)
	{
		const float rotationSpeed{ (float)M_PI / 4 };
		m_Camera.Update(pTimer);
		m_Rotation += pTimer->GetElapsed() * rotationSpeed * m_Rotate;
		m_pVehicleMesh->worldMatrix = Matrix::CreateRotationY(m_Rotation) * m_Translation;
		m_pFireMesh->worldMatrix = Matrix::CreateRotationY(m_Rotation) * m_Translation;
	}

	void Renderer::RenderHardware() const
{
		if (!m_IsInitialized)
			return;
		constexpr float color[4] = { .39f, .59f, .93f, 1.f };
		if (!m_EnableFXAA)
		{
			if (!m_UseUniformColor)
				m_pDeviceContext->ClearRenderTargetView(m_pRenderTargetView, color);
			else
				m_pDeviceContext->ClearRenderTargetView(m_pRenderTargetView, UNIFORM_COLOR);
		}
		else
		{
			// set device context to render into a render target view of a quad
			m_pDeviceContext->OMSetRenderTargets(1u, m_pQuad->GetRenderTarget(), m_pDepthStencilView);

			// clear internal quad render target
			if (!m_UseUniformColor)
				m_pDeviceContext->ClearRenderTargetView(*m_pQuad->GetRenderTarget(), color);
			else
				m_pDeviceContext->ClearRenderTargetView(*m_pQuad->GetRenderTarget(), UNIFORM_COLOR);
		}
		m_pDeviceContext->ClearDepthStencilView(m_pDepthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.f, 0);

		m_pVehicleMesh->Render(m_pDeviceContext, m_Camera);
		if (m_RenderFireFX) m_pFireMesh->Render(m_pDeviceContext, m_Camera);

		if (m_EnableFXAA)
		{
			// reset render target to swap chain
			m_pDeviceContext->OMSetRenderTargets(1u, &m_pRenderTargetView, m_pDepthStencilView);

			// render quad with fxaa applied to swap chain
			m_pQuad->Render(m_pDeviceContext);

			// reset shader resources to null to avoid warning
			// ID3D11Device::OMSetRenderTargets: Resource being set to OM RenderTarget slot 0 is still bound on input! [ STATE_SETTING WARNING #9: DEVICE_OMSETRENDERTARGETS_HAZARD ]
			ID3D11ShaderResourceView* null[]{ nullptr };
			m_pDeviceContext->PSSetShaderResources(0, 1, null);
		}

		m_pSwapChain->Present(0, 0);
		
	}

	void Renderer::CycleCullMode()
	{
		std::wcout << "Cullmode is set to ";
		D3D11_CULL_MODE cullmode{};
		switch (m_Cullmode)
		{
		case CullMode::None:
			std::wcout << "Backface";
			m_Cullmode = CullMode::Backface;
			cullmode = D3D11_CULL_BACK;
			break;
		case CullMode::Backface:
			std::wcout << "Frontface";
			m_Cullmode = CullMode::Frontface;
			cullmode = D3D11_CULL_FRONT;
			break;
		case CullMode::Frontface:
			std::wcout << "None";
			m_Cullmode = CullMode::None;
			cullmode = D3D11_CULL_NONE;
			break;
		default:
			break;
		}
		m_pVehicleMesh->SetCullmode(m_pDevice, cullmode);
		std::wcout << " [SHARED]\n";
	}

	void Renderer::RenderSoftware() const
	{
		SDL_LockSurface(m_pBackBuffer);

		constexpr Uint8 color[3]{ 100, 100, 100 };

		auto& mesh = *m_pVehicleMesh;
		for (int index{}; index < m_Width * m_Height; ++index)
		{
			m_pDepthBufferPixels[index] = FLT_MAX;
		}
		const Uint8 r{ Uint8(m_UseUniformColor * UNIFORM_COLOR[0] * 255 +
							!m_UseUniformColor * color[0]) };
		const Uint8 g{ Uint8(m_UseUniformColor * UNIFORM_COLOR[1] * 255 +
							!m_UseUniformColor * color[1]) };
		const Uint8 b{ Uint8(m_UseUniformColor * UNIFORM_COLOR[2] * 255 +
							!m_UseUniformColor * color[2]) };
		SDL_FillRect(m_pBackBuffer, &m_pBackBuffer->clip_rect, SDL_MapRGB(m_pBackBuffer->format, r, g, b));

		VertexTransformationFunction(mesh);

		const bool isStrip{ mesh.primitiveTopology == PrimitiveTopology::TriangleStrip };
		const int triangleNr{ (isStrip) ? (int)mesh.indices.size() - 2 : (int)mesh.indices.size() };
		for (int index{}; index < triangleNr; index += (isStrip) ? 1 : 3)
		{
			Vertex_Out v0{ mesh.vertices_out[mesh.indices[index]] };
			Vertex_Out v1{ mesh.vertices_out[mesh.indices[index + 1]] };
			Vertex_Out v2{ mesh.vertices_out[mesh.indices[index + 2]] };
			if ((isStrip && index % 2) || m_Cullmode == CullMode::Frontface) std::swap(v1, v2);

			bool render{ false };

			if (v0.position.w < .0f) continue;
			if (v1.position.w < .0f) continue;
			if (v2.position.w < .0f) continue;

			if (abs(v0.position.x) < 1.f || abs(v0.position.y) < 1.f || v0.position.z < 1.f) render = true;
			else
			if (abs(v1.position.x) < 1.f || abs(v1.position.y) < 1.f || v1.position.z < 1.f) render = true;
			else
			if (abs(v2.position.x) < 1.f || abs(v2.position.y) < 1.f || v2.position.z < 1.f) render = true;

			if (!render) continue;

			TransformToScreenspace(v0);
			TransformToScreenspace(v1);
			TransformToScreenspace(v2);

			const int leftMost	 = (int)std::clamp((int)std::min({ v0.position.x, v1.position.x, v2.position.x }), 0, m_Width - 1);
			const int rightMost	 = (int)std::clamp((int)std::max({ v0.position.x, v1.position.x, v2.position.x }), 0, m_Width - 1);
			const int bottomMost = (int)std::clamp((int)std::min({ v0.position.y, v1.position.y, v2.position.y }), 0, m_Height - 1);
			const int topMost	 = (int)std::clamp((int)std::max({ v0.position.y, v1.position.y, v2.position.y }), 0, m_Height - 1);

			const int pxStart{ leftMost };
			const int pyStart{ bottomMost };
			const int pxEnd{ rightMost };
			const int pyEnd{ topMost };

			for (int px{ pxStart }; px <= pxEnd; ++px)
			{
				for (int py{ pyStart }; py <= pyEnd; ++py)
				{
					if (m_RenderBoundingBoxes)
					{
						m_pBackBufferPixels[int(px) + (int(py) * m_Width)] = SDL_MapRGB(m_pBackBuffer->format,
							static_cast<uint8_t>(255),
							static_cast<uint8_t>(255),
							static_cast<uint8_t>(255));
						continue;
					}
					Vector2 P{ px + .5f, py + .5f };

					float w0{}, w1{}, w2{};
					{
						const Vector2 e{ (v2.position - v1.position).GetXY() };
						const Vector2 p{ P - v1.position.GetXY() };

						w0 = Vector2::Cross(e, p);

						if (w0 <= 0 && m_Cullmode != CullMode::None) continue;
					}
					{
						const Vector2 e{ (v0.position - v2.position).GetXY() };
						const Vector2 p{ P - v2.position.GetXY() };

						w1 = Vector2::Cross(e, p);

						if (w1 <= 0 && m_Cullmode != CullMode::None) continue;
					}
					{
						const Vector2 e{ (v1.position - v0.position).GetXY() };
						const Vector2 p{ P - v0.position.GetXY() };

						w2 = Vector2::Cross(e, p);

						if (w2 <= 0 && m_Cullmode != CullMode::None) continue;
					}

					if (m_Cullmode == CullMode::None)
						if (signbit(w0) != signbit(w1) || signbit(w1) != signbit(w2))
							continue;

					const float totalArea{ w0 + w1 + w2 };

					w0 /= totalArea;
					w1 /= totalArea;
					w2 /= totalArea;

					const float depth{ 1 / (w0 / v0.position.z + w1 / v1.position.z + w2 / v2.position.z) };
					const float interpolatedW{ 1 / (w0 * v0.position.w + w1 * v1.position.w + w2 * v2.position.w) };
					// depth check
					if (m_pDepthBufferPixels[px + py * m_Width] < depth || depth < .0f || depth > 1.f) continue;
					m_pDepthBufferPixels[px + py * m_Width] = depth;

					Vertex_Out intersection{ { P.x, P.y, depth, interpolatedW },
						(v0.uv * v0.position.w * w0 + v1.uv * v1.position.w * w1 + v2.uv * v2.position.w * w2) * interpolatedW,
						v0.normal * w0 + v1.normal * w1 + v2.normal * w2,
						v0.tangent * w0 + v1.tangent * w1 + v2.tangent * w2,
						v0.viewDirection * w0 + v1.viewDirection * w1 + v2.viewDirection * w2
					};

					ShadePixel(intersection);
				}
			}
		}
		SDL_UnlockSurface(m_pBackBuffer);
		SDL_BlitSurface(m_pBackBuffer, 0, m_pFrontBuffer, 0);
		SDL_UpdateWindowSurface(m_pWindow);
	}

	void Renderer::ToggleRotation()
	{
		m_Rotate = !m_Rotate;

		std::wcout << "Rotation is " << ((m_Rotate) ? "ON" : "OFF") << " [SHARED]\n";
	}

	void Renderer::ToggleUniformColor()
	{
		m_UseUniformColor = !m_UseUniformColor;

		std::wcout << "Use Uniform Color is " << ((m_UseUniformColor) ? "ON" : "OFF") << " [SHARED]\n";
	}

	void Renderer::ToggleNormalMap()
	{
		m_UseNormalMap = !m_UseNormalMap;

		std::wcout << "Use Normal Maps is " << ((m_UseNormalMap) ? "ON" : "OFF") << " [SOFTWARE]\n";
	}

	void Renderer::CycleShadingMode()
	{
		std::wcout << "Current shading mode is ";

		switch (m_ShadingMode)
		{
		case ShadingMode::Combined:
			m_ShadingMode = ShadingMode::OA;
			std::wcout << "Observed Area";
			break;
		case ShadingMode::OA:
			m_ShadingMode = ShadingMode::Diffuse;
			std::wcout << "Diffuse";
			break;
		case ShadingMode::Diffuse:
			m_ShadingMode = ShadingMode::Specular;
			std::wcout << "Specular";
			break;
		case ShadingMode::Specular:
			m_ShadingMode = ShadingMode::Combined;
			std::wcout << "Combined";
			break;
		}

		std::wcout << " [SOFTWARE]\n";
	}

	HRESULT Renderer::InitializeDirectX()
	{
		D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_11_1;
		uint32_t createDeviceFlags = 0;
#if defined(DEBUG) || defined(_DEBUG)
		createDeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

		HRESULT result = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, 0,
			createDeviceFlags, &featureLevel, 1,
			D3D11_SDK_VERSION, &m_pDevice, 
			nullptr, &m_pDeviceContext);

		IDXGIFactory1* pDxgiFactory{};
		result = CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&pDxgiFactory));
		
		if FAILED(result)
			return result;

		DXGI_SWAP_CHAIN_DESC swapChainDesc{};
		swapChainDesc.BufferDesc.Width = m_Width;
		swapChainDesc.BufferDesc.Height = m_Height;
		swapChainDesc.BufferDesc.RefreshRate.Numerator = 1;
		swapChainDesc.BufferDesc.RefreshRate.Denominator = 60;
		swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		swapChainDesc.BufferDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
		swapChainDesc.BufferDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.SampleDesc.Quality = 0;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = 1;
		swapChainDesc.Windowed = true;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
		swapChainDesc.Flags = 0;

		SDL_SysWMinfo sysWMInfo{};
		SDL_GetVersion(&sysWMInfo.version);
		SDL_GetWindowWMInfo(m_pWindow, &sysWMInfo);
		swapChainDesc.OutputWindow = sysWMInfo.info.win.window;

		result = pDxgiFactory->CreateSwapChain(m_pDevice, &swapChainDesc, &m_pSwapChain);
		if (FAILED(result))
			return result;

		D3D11_TEXTURE2D_DESC depthStencilDesc{};
		depthStencilDesc.Width = m_Width;
		depthStencilDesc.Height = m_Height;
		depthStencilDesc.MipLevels = 1;
		depthStencilDesc.ArraySize = 1;
		depthStencilDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depthStencilDesc.SampleDesc.Count = 1;
		depthStencilDesc.SampleDesc.Quality = 0;
		depthStencilDesc.Usage = D3D11_USAGE_DEFAULT;
		depthStencilDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
		depthStencilDesc.CPUAccessFlags = 0;
		depthStencilDesc.MiscFlags = 0;
		
		D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc{};
		depthStencilViewDesc.Format = depthStencilDesc.Format;
		depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
		depthStencilViewDesc.Texture2D.MipSlice = 0;
		result = m_pDevice->CreateTexture2D(&depthStencilDesc, nullptr, &m_pDepthStencilBuffer);
		if (FAILED(result))
			return result;
		result = m_pDevice->CreateDepthStencilView(m_pDepthStencilBuffer, &depthStencilViewDesc, &m_pDepthStencilView);
		if (FAILED(result))
			return result;

		result = m_pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&m_pRenderTargetBuffer));
		if (FAILED(result))
			return result;

		result = m_pDevice->CreateRenderTargetView(m_pRenderTargetBuffer, nullptr, &m_pRenderTargetView);
		if (FAILED(result))
			return result;

		m_pDeviceContext->OMSetRenderTargets(1, &m_pRenderTargetView, m_pDepthStencilView);

		D3D11_VIEWPORT viewport{};
		viewport.Width = static_cast<float>(m_Width);
		viewport.Height = static_cast<float>(m_Height);
		viewport.TopLeftX = .0f;
		viewport.TopLeftY = .0f;
		viewport.MinDepth = .0f;
		viewport.MaxDepth = 1.f;
		m_pDeviceContext->RSSetViewports(1, &viewport);

		if (pDxgiFactory)
			pDxgiFactory->Release();

		return S_OK;
	}

	void Renderer::VertexTransformationFunction(Mesh& mesh) const
	{
		const Matrix finalTransform = (mesh.worldMatrix * m_Camera.viewMatrix * m_Camera.projectionMatrix);
		mesh.vertices_out.clear();
		mesh.vertices_out.reserve(mesh.vertices.size());
		for (const auto& vertex : mesh.vertices)
		{
			Vertex_Out vertex_out
			{
				Vector4(vertex.position, .0f),
				vertex.uv,
				mesh.worldMatrix.TransformVector(vertex.normal),
				mesh.worldMatrix.TransformVector(vertex.tangent)
			};

			vertex_out.position = finalTransform.TransformPoint(vertex_out.position);
			vertex_out.position.w = 1 / vertex_out.position.w;
			vertex_out.position.x *= vertex_out.position.w;
			vertex_out.position.y *= vertex_out.position.w;
			vertex_out.position.z *= vertex_out.position.w;
			vertex_out.viewDirection = -(mesh.worldMatrix.TransformPoint(vertex.position) - m_Camera.origin).Normalized();

			mesh.vertices_out.emplace_back(vertex_out);
		}
	}

	void Renderer::TransformToScreenspace(Vertex_Out& vertex) const
	{
		vertex.position = Vector4{ (vertex.position.x + 1) * .5f * m_Width, (1 - vertex.position.y) * .5f * m_Height, vertex.position.z, vertex.position.w };
	}

	void Renderer::ShadePixel(const Vertex_Out& v) const
	{
		const ColorRGB	ambient{ .025f, .025f, .025f };
		const Vector3	lightDirection{ .577f, -.577f, .577f };
		const float		lightIntensity{ 7.f }; //kd

		// sample and remap normal map
		ColorRGB normalFromMap{ m_pVehicleNormal->Sample(v.uv) };
		normalFromMap = 2.f * normalFromMap - colors::White;

		const Vector3	binormal{ Vector3::Cross(v.normal, v.tangent) };
		const Matrix	tangentSpaceAxis{ v.tangent, binormal, v.normal, Vector3::Zero };
		const Vector3	sampledNormal{ tangentSpaceAxis.TransformVector({ normalFromMap.r, normalFromMap.g, normalFromMap.b }) };

		// calculate phong
		const float		shininess{ 25.f };

		const Vector3	reflect{ lightDirection - 2 * Vector3::Dot(sampledNormal, lightDirection) * sampledNormal };
		const float		cosine{ std::max(Vector3::Dot(reflect.Normalized(), v.viewDirection.Normalized()), .0f) };
		const ColorRGB	specular{ m_pVehicleSpecular->Sample(v.uv) };
		const ColorRGB	gloss{ m_pVehicleGloss->Sample(v.uv) };
		const ColorRGB	phong{ specular * powf(cosine, gloss.r * shininess) };

		// calculate lambert cosine law
		const float falloffFactor{ 2.f };
		const float observedArea{ powf(std::max(Vector3::Dot(-lightDirection, (m_UseNormalMap) ? sampledNormal : v.normal), .0f), falloffFactor) };

		// calculate lambert diffuse
		const ColorRGB cd = m_pVehicleDiffuse->Sample(v.uv);
		const ColorRGB lambertDiffuse{ lightIntensity * cd / PI };

		ColorRGB finalColor{ };
		if (m_DrawDepth)
		{
			float remappedDepth = Remap(std::clamp(v.position.z, .96f, 1.f), .96f, 1.f, .0f, 1.f);
			finalColor = colors::White * remappedDepth;
		}
		else
		{
			switch (m_ShadingMode)
			{
			case ShadingMode::OA:
				finalColor = colors::White * observedArea;
				break;
			case ShadingMode::Diffuse:
				finalColor = lambertDiffuse;
				break;
			case ShadingMode::Specular:
				finalColor = phong;
				break;
			case ShadingMode::Combined:
				finalColor = (lambertDiffuse + phong + ambient) * observedArea;
				break;
			}
		}

		//Update Color in Buffer
		finalColor.MaxToOne();

		m_pBackBufferPixels[int(v.position.x) + (int(v.position.y) * m_Width)] = SDL_MapRGB(m_pBackBuffer->format,
			static_cast<uint8_t>(finalColor.r * 255),
			static_cast<uint8_t>(finalColor.g * 255),
			static_cast<uint8_t>(finalColor.b * 255));
	}

	void Renderer::ToggleDepth()
	{
		m_DrawDepth = !m_DrawDepth;
		std::wcout << "Draw Depth is " << ((m_DrawDepth) ? "ON" : "OFF") << " [SOFTWARE]\n";
	}

	void Renderer::ToggleBoundingBoxes()
	{
		m_RenderBoundingBoxes = !m_RenderBoundingBoxes;
		std::wcout << "Render Bounding Boxes is " << ((m_RenderBoundingBoxes) ? "ON" : "OFF") << " [SOFTWARE]\n";
	}

	void Renderer::SwitchFilterMode()
	{
		D3D11_FILTER filter;

		switch (m_FilterMode)
		{
		case FilterMode::Point:
			filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
			m_FilterMode = FilterMode::Linear;
			std::wcout << "Linear texture filtering";
			break;
		case FilterMode::Linear:
			filter = D3D11_FILTER_ANISOTROPIC;
			m_FilterMode = FilterMode::Anisotropic;
			std::wcout << "Anisotropic texture filtering";
			break;
		case FilterMode::Anisotropic:
			filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
			m_FilterMode = FilterMode::Point;
			std::wcout << "Point texture filtering";
			break;
		default:
			break;
		}

		std::wcout << " [HARDWARE]\n";

		m_pVehicleMesh->SetFilterMode(m_pDevice, filter);
		m_pFireMesh->SetFilterMode(m_pDevice, filter);
	}

	void Renderer::SwitchAnisotropy()
	{
		const bool isAtLimit{ m_MaxAnisotropy >= 16 };

		m_MaxAnisotropy = (!isAtLimit) * m_MaxAnisotropy * 2
			+ (isAtLimit) * 1;

		std::wcout << "Anisotropy level: " << m_MaxAnisotropy << " [HARDWARE]\n";
		m_pVehicleMesh->SetAnisotropy(m_pDevice, m_MaxAnisotropy);
		m_pFireMesh->SetAnisotropy(m_pDevice, m_MaxAnisotropy);
	}

	void Renderer::ToggleFireFX()
	{
		m_RenderFireFX = !m_RenderFireFX;
		std::wcout << "FireFX is " << ((m_RenderFireFX) ? "ON" : "OFF") << " [HARDWARE]\n";
	}


	void Renderer::ToggleFXAA()
	{
		m_EnableFXAA = !m_EnableFXAA;
		std::wcout << "FXAA is " << ((m_EnableFXAA) ? "ON" : "OFF") << " [HARDWARE]\n";
	}

}

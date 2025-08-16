#pragma once
#include "pch.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"
#include "ColorRGB.h"
#include "Effect.h"
#include "Camera.h"
using namespace dae;

struct Vertex
{
	Vector3 position{};
	Vector2 uv{};
	Vector3 normal;
	Vector3 tangent;
};

struct Vertex_Out
{
	Vector4 position{};
	Vector2	uv{};
	Vector3 normal;
	Vector3 tangent;
	Vector3 viewDirection;
};

enum class PrimitiveTopology
{
	TriangleList,
	TriangleStrip
};

enum class EffectType
{
	Full, Flat, Transparency
};

class Mesh
{
public:
	Mesh(EffectType type = EffectType::Full);
	~Mesh();
	
	Mesh(const Mesh&) 				 = delete;
	Mesh(Mesh&&) noexcept 			 = delete;
	Mesh& operator=(const Mesh&) 	 = delete;
	Mesh& operator=(Mesh&&) noexcept = delete;

	void Render(ID3D11DeviceContext* pDeviceContext, const Camera& camera);
	void SetDiffuse(Texture* diffuse);
	void SetNormal(Texture* normal);
	void SetSpecular(Texture* specular);
	void SetGloss(Texture* gloss);
	void SetFilterMode(ID3D11Device* pDevice, D3D11_FILTER filter);
	void SetAnisotropy(ID3D11Device* pDevice, int newValue);
	void SetCullmode(ID3D11Device* pDevice, D3D11_CULL_MODE cullmode);
	void Initialize(ID3D11Device* pDevice);

	PrimitiveTopology primitiveTopology{ PrimitiveTopology::TriangleList };

	std::vector<Vertex> vertices{
			//{ { -3.f,  3.f, -2.f}, {}, { 0, 0 } },
			//{ {  .0f,  3.f, -2.f}, {}, { .5, 0 } },
			//{ {  3.f,  3.f, -2.f}, {}, { 1, 0 } },
			//{ { -3.f,  .0f, -2.f}, {}, { 0, .5 } },
			//{ {  .0f,  .0f, -2.f}, {}, { .5, .5 } },
			//{ {  3.f,  .0f, -2.f}, {}, { 1, .5 } },
			//{ { -3.f, -3.f, -2.f}, {}, { 0, 1 } },
			//{ {  .0f, -3.f, -2.f}, {}, { .5, 1 } },
			//{ {  3.f, -3.f, -2.f}, {}, { 1, 1 } }
	};
	std::vector<uint32_t> indices{
			//3, 0, 1, 1, 4, 3, 4, 1, 2,
			//2, 5, 4, 6, 3, 4, 4, 7, 6,
			//7, 4, 5, 5, 8, 7
	};

	std::vector<Vertex_Out> vertices_out{};
	Matrix worldMatrix{};
private:
	uint32_t m_NumIndices;

	BaseEffect*			m_pEffect;
	ID3D11InputLayout*	m_pInputLayout;
	ID3D11Buffer*		m_pVertexBuffer;
	ID3D11Buffer*		m_pIndexBuffer;
	EffectType			m_EffectType{ EffectType::Full };
};
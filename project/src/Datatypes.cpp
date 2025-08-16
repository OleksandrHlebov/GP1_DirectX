#include "Datatypes.h"

Mesh::Mesh(EffectType type)
{
	m_EffectType = type;
}

Mesh::~Mesh()
{
	if (m_pIndexBuffer)
		m_pIndexBuffer->Release();
	if (m_pVertexBuffer)
		m_pVertexBuffer->Release();
	if (m_pInputLayout)
		m_pInputLayout->Release();
	delete m_pEffect;
}

void Mesh::Render(ID3D11DeviceContext* pDeviceContext, const Camera& camera)
{
	static_cast<FlatEffect*>(m_pEffect)->SetWorldViewProjMatrix(worldMatrix * camera.viewMatrix * camera.projectionMatrix);
	if (m_EffectType == EffectType::Full)
	{
		FullEffect* effect = static_cast<FullEffect*>(m_pEffect);
		effect->SetCameraPosition(camera.origin);
		effect->SetWorldMatrix(worldMatrix);
	}

	pDeviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	pDeviceContext->IASetInputLayout(m_pInputLayout);

	constexpr UINT stride = sizeof(Vertex);
	constexpr UINT offset = 0;
	pDeviceContext->IASetVertexBuffers(0, 1, &m_pVertexBuffer, &stride, &offset);

	pDeviceContext->IASetIndexBuffer(m_pIndexBuffer, DXGI_FORMAT_R32_UINT, 0);

	D3DX11_TECHNIQUE_DESC techDesc{};
	m_pEffect->GetTechnique()->GetDesc(&techDesc);
	for (UINT p = 0; p < techDesc.Passes; ++p)
	{
		m_pEffect->GetTechnique()->GetPassByIndex(p)->Apply(0, pDeviceContext);
		pDeviceContext->DrawIndexed(m_NumIndices, 0, 0);
	}
}

void Mesh::SetDiffuse(Texture* diffuse)
{
	static_cast<FlatEffect*>(m_pEffect)->SetDiffuseMap(diffuse);
}

void Mesh::SetNormal(Texture* normal)
{
	if (m_EffectType != EffectType::Full)
	{
		std::wcout << L"Attempting to set normal map for effect different from full " << (int)m_EffectType << std::endl;
		return;
	}
	static_cast<FullEffect*>(m_pEffect)->SetNormalMap(normal);
}

void Mesh::SetSpecular(Texture* specular)
{
	if (m_EffectType != EffectType::Full)
	{
		std::wcout << L"Attempting to set specular map for effect different from full " << (int)m_EffectType << std::endl;
		return;
	}
	static_cast<FullEffect*>(m_pEffect)->SetSpecularMap(specular);
}

void Mesh::SetGloss(Texture* gloss)
{
	if (m_EffectType != EffectType::Full)
	{
		std::wcout << L"Attempting to set gloss map for effect different from full " << (int)m_EffectType << std::endl;
		return;
	}
	static_cast<FullEffect*>(m_pEffect)->SetGlossMap(gloss);
}

void Mesh::SetFilterMode(ID3D11Device* pDevice, D3D11_FILTER filter)
{
	static_cast<FlatEffect*>(m_pEffect)->SetFilterMode(pDevice, filter);
}

void Mesh::SetAnisotropy(ID3D11Device* pDevice, int newValue)
{
	static_cast<FlatEffect*>(m_pEffect)->SetAnisotropy(pDevice, newValue);
}

void Mesh::SetCullmode(ID3D11Device* pDevice, D3D11_CULL_MODE cullmode)
{
	if (m_EffectType != EffectType::Full)
	{
		std::wcout << L"Attempting to set cullmode for effect different from full " << (int)m_EffectType << std::endl;
		return;
	}
	static_cast<FullEffect*>(m_pEffect)->SetCullMode(pDevice, cullmode);
}


void Mesh::Initialize(ID3D11Device* pDevice)
{
	switch (m_EffectType)
	{
	case EffectType::Transparency:
		m_pEffect = new FlatEffect(pDevice, L"resources/Transparency.fx");
		break;
	case EffectType::Full:
		m_pEffect = new FullEffect(pDevice, L"resources/PosCol3D.fx");
		break;
	}

	// vertex layout
	static constexpr uint32_t numElements{ 4 };
	D3D11_INPUT_ELEMENT_DESC vertexDesc[numElements]{};

	vertexDesc[0].SemanticName = "POSITION";
	vertexDesc[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[0].AlignedByteOffset = 0;
	vertexDesc[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[1].SemanticName = "TEXCOORD";
	vertexDesc[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	vertexDesc[1].AlignedByteOffset = 12;
	vertexDesc[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[2].SemanticName = "NORMAL";
	vertexDesc[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[2].AlignedByteOffset = 20;
	vertexDesc[2].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	vertexDesc[3].SemanticName = "TANGENT";
	vertexDesc[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	vertexDesc[3].AlignedByteOffset = 32;
	vertexDesc[3].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;

	// input layout
	D3DX11_PASS_DESC passDesc{};
	m_pEffect->GetTechnique()->GetPassByIndex(0)->GetDesc(&passDesc);

	HRESULT result = pDevice->CreateInputLayout
	(
		vertexDesc,
		numElements,
		passDesc.pIAInputSignature,
		passDesc.IAInputSignatureSize,
		&m_pInputLayout
	);

	if (FAILED(result))
		return;

	// create vertex buffer
	D3D11_BUFFER_DESC bd = {};
	bd.Usage = D3D11_USAGE_IMMUTABLE;
	bd.ByteWidth = sizeof(Vertex) * static_cast<uint32_t>(vertices.size());
	bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bd.CPUAccessFlags = 0;
	bd.MiscFlags = 0;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = vertices.data();

	result = pDevice->CreateBuffer(&bd, &initData, &m_pVertexBuffer);
	if (FAILED(result))
		return;

	m_NumIndices = static_cast<uint32_t>(indices.size());
	bd.Usage = D3D11_USAGE_IMMUTABLE;
	bd.ByteWidth = sizeof(uint32_t) * m_NumIndices;
	bd.BindFlags = D3D11_BIND_INDEX_BUFFER;
	bd.CPUAccessFlags = 0;
	bd.MiscFlags = 0;
	initData.pSysMem = indices.data();

	result = pDevice->CreateBuffer(&bd, &initData, &m_pIndexBuffer);
	if (FAILED(result))
		return;
}
#include "Globals.h"
#include "Assignment1Module.h"
#include "Application.h"
#include "D3D12Module.h"
#include "ResourcesModule.h"
#include "ReadData.h"
#include "ModuleShaderDescriptors.h"
#include "CameraModule.h"

bool Assignment1Module::init()
{
	struct Vertex
	{
		float x, y, z;
		float u, v;
	};
	Vertex vertices[6] =
	{
		{ -1.0f, -1.0f, 0.0f, -0.2f, 1.2f },
		{ -1.0f,  1.0f, 0.0f, -0.2f, -0.2f },
		{  1.0f, -1.0f, 0.0f, 1.2f, 1.2f },
		{  1.0f, -1.0f, 0.0f, 1.2f, 1.2f },
		{ -1.0f,  1.0f, 0.0f, -0.2f, -0.2f },
		{  1.0f,  1.0f, 0.0f, 1.2f, -0.2f }
	};

	ResourcesModule* resources = app->getResources();
	vertexBuffer = resources->CreateDefaultBuffer(vertices, sizeof(vertices));
	vb_view.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vb_view.SizeInBytes = sizeof(vertices);
	vb_view.StrideInBytes = sizeof(Vertex);

	texture = resources->LoadTexture(std::wstring(L"Assets/Textures/dog.dds"));

	ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
	textureSRVIndex = descriptors->CreateSRV(texture.Get());

	EARLY_EXIT_ON_FAILURE(CreateRootSignature());
	EARLY_EXIT_ON_FAILURE(CreatePSO());

	D3D12Module* d3d12 = app->getD3D12();
	debugDrawPass = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue());
	imguiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), app->getHWND());
	return true;
}

void Assignment1Module::render()
{
	imguiPass->startFrame();
	TextureMenu();
	D3D12Module* d3d12 = app->getD3D12();
	CameraModule* camera = app->getCamera();

	Matrix model = Matrix::Identity;
	Matrix view = camera->GetViewMatrix();
	Matrix proj = camera->GetProjectionMatrix();
	Matrix mvp = (model * view * proj).Transpose();


	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

	commandList->Reset(d3d12->getCommandAllocator(), pso.Get());
	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &barrier);

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = d3d12->getBackBufferRTVHandle();
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = d3d12->getDSVHandle();
	commandList->SetGraphicsRootSignature(rootSignature.Get());
	ModuleShaderDescriptors* descriptors = app->getShaderDescriptors();
	ID3D12DescriptorHeap* heaps[] = { descriptors->GetHeap() };
	commandList->SetDescriptorHeaps(1, heaps);

	commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);
	commandList->SetGraphicsRootDescriptorTable(1, descriptors->GetGPUHandle(textureSRVIndex));
	UINT samplerIndex = static_cast<UINT>(currentSampler);
	commandList->SetGraphicsRoot32BitConstants(2, 1, &samplerIndex, 0);

	commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, &dsvHandle);
	float clearColor[] = { 0.0f, 0.0f, 0.0f, 1.0f };
	commandList->ClearRenderTargetView(rtvHandle, clearColor, NULL, nullptr);
	commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	commandList->IASetVertexBuffers(0, 1, &vb_view);

	D3D12_VIEWPORT viewport{ 0.0, 0.0, float(d3d12->GetWidth()), float(d3d12->GetHeight()) , 0.0, 1.0 };
	D3D12_RECT scissor{ 0, 0, d3d12->GetWidth(), d3d12->GetHeight	() };
	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->DrawInstanced(6, 1, 0, 0);

	debugDrawPass->record(commandList, d3d12->GetWidth(), d3d12->GetHeight(), view, proj);	
	imguiPass->record(commandList);

	barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &barrier);

	commandList->Close();

	ID3D12CommandList* ppCommandLists[] = { commandList };
	d3d12->getCommandQueue()->ExecuteCommandLists(1, ppCommandLists);
}

bool Assignment1Module::CreateRootSignature()
{
	ID3D12Device5* device = app->getD3D12()->getDevice();

	CD3DX12_STATIC_SAMPLER_DESC samplers[4];

	//Wrap + Bilinear
	samplers[0].Init(
		0,
		D3D12_FILTER_MIN_MAG_MIP_LINEAR,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP
	);

	//Clamp + Bilinear
	samplers[1].Init(
		1,
		D3D12_FILTER_MIN_MAG_MIP_LINEAR,
		D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
		D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
		D3D12_TEXTURE_ADDRESS_MODE_CLAMP
	);

	//Wrap + Point
	samplers[2].Init(
		2,
		D3D12_FILTER_MIN_MAG_MIP_POINT,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP
	);

	//Clamp + Point
	samplers[3].Init(
		3,
		D3D12_FILTER_MIN_MAG_MIP_POINT,
		D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
		D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
		D3D12_TEXTURE_ADDRESS_MODE_CLAMP
	);

	CD3DX12_DESCRIPTOR_RANGE srvRange;
	srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);

	CD3DX12_ROOT_PARAMETER rootParameters[3];
	rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[2].InitAsConstants(1, 1, 0, D3D12_SHADER_VISIBILITY_PIXEL);

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
	rootSignatureDesc.Init(3, rootParameters, 4, samplers,D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	ComPtr<ID3DBlob> rootSignatureBlob, errorBlob;
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1,
		&rootSignatureBlob, &errorBlob)))
	{
		if (errorBlob) OutputDebugStringA((const char*)errorBlob->GetBufferPointer());
		return false;
	}

	return SUCCEEDED(device->CreateRootSignature(0, rootSignatureBlob->GetBufferPointer(),
		rootSignatureBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature)));
}

bool Assignment1Module::CreatePSO()
{
	ID3D12Device5* device = app->getD3D12()->getDevice();
	D3D12_INPUT_ELEMENT_DESC inputLayout[] =
	{
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	auto dataVS = DX::ReadData(L"Assignment1VS.cso");
	auto dataPS = DX::ReadData(L"Assignment1PS.cso");
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	psoDesc.pRootSignature = rootSignature.Get();
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };
	psoDesc.InputLayout = { inputLayout, sizeof(inputLayout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
	psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
	psoDesc.NumRenderTargets = 1;
	psoDesc.SampleDesc = { 1,0 };
	psoDesc.SampleMask = 0xffffffff;
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

	return SUCCEEDED(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
}

void Assignment1Module::TextureMenu()
{
	ImGui::Begin("Texture");

	const char* options[] =
	{
		"Wrap with Bilinear filtering",
		"Clamp with Bilinear filtering",
		"Wrap with Point filtering",
		"Clamp with Point filtering"
	};

	int selected = static_cast<int>(currentSampler);

	if (ImGui::Combo("Filtering and Addressing", &selected,
		options, IM_ARRAYSIZE(options)))
	{
		currentSampler = static_cast<TextureSampler>(selected);
	}

	ImGui::End();
}
#include "Globals.h"
#include "Assignment1Module.h"
#include "Application.h"
#include "D3D12Module.h"
#include "ResourcesModule.h"
#include "ReadData.h"

bool Assignment1Module::init()
{
	struct Vertex
	{
		float x, y, z;
	};
	Vertex vertices[3] =
	{
		{ -1.0f, -1.0f, 0.0f },
		{ 0.0f, 1.0f, 0.0f },
		{ 1.0f, -1.0f, 0.0f }
	};
	ResourcesModule* resources = app->getResources();
	vertexBuffer = resources->CreateDefaultBuffer(vertices, sizeof(vertices));
	vb_view.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vb_view.SizeInBytes = sizeof(vertices);
	vb_view.StrideInBytes = sizeof(Vertex);

	EARLY_EXIT_ON_FAILURE(CreateRootSignature());
	EARLY_EXIT_ON_FAILURE(CreatePSO());
	return true;
}

void Assignment1Module::render()
{
	D3D12Module* d3d12 = app->getD3D12();

	static float cameraPos[3] = { 0.0f, 10.0f, 10.0f };
	Matrix model = Matrix::Identity;
	Matrix view = Matrix::CreateLookAt(Vector3(cameraPos[0], cameraPos[1], cameraPos[2]), Vector3::Zero, Vector3::Up);
	float aspect = float(d3d12->GetWidth()) / float(d3d12->GetHeight());
	float fov = 3.14 / 4; // PI/4
	Matrix proj = Matrix::CreatePerspectiveFieldOfView(fov, aspect, 0.1f, 1000.0f);
	Matrix mvp = (model * view * proj).Transpose();


	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();

	commandList->Reset(d3d12->getCommandAllocator(), pso.Get());
	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &barrier);

	CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle = d3d12->getBackBufferRTVHandle();
	commandList->SetGraphicsRootSignature(rootSignature.Get());
	commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

	commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);
	float clearColor[] = { 1.0f, 0.0f, 0.0f, 1.0f };
	commandList->ClearRenderTargetView(rtvHandle, clearColor, NULL, nullptr);
	commandList->IASetVertexBuffers(0, 1, &vb_view);

	D3D12_VIEWPORT viewport{ 0.0, 0.0, float(d3d12->GetWidth()), float(d3d12->GetHeight()) , 0.0, 1.0 };
	D3D12_RECT scissor{ 0, 0, d3d12->GetWidth(), d3d12->GetHeight	() };
	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);
	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->DrawInstanced(3, 1, 0, 0);



	barrier = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &barrier);

	commandList->Close();

	ID3D12CommandList* ppCommandLists[] = { commandList };
	d3d12->getCommandQueue()->ExecuteCommandLists(1, ppCommandLists);
}

bool Assignment1Module::CreateRootSignature()
{
	ID3D12Device5* device = app->getD3D12()->getDevice();

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
	CD3DX12_ROOT_PARAMETER rootParameters;
	rootParameters.InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0);
	rootSignatureDesc.Init(1, &rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
	ComPtr<ID3DBlob> rootSignatureBlob;
	D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &rootSignatureBlob, nullptr);

	return SUCCEEDED(device->CreateRootSignature(0, rootSignatureBlob->GetBufferPointer(), rootSignatureBlob->GetBufferSize(), IID_PPV_ARGS(&rootSignature)));
}

bool Assignment1Module::CreatePSO()
{
	ID3D12Device5* device = app->getD3D12()->getDevice();
	D3D12_INPUT_ELEMENT_DESC inputLayout[] = { { "MY_POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,
		0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 } };

	auto dataVS = DX::ReadData(L"Assignment1VS.cso");
	auto dataPS = DX::ReadData(L"Assignment1PS.cso");
	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	psoDesc.pRootSignature = rootSignature.Get();
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };
	psoDesc.InputLayout = { inputLayout, sizeof(inputLayout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.NumRenderTargets = 1;
	psoDesc.SampleDesc = { 1,0 };
	psoDesc.SampleMask = 0xffffffff;
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);

	return SUCCEEDED(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));
}

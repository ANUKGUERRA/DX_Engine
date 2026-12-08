#include "Globals.h"
#include "ResourcesModule.h"
#include "Application.h"
#include "D3D12Module.h"

bool ResourcesModule::init()
{
	D3D12Module* d3d12 = app->getD3D12();
	ID3D12Device5* device = d3d12->getDevice();

	EARLY_EXIT_ON_FAILURE(SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator))));
	EARLY_EXIT_ON_FAILURE(SUCCEEDED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList))));
	EARLY_EXIT_ON_FAILURE(SUCCEEDED(commandList->Reset(commandAllocator.Get(), nullptr)));

	return true;
}

ComPtr<ID3D12Resource> ResourcesModule::CreateUploadBuffer(const void* data, const size_t dataSize)
{
	ID3D12Device5* device = app->getD3D12()->getDevice();

	CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
	D3D12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(dataSize);

	ComPtr<ID3D12Resource> buffer;
	device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer));

	BYTE* pData = nullptr;
	CD3DX12_RANGE readRange(0, 0);
	buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
	memcpy(pData, data, dataSize);
	buffer->Unmap(0, nullptr);
	return buffer;
}

ComPtr<ID3D12Resource> ResourcesModule::CreateDefaultBuffer(const void* data, const size_t dataSize)
{
	if (!data || dataSize == 0)
		return nullptr;

	D3D12Module* d3d12 = app->getD3D12();
	ID3D12Device5* device = d3d12->getDevice();
	ID3D12CommandQueue* queue = d3d12->getCommandQueue();

	CD3DX12_HEAP_PROPERTIES defaultHeap = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	D3D12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(dataSize);
	ComPtr<ID3D12Resource> defaultBuffer;

	device->CreateCommittedResource(&defaultHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&defaultBuffer));

	ComPtr<ID3D12Resource> uploadBuffer = CreateUploadBuffer(data, dataSize);



	commandAllocator->Reset();
	commandList->Reset(commandAllocator.Get(),nullptr);

	commandList->CopyResource(defaultBuffer.Get(), uploadBuffer.Get());
	commandList->Close();

	ID3D12CommandList* ppCommandLists[] = { commandList.Get() };
	queue->ExecuteCommandLists(1, ppCommandLists);

	d3d12->Flush();

	return defaultBuffer;
}

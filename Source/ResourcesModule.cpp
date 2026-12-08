#include "Globals.h"
#include "ResourcesModule.h"
#include "Application.h"
#include "D3D12Module.h"
#include "DirectXTex.h"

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

	commandList->CopyResource(defaultBuffer.Get(), uploadBuffer.Get());
	commandList->Close();

	ID3D12CommandList* ppCommandLists[] = { commandList.Get() };
	queue->ExecuteCommandLists(1, ppCommandLists);

	d3d12->Flush();

	commandAllocator->Reset();
	commandList->Reset(commandAllocator.Get(), nullptr);

	return defaultBuffer;
}

ComPtr<ID3D12Resource> ResourcesModule::LoadTexture(const std::filesystem::path& path)
{
	DirectX::ScratchImage image;
	std::wstring ext = std::filesystem::path(path).extension();
	HRESULT hr;
	if (_wcsicmp(ext.c_str(), L".dds") == 0)
		hr = LoadFromDDSFile(path.c_str(), DDS_FLAGS_NONE, nullptr, image);
	else if (_wcsicmp(ext.c_str(), L".tga") == 0)
		hr = LoadFromTGAFile(path.c_str(), nullptr, image);
	else
		hr = LoadFromWICFile(path.c_str(), WIC_FLAGS_NONE, nullptr, image);
	if (FAILED(hr)) return nullptr;

	D3D12Module* d3d12 = app->getD3D12();
	ID3D12Device5* device = d3d12->getDevice();
	ID3D12CommandQueue* queue = d3d12->getCommandQueue();

	DirectX::TexMetadata metaData = image.GetMetadata();
	if (metaData.mipLevels == 1 && !DirectX::IsCompressed(image.GetMetadata().format))
	{
		DirectX::ScratchImage mipChain;
		if (SUCCEEDED(DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_DEFAULT, 0, mipChain)))
			image = std::move(mipChain);
	}

	ComPtr<ID3D12Resource> texture;
	ID3D12Resource* texturePtr = nullptr;
	bool ok = SUCCEEDED(CreateTexture(device, image.GetMetadata(), &texturePtr));
	if (ok)
	{
		texture = texturePtr;
		texturePtr->Release();

		UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));
		CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
		CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
		ComPtr<ID3D12Resource > stagingBuffer;
		device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stagingBuffer));

		std::vector< D3D12_SUBRESOURCE_DATA > subData;
		subData.reserve(image.GetImageCount());
		// Mip levels inside each array item, to follow the subresource index order
		for (size_t item = 0; item < metaData.arraySize; ++item)
		{
			for (size_t level = 0; level < metaData.mipLevels; ++level)
			{
				const DirectX::Image* subImg = image.GetImage(level, item, 0);
				D3D12_SUBRESOURCE_DATA data = { subImg->pixels,
				static_cast<LONG_PTR>(subImg->rowPitch), static_cast<LONG_PTR>(subImg->slicePitch) };
				subData.push_back(data);
			}
		}
		UpdateSubresources(commandList.Get(), texture.Get(), stagingBuffer.Get(), 0, 0, UINT(image.GetImageCount()), subData.data());
		auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(
			texture.Get(),
			D3D12_RESOURCE_STATE_COPY_DEST,
			D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE
		);

		commandList->ResourceBarrier(1, &barrier);

		commandList->Close();

		ID3D12CommandList* commandLists[] = { commandList.Get() };

		queue->ExecuteCommandLists(1,commandLists);

		d3d12->Flush();

		commandAllocator->Reset();
		commandList->Reset(commandAllocator.Get(), nullptr);

		return texture;	
	}
	return nullptr;
}

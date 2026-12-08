#pragma once
#include "Module.h"
#include <filesystem>
class ResourcesModule : public Module
{
public:
	bool init() override;

	ComPtr<ID3D12Resource> CreateUploadBuffer(const void* data, const size_t dataSize);
	ComPtr<ID3D12Resource> CreateDefaultBuffer(const void* data, const size_t dataSize);
	ComPtr<ID3D12Resource> LoadTexture(const std::filesystem::path& path);


private:
	ComPtr<ID3D12CommandAllocator> commandAllocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;
};


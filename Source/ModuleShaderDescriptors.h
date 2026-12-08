
#pragma once

#include "Module.h"

#include <d3d12.h>
#include <wrl/client.h>

class ModuleShaderDescriptors : public Module
{
public:
    bool init() override;
    bool cleanUp() override;

    UINT CreateSRV(ID3D12Resource* resource, const D3D12_SHADER_RESOURCE_VIEW_DESC* desc = nullptr);

    UINT AllocateDescriptor();

    D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(UINT index) const;
    D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(UINT index) const;

    void Reset();
    ID3D12DescriptorHeap* GetHeap() const { return descriptorHeap.Get(); }
private:
    ComPtr<ID3D12DescriptorHeap> descriptorHeap;

    D3D12_GPU_DESCRIPTOR_HANDLE gpuStart = { 0 };
    D3D12_CPU_DESCRIPTOR_HANDLE cpuStart = { 0 };
    UINT descriptorSize = 0;
    UINT nextFreeSlot = 0;
    UINT maxDescriptors = 0;
};

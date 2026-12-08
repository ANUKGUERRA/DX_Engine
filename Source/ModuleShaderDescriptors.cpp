#include "Globals.h"
#include "ModuleShaderDescriptors.h"

#include "D3D12Module.h"
#include "Application.h"
#include "D3D12Module.h"

bool ModuleShaderDescriptors::init()
{
    D3D12Module* d3d12 = app->getD3D12();
    ID3D12Device5* device = d3d12->getDevice();

    maxDescriptors = 4096 * 8;

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    heapDesc.NumDescriptors = maxDescriptors;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    HRESULT hr = device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&descriptorHeap));

    if (FAILED(hr))
        return false;

    descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

    gpuStart = descriptorHeap->GetGPUDescriptorHandleForHeapStart();
    cpuStart = descriptorHeap->GetCPUDescriptorHandleForHeapStart();

    return true;
}


UINT ModuleShaderDescriptors::AllocateDescriptor()
{
    if (nextFreeSlot >= maxDescriptors)
        return UINT_MAX;

    return nextFreeSlot++;
}


UINT ModuleShaderDescriptors::CreateSRV(
    ID3D12Resource* resource,
    const D3D12_SHADER_RESOURCE_VIEW_DESC* desc)
{
    D3D12Module* d3d12 = app->getD3D12();
    ID3D12Device5* device = d3d12->getDevice();

    if (!resource)
        return UINT_MAX;

    UINT index = AllocateDescriptor();

    if (index == UINT_MAX)
        return UINT_MAX;

    device->CreateShaderResourceView(
        resource,
        desc,
        GetCPUHandle(index)
    );

    return index;
}


D3D12_CPU_DESCRIPTOR_HANDLE
ModuleShaderDescriptors::GetCPUHandle(UINT index) const
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle =
        descriptorHeap->GetCPUDescriptorHandleForHeapStart();

    handle.ptr += static_cast<SIZE_T>(index) * descriptorSize;

    return handle;
}

D3D12_GPU_DESCRIPTOR_HANDLE
ModuleShaderDescriptors::GetGPUHandle(UINT index) const
{
    D3D12_GPU_DESCRIPTOR_HANDLE handle =
        descriptorHeap->GetGPUDescriptorHandleForHeapStart();

    handle.ptr += static_cast<UINT64>(index) * descriptorSize;

    return handle;
}





bool ModuleShaderDescriptors::cleanUp()
{
    descriptorHeap.Reset();

    descriptorSize = 0;
    nextFreeSlot = 0;
    maxDescriptors = 0;

    return true;
}


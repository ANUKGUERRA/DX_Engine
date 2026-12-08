#pragma once
#include "Module.h"
#include <dxgi1_6.h>

class D3D12Module : public Module
{
public:
	D3D12Module(HWND hWnd);
	~D3D12Module();

	bool init() override;
	void preRender() override;
	void postRender() override;

	void resize();
	void Flush();

	inline ID3D12Device5* getDevice() { return device.Get(); }
	inline ID3D12CommandQueue* getCommandQueue() { return commandQueue.Get(); }
	inline ID3D12GraphicsCommandList* getCommandList() { return commandList.Get(); }
	inline ID3D12CommandAllocator* getCommandAllocator() { return commandAllocators[backBufferIndex].Get(); }
	inline ID3D12Resource* getBackBuffer() { return buffers[backBufferIndex].Get(); }
	inline D3D12_CPU_DESCRIPTOR_HANDLE getBackBufferRTVHandle() { return CD3DX12_CPU_DESCRIPTOR_HANDLE(descriptorHeap->GetCPUDescriptorHandleForHeapStart(), backBufferIndex, device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV)); }
	inline D3D12_CPU_DESCRIPTOR_HANDLE getDSVHandle() { return dsDescriptorHeap->GetCPUDescriptorHandleForHeapStart(); }
	inline uint32_t GetWidth() { return width; }
	inline uint32_t GetHeight() { return height	; }

private:
	uint8_t	backBufferIndex;
	uint32_t frameValues[FRAMES_IN_FLIGHT] = { 0 };
	uint32_t frameCounter{ 0 };
	HWND hWnd;
	uint32_t width{ 0 };
	uint32_t height{ 0 };
	ComPtr<IDXGIFactory6>	dxgiFactory;
	ComPtr<ID3D12Device5>	device;
	ComPtr<ID3D12CommandQueue>	commandQueue;
	ComPtr<IDXGISwapChain3>	swapChain;
	ComPtr<ID3D12DescriptorHeap> descriptorHeap;
	ComPtr<ID3D12Resource> buffers[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12CommandAllocator> commandAllocators[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12Fence>	fence;
	HANDLE event;
	ComPtr<ID3D12Resource> depthStencilBuffer;
	ComPtr<ID3D12DescriptorHeap> dsDescriptorHeap;

	void enableDebugLayer();
	bool createFacory();
	bool createDevice();
	bool setupInfoQueue();
	bool createCommandQueue(D3D12_COMMAND_LIST_TYPE type);
	bool createSwapChain();
	bool createRenderTargets();
	bool createCommandAllocator();
	bool createFence();
	bool createDepthStencilBuffer();
	
};


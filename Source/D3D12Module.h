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
	ComPtr<ID3D12DescriptorHeap>	descriptorHeap;
	ComPtr<ID3D12Resource> buffers[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12CommandAllocator> commandAllocators[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12Fence>	fence;
	HANDLE event;

	void enableDebugLayer();
	bool createFacory();
	bool createDevice();
	bool setupInfoQueue();
	bool createCommandQueue(D3D12_COMMAND_LIST_TYPE type);
	bool createSwapChain();
	bool createRenderTargets();
	bool CreateCommandAllocator();
	bool CreateFence();
	
};


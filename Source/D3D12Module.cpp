#include "Globals.h"
#include "D3D12Module.h"

D3D12Module::D3D12Module(HWND _hWnd) : hWnd(_hWnd)
{
}

D3D12Module::~D3D12Module()
{
}

bool D3D12Module::init()
{
	RECT rect;
	GetClientRect(hWnd, &rect);
	width = rect.right - rect.left;
	height = rect.bottom - rect.top;


#ifdef _DEBUG
	enableDebugLayer();
#endif

	EARLY_EXIT_ON_FAILURE(createFacory());
	EARLY_EXIT_ON_FAILURE(createDevice());

#ifdef _DEBUG
	EARLY_EXIT_ON_FAILURE(setupInfoQueue());
#endif
	EARLY_EXIT_ON_FAILURE(createCommandQueue(D3D12_COMMAND_LIST_TYPE_DIRECT));
	EARLY_EXIT_ON_FAILURE(createSwapChain());
	EARLY_EXIT_ON_FAILURE(createRenderTargets());
	EARLY_EXIT_ON_FAILURE(createCommandAllocator());
	EARLY_EXIT_ON_FAILURE(createFence());

	return true;
}

void D3D12Module::preRender()
{
	backBufferIndex = swapChain->GetCurrentBackBufferIndex();
	if (frameValues[backBufferIndex] != 0)
	{
		fence->SetEventOnCompletion(frameValues[backBufferIndex], event);
		WaitForSingleObject(event, INFINITE);
	}
	commandAllocators[backBufferIndex]->Reset();
}

void D3D12Module::postRender()
{
	swapChain->Present(0, 0);
	frameValues[backBufferIndex] = ++frameCounter;
	commandQueue->Signal(fence.Get(), frameValues[backBufferIndex]);
}

void D3D12Module::resize()
{
	RECT rect;
	GetClientRect(hWnd, &rect);

	UINT newWidth = rect.right - rect.left;
	UINT newHeight = rect.bottom - rect.top;

	if (newWidth == 0 || newHeight == 0)
		return;

	if (newWidth == width && newHeight == height)
		return;

	Flush();

	for (int i = 0; i < FRAMES_IN_FLIGHT; ++i)
		buffers[i].Reset();

	width = newWidth;
	height = newHeight;

	swapChain->ResizeBuffers(FRAMES_IN_FLIGHT, width, height,DXGI_FORMAT_R8G8B8A8_UNORM, 0);

	createRenderTargets();
	createDepthStencilBuffer();
}

void D3D12Module::Flush()
{
	commandQueue->Signal(fence.Get(), ++frameCounter);
	fence->SetEventOnCompletion(frameCounter, event);
	WaitForSingleObject(event, INFINITE);
}

void D3D12Module::enableDebugLayer()
{
	ComPtr<ID3D12Debug> debugInterface;
	D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface));
	debugInterface->EnableDebugLayer();
}

bool D3D12Module::createFacory()
{
	UINT createFactoryFlags = 0;

#ifdef _DEBUG
	createFactoryFlags = DXGI_CREATE_FACTORY_DEBUG;
#endif

	return SUCCEEDED(CreateDXGIFactory2(createFactoryFlags, IID_PPV_ARGS(&dxgiFactory)));
}

bool D3D12Module::createDevice()
{
	ComPtr<IDXGIAdapter4>	adapter;
	dxgiFactory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));

	return SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)));
}

bool D3D12Module::setupInfoQueue()
{
	ComPtr<ID3D12InfoQueue> infoQueue;
	bool ok = SUCCEEDED(device.As(&infoQueue));
	if (ok) 
	{
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
		infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
	}
	return ok;
}

bool D3D12Module::createCommandQueue(D3D12_COMMAND_LIST_TYPE type)
{
	D3D12_COMMAND_QUEUE_DESC commandQueueDesc = {};
	commandQueueDesc.Type = type;
	commandQueueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	commandQueueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	commandQueueDesc.NodeMask = 0;
	return SUCCEEDED(device->CreateCommandQueue(&commandQueueDesc, IID_PPV_ARGS(&commandQueue)));
}

bool D3D12Module::createSwapChain()
{
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};

	swapChainDesc.Width = width;
	swapChainDesc.Height = height;
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;

	swapChainDesc.Stereo = false;
	swapChainDesc.SampleDesc = { 1,0 };
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = FRAMES_IN_FLIGHT;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	swapChainDesc.Flags = 0;

	ComPtr<IDXGISwapChain1> tempSwapChain;
	bool ok = SUCCEEDED(dxgiFactory->CreateSwapChainForHwnd(commandQueue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &tempSwapChain));

	ok = SUCCEEDED(tempSwapChain.As(&swapChain));
	return ok;
}

bool D3D12Module::createRenderTargets()
{
	D3D12_DESCRIPTOR_HEAP_DESC descriptorHeapDesc = {};
	descriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	descriptorHeapDesc.NumDescriptors = FRAMES_IN_FLIGHT;

	EARLY_EXIT_ON_FAILURE(SUCCEEDED(device->CreateDescriptorHeap(&descriptorHeapDesc, IID_PPV_ARGS(&descriptorHeap))));

	CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(descriptorHeap->GetCPUDescriptorHandleForHeapStart());
	for (int i = 0; i < FRAMES_IN_FLIGHT; ++i)
	{
		EARLY_EXIT_ON_FAILURE(SUCCEEDED(swapChain->GetBuffer(i, IID_PPV_ARGS(&buffers[i]))));
		device->CreateRenderTargetView(buffers[i].Get(), nullptr, rtvHandle);
		rtvHandle.Offset(device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV));
	}
	return true;
}

bool D3D12Module::createDepthStencilBuffer()
{
	CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, width, height, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DXGI_FORMAT_D32_FLOAT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;
	EARLY_EXIT_ON_FAILURE(SUCCEEDED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthStencilBuffer))));

	D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
	dsvHeapDesc.NumDescriptors = 1;
	dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	EARLY_EXIT_ON_FAILURE(SUCCEEDED(device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsDescriptorHeap))));

	device->CreateDepthStencilView(depthStencilBuffer.Get(), nullptr, dsDescriptorHeap->GetCPUDescriptorHandleForHeapStart());

	return true;
}

bool D3D12Module::createCommandAllocator()
{
	for (int i = 0; i < FRAMES_IN_FLIGHT; ++i)
	{
		EARLY_EXIT_ON_FAILURE(SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocators[i]))));
	}

	EARLY_EXIT_ON_FAILURE(SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocators[0].Get(), nullptr, IID_PPV_ARGS(&commandList))));
	EARLY_EXIT_ON_FAILURE(SUCCEEDED(commandList->Close()));
	
	return true;
}

bool D3D12Module::createFence()
{
	EARLY_EXIT_ON_FAILURE(SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))));
	event = CreateEvent(NULL, false, false, NULL);
	return true;
}



#include "Globals.h"
#include "D3D12Module.h"

#define EARLY_EXIT_ON_FAILURE(ok) { if(!ok) { return false; } }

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

	return true;
}

void D3D12Module::resize()
{
	RECT rect;
	GetClientRect(hWnd, &rect);
	width = rect.right - rect.left;
	height = rect.bottom - rect.top;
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


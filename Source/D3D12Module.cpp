#include "Globals.h"
#include "D3D12Module.h"

bool D3D12Module::init()
{
#ifdef _DEBUG
	enableDebugLayer();
#endif

	if (!createFacory())
	{
		return false;
	}
	return true;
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

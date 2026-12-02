#include "Globals.h"
#include "D3D12Module.h"

bool D3D12Module::init()
{
#ifdef _DEBUG
	enableDebugLayer();
#endif // _DEBUG
	return false;
}

void D3D12Module::enableDebugLayer()
{
	ComPtr<ID3D12Debug> debugInterface;
	D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface));
	debugInterface->EnableDebugLayer();
}

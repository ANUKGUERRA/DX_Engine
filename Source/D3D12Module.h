#pragma once
#include "Module.h"
#include <dxgi1_6.h>
class D3D12Module : public Module
{
public:
	bool init() override;
private:
	ComPtr<IDXGIFactory6>	dxgiFactory;
	ComPtr<ID3D12Device5>	device;


	void enableDebugLayer();
	bool createFacory();
	bool createDevice();
	bool setupInfoQueue();
};


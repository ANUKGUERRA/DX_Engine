#pragma once
#include "Module.h"
class Assignment1Module : public Module
{
public:
	virtual bool init() override;
	virtual void render() override;

private:

	bool CreateRootSignature();
	bool CreatePSO();
	D3D12_VERTEX_BUFFER_VIEW vb_view = {};
	ComPtr<ID3D12Resource> vertexBuffer;
	ComPtr<ID3D12RootSignature>	rootSignature;
	ComPtr<ID3D12PipelineState> pso;
};


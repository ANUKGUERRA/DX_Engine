#pragma once
#include "Module.h"
#include "DebugDrawPass.h"
#include "ImGuiPass.h"
class Assignment1Module : public Module
{
public:
	virtual bool init() override;
	virtual void render() override;

private:
	enum class TextureSampler
	{
		WrapBilinear = 0,
		ClampBilinear = 1,
		WrapPoint = 2,
		ClampPoint = 3	
	};
	TextureSampler currentSampler = TextureSampler::WrapBilinear;
	void TextureMenu();
	bool CreateRootSignature();
	bool CreatePSO();
	ComPtr<ID3D12Resource> texture;
	D3D12_VERTEX_BUFFER_VIEW vb_view = {};
	ComPtr<ID3D12Resource> vertexBuffer;
	ComPtr<ID3D12RootSignature>	rootSignature;
	ComPtr<ID3D12PipelineState> pso;
	std::unique_ptr<DebugDrawPass> debugDrawPass;
	std::unique_ptr<ImGuiPass> imguiPass;
	UINT textureSRVIndex = UINT_MAX;
};


#pragma once

#include "Globals.h"

#include <array>
#include <vector>
#include <chrono>

class Module;
class D3D12Module;
class ResourcesModule;
class ModuleShaderDescriptors;
class CameraModule;
class TimeModule;
class Application
{
public:

	Application(int argc, wchar_t** argv, void* hWnd);
	~Application();

	bool         init();
	void         update();
	bool         cleanUp();

    
    
    inline D3D12Module* getD3D12() { return d3d12Module; }
    inline ResourcesModule* getResources() { return resourcesModule; }
    inline ModuleShaderDescriptors* getShaderDescriptors() { return shaderDescriptorsModule; }
    inline CameraModule* getCamera() { return cameraModule; }
	inline TimeModule* getTime() { return timeModule; }
    float                       getFPS() const { return 1000.0f * float(MAX_FPS_TICKS) / tickSum; }
    float                       getAvgElapsedMs() const { return tickSum / float(MAX_FPS_TICKS); }
    uint64_t                    getElapsedMilis() const { return elapsedMilis; }

    bool                        isPaused() const { return paused; }
    bool                        setPaused(bool p) { paused = p; return paused; }
    HWND getHWND();

private:
    enum { MAX_FPS_TICKS = 30 };
    typedef std::array<uint64_t, MAX_FPS_TICKS> TickList;

    std::vector<Module*> modules;
    D3D12Module* d3d12Module = nullptr;
    ResourcesModule* resourcesModule = nullptr;
    CameraModule* cameraModule = nullptr;
    ModuleShaderDescriptors* shaderDescriptorsModule = nullptr;
    TimeModule* timeModule = nullptr;

    uint64_t  lastMilis = 0;
    TickList  tickList;
    uint64_t  tickIndex;
    uint64_t  tickSum = 0;
    uint64_t  elapsedMilis = 0;
    bool      paused = false;
	HWND	  hWnd = nullptr;
};

extern Application* app;

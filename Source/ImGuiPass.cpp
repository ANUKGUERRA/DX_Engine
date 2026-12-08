
#include "Globals.h"
#include "ImGuiPass.h"

#include "Application.h"

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx12.h"
#include "TimeModule.h"


struct ToolBarData
{
    bool showAboutWindow = false;
    bool showDemoWindow = false;
    bool showFPSGraph = false;
};

static ToolBarData toolBarData;

static void AboutWindow()
{
    ImGui::Begin("About");

    ImGui::Text("Name: Learning DX12");
    ImGui::Text("Description: Engine made to learn DX12");

    if (ImGui::TreeNode("Libraries (with versions) used"))
    {
        // ImGui
        ImGui::Bullet();
        ImGui::TextLinkOpenURL(
            "Dear ImGui",
            "https://github.com/ocornut/imgui");

        ImGui::SameLine();
        ImGui::TextDisabled("v%s", IMGUI_VERSION);

        // Premake
        ImGui::Bullet();
        ImGui::TextLinkOpenURL(
            "Premake",
            "https://premake.github.io/");

        ImGui::SameLine();
        ImGui::TextDisabled("v5.0.0");

        // DXC
        ImGui::Bullet();
        ImGui::TextLinkOpenURL(
            "DirectX Shader Compiler (DXC)",
            "https://github.com/microsoft/DirectXShaderCompiler");

        ImGui::SameLine();
        ImGui::TextDisabled("TODO: Find the version");

        ImGui::TreePop();
    }

    ImGui::Text("Author: Anuk");

    ImGui::End();
}


static constexpr int MAX_FRAME_SAMPLES = 200;
static std::vector<float> frameTimeHistory;
static void FPSGraph()
{
    ImGui::Begin("FPS Graph", &toolBarData.showFPSGraph);

    TimeModule* timeModule = app->getTime();

    if (timeModule == nullptr)
    {
        ImGui::Text("TimeModule not available");
        ImGui::End();
        return;
    }

    float deltaTime = timeModule->DeltaTime();
    float fps = deltaTime > 0.0f ? 1.0f / deltaTime : 0.0f;

    float frameTimeMs = deltaTime * 1000.0f;

    frameTimeHistory.push_back(frameTimeMs);

    if (frameTimeHistory.size() > MAX_FRAME_SAMPLES)
    {
        frameTimeHistory.erase(frameTimeHistory.begin());
    }

    ImGui::Text("FPS: %.1f", fps);
    ImGui::Text("Frame Time: %.3f ms", frameTimeMs);
    ImGui::Separator();

    if (!frameTimeHistory.empty())
    {
        float maxFrameTime = *std::max_element(
            frameTimeHistory.begin(),
            frameTimeHistory.end());

        maxFrameTime = std::max(maxFrameTime, 16.67f);

        char overlay[64];
        snprintf(overlay, sizeof(overlay),
            "%.2f ms", frameTimeMs);

        ImGui::PlotLines(
            "Frame Time (ms)",
            frameTimeHistory.data(),
            static_cast<int>(frameTimeHistory.size()),
            0,
            overlay,
            0.0f,
            maxFrameTime * 1.2f,
            ImVec2(0, 150)
        );
    }

    ImGui::End();
}

static void ToolbarUI()
{
    if (toolBarData.showAboutWindow)
        AboutWindow();

    if (toolBarData.showFPSGraph)
        FPSGraph();

    if (toolBarData.showDemoWindow)
        ImGui::ShowDemoWindow(&toolBarData.showDemoWindow);

    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("View"))
        {
            if (ImGui::BeginMenu("Profiling"))
            {
                ImGui::MenuItem(
                    "FPS Graph",
                    nullptr,
                    &toolBarData.showFPSGraph);

                ImGui::EndMenu();
            }

            ImGui::MenuItem(
                "About",
                nullptr,
                &toolBarData.showAboutWindow);

            ImGui::Separator();

            ImGui::MenuItem(
                "DemoWindow",
                nullptr,
                &toolBarData.showDemoWindow);

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }
}

static void GuizmosMenu()
{
    ImGui::Begin("Guizmos");

    static bool showGrid = false;
    static bool showAxisTriad = false;

    ImGui::Checkbox("Show XZ Grid", &showGrid);
    ImGui::Checkbox("Show Axis Triad", &showAxisTriad);

    if (showGrid)
    {
        dd::xzSquareGrid(
            -10.0f, 10.0f, 0.0f, 1.0f,
            dd::colors::LightGray
        );
    }

    if (showAxisTriad)
    {
        dd::axisTriad(
            ddConvert(Matrix::Identity),
            0.1f, 1.0f
        );
    }

    ImGui::End();
}

ImGuiPass::ImGuiPass(
    ID3D12Device2* device,
    HWND hWnd,
    D3D12_CPU_DESCRIPTOR_HANDLE cpuTextHandle,
    D3D12_GPU_DESCRIPTOR_HANDLE gpuTextHandle)
{
    // It's not optimal but makes ImGuiPass independent from ModuleDescriptor slides
    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = 1;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;

    if (!cpuTextHandle.ptr || !gpuTextHandle.ptr)
    {
        device->CreateDescriptorHeap(
            &heapDesc,
            IID_PPV_ARGS(&heap));

        heap->SetName(L"ImGui Descriptor Heap");

        cpuTextHandle = heap->GetCPUDescriptorHandleForHeapStart();
        gpuTextHandle = heap->GetGPUDescriptorHandleForHeapStart();
    }

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hWnd);

    ImGui_ImplDX12_Init(
        device,
        FRAMES_IN_FLIGHT,
        DXGI_FORMAT_R8G8B8A8_UNORM,
        nullptr,
        cpuTextHandle,
        gpuTextHandle);

    // Load Fonts
    FILE* fp = fopen("c:\\Windows\\Fonts\\segoeui.ttf", "r");

    if (fp)
    {
        fclose(fp);
        io.Fonts->AddFontFromFileTTF(
            "c:\\Windows\\Fonts\\segoeui.ttf",
            18.0f);
    }
    else
    {
        io.Fonts->AddFontDefault();
    }

    io.Fonts->Build();
}

ImGuiPass::~ImGuiPass()
{
    ImGui_ImplDX12_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

void ImGuiPass::startFrame()
{
    // Start ImGui frame
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();

    ImGui::NewFrame();

    // Draw application UI
    ToolbarUI();
	GuizmosMenu();

}

void ImGuiPass::record(ID3D12GraphicsCommandList* commandList)
{
    BEGIN_EVENT(commandList, "ImGui Pass");

    ImGui::Render();

    // It's not optimal but makes ImGuiPass independent from ModuleDescriptor slides
    if (heap)
    {
        ID3D12DescriptorHeap* descriptorHeaps[] = { heap.Get() };
        commandList->SetDescriptorHeaps(1, descriptorHeaps);
    }

    ImGui_ImplDX12_RenderDrawData(
        ImGui::GetDrawData(),
        commandList);

    END_EVENT(commandList);
}

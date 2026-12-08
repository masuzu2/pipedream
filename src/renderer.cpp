#include "renderer.h"
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

// Dark loader-style theme: near-black bg, #7AA2F7 accent, rounded corners.
static void ApplyTheme() {
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding = 6.0f;
    st.FrameRounding = 4.0f;
    st.GrabRounding = 4.0f;
    st.PopupRounding = 4.0f;
    st.ScrollbarRounding = 6.0f;
    ImVec4 accent(0.478f, 0.635f, 0.969f, 1.0f);            // #7AA2F7
    st.Colors[ImGuiCol_WindowBg]        = ImVec4(0.055f, 0.055f, 0.070f, 0.94f);
    st.Colors[ImGuiCol_TitleBg]         = ImVec4(0.043f, 0.043f, 0.055f, 1.0f);
    st.Colors[ImGuiCol_TitleBgActive]   = ImVec4(0.066f, 0.066f, 0.086f, 1.0f);
    st.Colors[ImGuiCol_Text]            = ImVec4(0.92f, 0.93f, 0.95f, 1.0f);
    st.Colors[ImGuiCol_Border]          = ImVec4(accent.x, accent.y, accent.z, 0.35f);
    st.Colors[ImGuiCol_FrameBgHovered]  = ImVec4(accent.x, accent.y, accent.z, 0.15f);
    st.Colors[ImGuiCol_FrameBgActive]   = ImVec4(accent.x, accent.y, accent.z, 0.30f);
    st.Colors[ImGuiCol_Header]          = ImVec4(accent.x, accent.y, accent.z, 0.35f);
    st.Colors[ImGuiCol_HeaderHovered]   = ImVec4(accent.x, accent.y, accent.z, 0.55f);
    st.Colors[ImGuiCol_HeaderActive]    = accent;
    st.Colors[ImGuiCol_SliderGrab]      = accent;
    st.Colors[ImGuiCol_SliderGrabActive] = accent;
    st.Colors[ImGuiCol_CheckMark]       = accent;
    st.Colors[ImGuiCol_SeparatorHovered] = ImVec4(accent.x, accent.y, accent.z, 0.5f);
}

bool Renderer::Init(HWND hwnd, UINT width, UINT height) {
    hwnd_ = hwnd;
    DXGI_SWAP_CHAIN_DESC1 sd{};
    sd.Width = width;
    sd.Height = height;
    sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                   nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context);
    if (FAILED(hr)) return false;
    device_ = device;
    context_ = context;

    IDXGIDevice* dxgiDevice = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIFactory2* factory = nullptr;
    if (FAILED(device->QueryInterface(IID_PPV_ARGS(&dxgiDevice))) ||
        FAILED(dxgiDevice->GetAdapter(&adapter)) ||
        FAILED(adapter->GetParent(IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateSwapChainForHwnd(device, hwnd, &sd, nullptr, nullptr, &swap_))) {
        if (dxgiDevice) dxgiDevice->Release();
        if (adapter) adapter->Release();
        if (factory) factory->Release();
        return false;
    }
    factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
    dxgiDevice->Release();
    adapter->Release();
    factory->Release();

    CreateRenderTarget();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ApplyTheme();
    // Font with Thai glyphs (default ImGui font has none)
    {
        ImGuiIO& io = ImGui::GetIO();
        ImFontConfig fc;
        fc.OversampleH = 2; fc.OversampleV = 2;
        ImFont* font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\leelawui.ttf",
                                                    18.0f, &fc, io.Fonts->GetGlyphRangesThai());
        if (!font) io.Fonts->AddFontDefault();
    }
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device_, context_);
    return true;
}

void Renderer::CreateRenderTarget() {
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(swap_->GetBuffer(0, IID_PPV_ARGS(&back)))) {
        device_->CreateRenderTargetView(back, nullptr, &rtv_);
        back->Release();
    }
}

void Renderer::ReleaseRenderTarget() {
    if (rtv_) { rtv_->Release(); rtv_ = nullptr; }
}

void Renderer::NewFrame() {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void Renderer::Render() {
    ImGui::Render();
    context_->OMSetRenderTargets(1, &rtv_, nullptr);
    float clear[4] = {0.0f, 0.0f, 0.0f, 0.0f};   // fully transparent backdrop
    context_->ClearRenderTargetView(rtv_, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    swap_->Present(1, 0);
}

void Renderer::Resize(UINT width, UINT height) {
    if (!swap_) return;
    ReleaseRenderTarget();
    swap_->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    CreateRenderTarget();
}

void Renderer::Shutdown() {
    if (!device_) return;
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    ReleaseRenderTarget();
    if (swap_) swap_->Release();
    if (context_) context_->Release();
    if (device_) device_->Release();
    swap_ = nullptr; context_ = nullptr; device_ = nullptr;
}

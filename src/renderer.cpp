#include "renderer.h"
#include <cstdio>
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

// Dark loader-style theme (applied once, after context creation)
static void ApplyTheme() {
    ImGuiStyle& st = ImGui::GetStyle();
    st.WindowRounding = 6.0f;
    st.FrameRounding = 4.0f;
    st.GrabRounding = 4.0f;
    st.PopupRounding = 4.0f;
    st.ScrollbarRounding = 6.0f;
    ImVec4 accent(0.478f, 0.635f, 0.969f, 1.0f);            // #7AA2F7
    st.Colors[ImGuiCol_WindowBg]         = ImVec4(0.055f, 0.055f, 0.070f, 0.94f);
    st.Colors[ImGuiCol_TitleBg]          = ImVec4(0.043f, 0.043f, 0.055f, 1.0f);
    st.Colors[ImGuiCol_TitleBgActive]    = ImVec4(0.066f, 0.066f, 0.086f, 1.0f);
    st.Colors[ImGuiCol_Text]             = ImVec4(0.92f, 0.93f, 0.95f, 1.0f);
    st.Colors[ImGuiCol_Border]           = ImVec4(accent.x, accent.y, accent.z, 0.35f);
    st.Colors[ImGuiCol_FrameBgHovered]   = ImVec4(accent.x, accent.y, accent.z, 0.15f);
    st.Colors[ImGuiCol_FrameBgActive]    = ImVec4(accent.x, accent.y, accent.z, 0.30f);
    st.Colors[ImGuiCol_Header]           = ImVec4(accent.x, accent.y, accent.z, 0.35f);
    st.Colors[ImGuiCol_HeaderHovered]    = ImVec4(accent.x, accent.y, accent.z, 0.55f);
    st.Colors[ImGuiCol_HeaderActive]     = accent;
    st.Colors[ImGuiCol_SliderGrab]       = accent;
    st.Colors[ImGuiCol_SliderGrabActive] = accent;
    st.Colors[ImGuiCol_CheckMark]        = accent;
    st.Colors[ImGuiCol_SeparatorHovered] = ImVec4(accent.x, accent.y, accent.z, 0.5f);
}

bool Renderer::CreateDevice() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                   nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &context);
    if (FAILED(hr)) return false;
    device_ = device;
    context_ = context;
    return true;
}

static bool CreateSwapChainFor(ID3D11Device* device, HWND hwnd, UINT width, UINT height,
                               IDXGISwapChain1** out) {
    DXGI_SWAP_CHAIN_DESC1 sd{};
    sd.Width = width;
    sd.Height = height;
    sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    IDXGIDevice* dxgiDevice = nullptr;
    IDXGIAdapter* adapter = nullptr;
    IDXGIFactory2* factory = nullptr;
    bool ok = SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&dxgiDevice))) &&
              SUCCEEDED(dxgiDevice->GetAdapter(&adapter)) &&
              SUCCEEDED(adapter->GetParent(IID_PPV_ARGS(&factory))) &&
              SUCCEEDED(factory->CreateSwapChainForHwnd(device, hwnd, &sd, nullptr, nullptr, out));
    if (dxgiDevice) dxgiDevice->Release();
    if (adapter) adapter->Release();
    if (factory) factory->Release();
    return ok;
}

bool Renderer::Init(HWND hwnd, UINT width, UINT height) {
    if (!CreateDevice()) return false;
    if (!CreateSwapChainFor(device_, hwnd, width, height, &overlay_.swap)) return false;
    overlay_.hwnd = hwnd;
    overlay_.width = width;
    overlay_.height = height;
    CreateRenderTarget(overlay_);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ApplyTheme();
    {
        ImGuiIO& io = ImGui::GetIO();
        ImFontConfig fc;
        fc.OversampleH = 2;
        fc.OversampleV = 2;
        ImFont* font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\leelawui.ttf",
                                                    18.0f, &fc, io.Fonts->GetGlyphRangesThai());
        if (!font) io.Fonts->AddFontDefault();
    }
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(device_, context_);
    return true;
}

bool Renderer::AddTarget(HWND hwnd, UINT width, UINT height) {
    if (!device_) return false;
    if (!CreateSwapChainFor(device_, hwnd, width, height, &picker_.swap)) return false;
    picker_.hwnd = hwnd;
    picker_.width = width;
    picker_.height = height;
    CreateRenderTarget(picker_);
    return true;
}

void Renderer::CreateRenderTarget(Target& t) {
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(t.swap->GetBuffer(0, IID_PPV_ARGS(&back)))) {
        device_->CreateRenderTargetView(back, nullptr, &t.rtv);
        back->Release();
    }
}

void Renderer::ReleaseRenderTarget(Target& t) {
    if (t.rtv) { t.rtv->Release(); t.rtv = nullptr; }
}

Renderer::Target* Renderer::FindTarget(HWND hwnd) {
    if (overlay_.hwnd == hwnd) return &overlay_;
    if (picker_.hwnd == hwnd) return &picker_;
    return nullptr;
}

void Renderer::NewFrame() {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void Renderer::Render(HWND hwnd) {
    Target* t = FindTarget(hwnd);
    if (!t || !t->rtv) return;
    ImGui::Render();                       // build draw data for this frame
    ImDrawData* dd = ImGui::GetDrawData();
    if (!dd) return;
    context_->OMSetRenderTargets(1, &t->rtv, nullptr);
    float clear[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    context_->ClearRenderTargetView(t->rtv, clear);
    ImGui_ImplDX11_RenderDrawData(dd);
    t->swap->Present(1, 0);
}

void Renderer::Resize(HWND hwnd, UINT width, UINT height) {
    Target* t = FindTarget(hwnd);
    if (!t || !t->swap || width == 0 || height == 0) return;
    ReleaseRenderTarget(*t);
    t->swap->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
    t->width = width;
    t->height = height;
    CreateRenderTarget(*t);
}

void Renderer::Shutdown() {
    if (!device_) return;
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    ReleaseRenderTarget(overlay_);
    ReleaseRenderTarget(picker_);
    if (overlay_.swap) overlay_.swap->Release();
    if (picker_.swap) picker_.swap->Release();
    if (context_) context_->Release();
    if (device_) device_->Release();
    overlay_ = {};
    picker_ = {};
    device_ = nullptr;
}

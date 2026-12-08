#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>   // SDK on this machine: dxgi.h does not chain-include dxgi1_2.h
#include <cstdint>

// DX11 device + swapchain + ImGui backend bootstrap.
class Renderer {
public:
    bool Init(HWND hwnd, UINT width, UINT height);
    void NewFrame();
    void Render();                 // ImGui::Render + draw + present
    void Resize(UINT width, UINT height);
    void Shutdown();
    ~Renderer() { Shutdown(); }

private:
    void CreateRenderTarget();
    void ReleaseRenderTarget();
    HWND hwnd_ = nullptr;
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    IDXGISwapChain1* swap_ = nullptr;
    ID3D11RenderTargetView* rtv_ = nullptr;
};

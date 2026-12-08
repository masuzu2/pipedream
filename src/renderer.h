#pragma once
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>   // SDK on this machine: dxgi.h does not chain-include dxgi1_2.h
#include <cstdint>

// DX11 device + ImGui backend bootstrap. One swapchain per visible window;
// per frame, Render(hwnd) draws the ImGui frame into that window's swapchain.
class Renderer {
public:
    bool Init(HWND hwnd, UINT width, UINT height);
    bool AddTarget(HWND hwnd, UINT width, UINT height);   // extra window target
    void NewFrame();
    void Render(HWND hwnd);        // draw current ImGui frame into hwnd's swapchain
    void Resize(HWND hwnd, UINT width, UINT height);
    void Shutdown();
    ~Renderer() { Shutdown(); }

private:
    struct Target {
        HWND hwnd = nullptr;
        IDXGISwapChain1* swap = nullptr;
        ID3D11RenderTargetView* rtv = nullptr;
        UINT width = 0, height = 0;
    };
    bool CreateDevice();
    void CreateRenderTarget(Target& t);
    void ReleaseRenderTarget(Target& t);
    Target* FindTarget(HWND hwnd);
    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* context_ = nullptr;
    Target overlay_{};
    Target picker_{};
};

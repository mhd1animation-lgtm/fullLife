// src/main.cpp
// fullLife - Minimal Win32 + DirectX 11 + 60Hz FixedUpdate Bootstrap (C++20)

#include "core/Logger.h"


#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <chrono>
#include <cstdint>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

namespace {
    // Window & SwapChain state
    HWND g_hwnd = nullptr;
    UINT g_width = 1280;
    UINT g_height = 720;
    bool g_running = true;

    // DirectX 11 Core
    ComPtr<ID3D11Device>           g_device;
    ComPtr<ID3D11DeviceContext>    g_context;
    ComPtr<IDXGISwapChain>         g_swapChain;
    ComPtr<ID3D11RenderTargetView> g_renderTargetView;

    // Simulation Timing (ARCHITECTURE.md: FixedUpdate 60Hz -> Render)
    constexpr double kFixedDeltaTime = 1.0 / 60.0;
    constexpr double kMaxFrameDelta = 0.25; // Prevent spiral of death

    void CreateRenderTarget() {
        ComPtr<ID3D11Texture2D> backBuffer;
        if (SUCCEEDED(g_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer)))) {
            g_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &g_renderTargetView);
        }
    }

    void CleanupRenderTarget() {
        g_renderTargetView.Reset();
    }

    bool InitD3D11(HWND hwnd) {
        DXGI_SWAP_CHAIN_DESC scd = {};
        scd.BufferCount = 2;
        scd.BufferDesc.Width = g_width;
        scd.BufferDesc.Height = g_height;
        scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        scd.BufferDesc.RefreshRate.Numerator = 60;
        scd.BufferDesc.RefreshRate.Denominator = 1;
        scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        scd.OutputWindow = hwnd;
        scd.SampleDesc.Count = 1;
        scd.Windowed = TRUE;
        scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        UINT createFlags = 0;
#ifdef _DEBUG
        createFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

        D3D_FEATURE_LEVEL featureLevel;
        const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0 };

        HRESULT hr = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_HARDWARE,
            nullptr,
            createFlags,
            levels,
            1,
            D3D11_SDK_VERSION,
            &scd,
            &g_swapChain,
            &g_device,
            &featureLevel,
            &g_context
        );

        if (FAILED(hr)) {
            return false;
        }

        CreateRenderTarget();
        return true;
    }

    void FixedUpdate(double dt) {
        // TODO: PhysicsSystem::Update(dt), flush ContactListener queue, Player/Enemy tick
        (void)dt;
    }

    void Render() {
        if (!g_renderTargetView) return;

        // Clear with deep petroleum-blue background
        const float clearColor[4] = { 0.04f, 0.09f, 0.13f, 1.0f };
        g_context->OMSetRenderTargets(1, g_renderTargetView.GetAddressOf(), nullptr);
        g_context->ClearRenderTargetView(g_renderTargetView.Get(), clearColor);

        D3D11_VIEWPORT vp = {};
        vp.Width = static_cast<float>(g_width);
        vp.Height = static_cast<float>(g_height);
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        g_context->RSSetViewports(1, &vp);

        // TODO: Render Scene, Viewmodel, ImGui

        g_swapChain->Present(1, 0); // VSync ON
    }

    // Shutdown order per ARCHITECTURE.md:
    // Scene -> Audio -> Physics -> ImGui -> Renderer -> Window
    void Shutdown(HINSTANCE hInstance, const wchar_t* className) {
        // 1. Scene   (TODO)
        // 2. Audio   (TODO)
        // 3. Physics (TODO)
        // 4. ImGui   (TODO)

        // 5. Renderer
        CleanupRenderTarget();
        g_swapChain.Reset();
        g_context.Reset();
        g_device.Reset();

        // 6. Window
        if (g_hwnd) {
            DestroyWindow(g_hwnd);
            g_hwnd = nullptr;
        }
        UnregisterClassW(className, hInstance);
    }

    LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
        case WM_SIZE:
            if (g_device && wParam != SIZE_MINIMIZED) {
                g_width = LOWORD(lParam);
                g_height = HIWORD(lParam);
                CleanupRenderTarget();
                g_swapChain->ResizeBuffers(0, g_width, g_height, DXGI_FORMAT_UNKNOWN, 0);
                CreateRenderTarget();
            }
            return 0;

        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE) {
                g_running = false;
            }
            return 0;

        case WM_DESTROY:
            g_running = false;
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

int main() {
    core::Logger::Init("fullLife.log");
    LOG_INFO("fullLife engine starting up...");
    LOG_INFO("Window created: {}x{}", g_width, g_height);

    HINSTANCE hInstance = GetModuleHandleW(nullptr);
    const wchar_t* className = L"fullLifeWindowClass";

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = className;
    RegisterClassExW(&wc);

    RECT wr = { 0, 0, static_cast<LONG>(g_width), static_cast<LONG>(g_height) };
    AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);

    g_hwnd = CreateWindowW(
        className,
        L"fullLife (DX11 | 60Hz)",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left, wr.bottom - wr.top,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!g_hwnd || !InitD3D11(g_hwnd)) {
        Shutdown(hInstance, className);
        return -1;
    }

    ShowWindow(g_hwnd, SW_SHOWDEFAULT);
    UpdateWindow(g_hwnd);

    using Clock = std::chrono::steady_clock;
    auto prevTime = Clock::now();
    double accumulator = 0.0;

    MSG msg = {};
    while (g_running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) {
                g_running = false;
            }
        }
        if (!g_running) break;

        auto now = Clock::now();
        double frameDelta = std::chrono::duration<double>(now - prevTime).count();
        prevTime = now;

        if (frameDelta > kMaxFrameDelta) {
            frameDelta = kMaxFrameDelta;
        }
        accumulator += frameDelta;

        while (accumulator >= kFixedDeltaTime) {
            FixedUpdate(kFixedDeltaTime);
            accumulator -= kFixedDeltaTime;
        }

        Render();
    }

    Shutdown(hInstance, className);
    return 0;
}
#include "demo.hpp"
#include <imforge/imforge.hpp>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>
#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <string_view>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {
using Microsoft::WRL::ComPtr;
unsigned resize_width{}, resize_height{};

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam)) return 1;
    if (message == WM_SIZE && wparam != SIZE_MINIMIZED) {
        resize_width = LOWORD(lparam);
        resize_height = HIWORD(lparam);
        return 0;
    }
    if (message == WM_DPICHANGED) {
        const auto* bounds = reinterpret_cast<const RECT*>(lparam);
        SetWindowPos(window, nullptr, bounds->left, bounds->top, bounds->right - bounds->left,
                     bounds->bottom - bounds->top, SWP_NOZORDER | SWP_NOACTIVATE);
        return 0;
    }
    if (message == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

struct graphics {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11RenderTargetView> target;

    bool create_target() {
        ComPtr<ID3D11Texture2D> back;
        return SUCCEEDED(swap->GetBuffer(0, IID_PPV_ARGS(back.GetAddressOf()))) &&
               SUCCEEDED(device->CreateRenderTargetView(back.Get(), nullptr, target.ReleaseAndGetAddressOf()));
    }

    bool initialize(HWND window, bool software) {
        DXGI_SWAP_CHAIN_DESC desc{};
        desc.BufferCount = 2;
        desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.OutputWindow = window;
        desc.SampleDesc.Count = 1;
        desc.Windowed = TRUE;
        desc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
        auto create = [&](D3D_DRIVER_TYPE type) {
            return D3D11CreateDeviceAndSwapChain(nullptr, type, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
                &desc, swap.ReleaseAndGetAddressOf(), device.ReleaseAndGetAddressOf(), nullptr, context.ReleaseAndGetAddressOf());
        };
        if (software) {
            if (FAILED(create(D3D_DRIVER_TYPE_WARP))) return false;
        } else if (FAILED(create(D3D_DRIVER_TYPE_HARDWARE)) && FAILED(create(D3D_DRIVER_TYPE_WARP))) return false;
        return create_target();
    }

    bool resize(unsigned width, unsigned height) {
        context->OMSetRenderTargets(0, nullptr, nullptr);
        target.Reset();
        return SUCCEEDED(swap->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0)) && create_target();
    }
};
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR command, int show) {
    const std::wstring_view arguments = command ? command : L"";
    const bool smoke = arguments.find(L"--smoke") != std::wstring_view::npos;
    const bool motion = arguments.find(L"--motion") != std::wstring_view::npos;
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = L"ImforgeExample";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    if (!RegisterClassExW(&wc)) return 1;
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Imforge example", WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1024, 780, nullptr, nullptr, instance, nullptr);
    if (!hwnd) {
        UnregisterClassW(wc.lpszClassName, instance);
        return 1;
    }
    graphics gfx;
    bool ok = gfx.initialize(hwnd, smoke);
    if (ok) {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
#ifdef IMGUI_HAS_DOCK
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
#endif
        if (GetFileAttributesW(L"C:/Windows/Fonts/segoeui.ttf") != INVALID_FILE_ATTRIBUTES)
            ImGui::GetIO().Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf", 16.f);
        const bool platform = ImGui_ImplWin32_Init(hwnd);
        const bool renderer = platform && ImGui_ImplDX11_Init(gfx.device.Get(), gfx.context.Get());
        if (renderer) {
            if (!smoke) {
                ShowWindow(hwnd, show);
                UpdateWindow(hwnd);
            }
            bool running = true;
            unsigned frames = 0;
            while (running) {
                MSG msg{};
                while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                    if (msg.message == WM_QUIT) running = false;
                }
                if (!running) break;
                if (IsIconic(hwnd)) { WaitMessage(); continue; }
                if (resize_width && resize_height) {
                    if (!gfx.resize(resize_width, resize_height)) { ok = false; break; }
                    resize_width = resize_height = 0;
                }
                ImGui_ImplDX11_NewFrame();
                ImGui_ImplWin32_NewFrame();
                prepare_demo(ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd));
                ImGui::NewFrame();
                draw_demo(motion, smoke ? static_cast<int>(frames) : -1);
                ImGui::Render();
                constexpr float clear[]{.055f, .06f, .075f, 1.f};
                gfx.context->OMSetRenderTargets(1, gfx.target.GetAddressOf(), nullptr);
                gfx.context->ClearRenderTargetView(gfx.target.Get(), clear);
                ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
                if (FAILED(gfx.swap->Present(smoke ? 0 : 1, 0))) { ok = false; break; }
                if (smoke && ++frames == 40) break;
            }
            ImGui_ImplDX11_Shutdown();
        } else ok = false;
        if (platform) ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
    }
    if (IsWindow(hwnd)) DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, instance);
    return ok ? 0 : 1;
}

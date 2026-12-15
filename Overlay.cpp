#include "Overlay.h"
#include "Config.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include <d3d11.h>
#include <tchar.h>
#include <stdarg.h>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dwmapi.lib")

// Forward declare ImGui Win32 handler
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// DX11 globals
static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;
static HWND g_hwnd = nullptr;

// ImGui globals
static bool g_ShowMenu = true;
static bool g_Running = true;

namespace Overlay {
    bool bShowMenu = true;
    bool bRunning = true;
    int ScreenWidth = 1920;
    int ScreenHeight = 1080;
    ID3D11ShaderResourceView* pFontTexture = nullptr;

    // Forward declarations
    bool CreateDeviceD3D(HWND hWnd);
    void CleanupDeviceD3D();
    void CreateRenderTarget();
    void CleanupRenderTarget();
    LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

    // Tab indices
    enum TabIndex {
        TAB_AIMBOT = 0,
        TAB_VISUALS = 1,
        TAB_MISC = 2,
        TAB_AUTOFARM = 3,
        TAB_COUNT = 4
    };

    static int CurrentTab = TAB_AIMBOT;
    static const char* TabNames[] = { "Aimbot", "Visuals", "Misc", "Auto Farm" };

    bool Init(InitParams params) {
        ScreenWidth = params.screenWidth;
        ScreenHeight = params.screenHeight;

        WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, WndProc, 0L, 0L,
                         GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr,
                         _T("FortniteOverlay"), nullptr };
        RegisterClassEx(&wc);

        g_hwnd = CreateWindowEx(
            WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED,
            wc.lpszClassName,
            _T("Overlay"),
            WS_POPUP,
            0, 0, ScreenWidth, ScreenHeight,
            nullptr, nullptr, wc.hInstance, nullptr);

        // Set layered window for transparency
        SetLayeredWindowAttributes(g_hwnd, RGB(0, 0, 0), 255, LWA_COLORKEY | LWA_ALPHA);

        // Make window click-through
        SetWindowLong(g_hwnd, GWL_EXSTYLE,
            GetWindowLong(g_hwnd, GWL_EXSTYLE) | WS_EX_LAYERED | WS_EX_TRANSPARENT);

        if (!CreateDeviceD3D(g_hwnd)) {
            CleanupDeviceD3D();
            UnregisterClass(wc.lpszClassName, wc.hInstance);
            return false;
        }

        ShowWindow(g_hwnd, SW_SHOWDEFAULT);
        UpdateWindow(g_hwnd);

        // Setup Dear ImGui context
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        // Setup style (gamesense-like dark theme)
        ImGui::StyleColorsDark();
        ImGuiStyle& style = ImGui::GetStyle();

        style.WindowRounding = 0.0f;
        style.ChildRounding = 0.0f;
        style.FrameRounding = 0.0f;
        style.GrabRounding = 0.0f;
        style.PopupRounding = 0.0f;
        style.ScrollbarRounding = 0.0f;

        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.06f, 0.06f, 0.94f);
        style.Colors[ImGuiCol_ChildBg] = ImVec4(0.08f, 0.08f, 0.08f, 0.94f);
        style.Colors[ImGuiCol_PopupBg] = ImVec4(0.08f, 0.08f, 0.08f, 0.94f);
        style.Colors[ImGuiCol_Border] = ImVec4(0.20f, 0.20f, 0.20f, 0.60f);
        style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        style.Colors[ImGuiCol_FrameBg] = ImVec4(0.15f, 0.15f, 0.15f, 0.54f);
        style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.20f, 0.20f, 0.54f);
        style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.25f, 0.25f, 0.25f, 0.54f);
        style.Colors[ImGuiCol_TitleBg] = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
        style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.06f, 0.06f, 0.06f, 1.00f);
        style.Colors[ImGuiCol_TitleBgCollapsed] = ImVec4(0.00f, 0.00f, 0.00f, 0.51f);
        style.Colors[ImGuiCol_MenuBarBg] = ImVec4(0.14f, 0.14f, 0.14f, 1.00f);
        style.Colors[ImGuiCol_ScrollbarBg] = ImVec4(0.02f, 0.02f, 0.02f, 0.53f);
        style.Colors[ImGuiCol_ScrollbarGrab] = ImVec4(0.31f, 0.31f, 0.31f, 1.00f);
        style.Colors[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.41f, 0.41f, 0.41f, 1.00f);
        style.Colors[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.51f, 0.51f, 0.51f, 1.00f);
        style.Colors[ImGuiCol_CheckMark] = ImVec4(0.31f, 0.69f, 0.95f, 1.00f);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.31f, 0.69f, 0.95f, 1.00f);
        style.Colors[ImGuiCol_SliderGrabActive] = ImVec4(0.41f, 0.79f, 1.00f, 1.00f);
        style.Colors[ImGuiCol_Button] = ImVec4(0.15f, 0.15f, 0.15f, 0.54f);
        style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.20f, 0.20f, 0.20f, 0.54f);
        style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.25f, 0.25f, 0.25f, 0.54f);
        style.Colors[ImGuiCol_Header] = ImVec4(0.15f, 0.15f, 0.15f, 0.54f);
        style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.20f, 0.20f, 0.54f);
        style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.25f, 0.25f, 0.25f, 0.54f);
        style.Colors[ImGuiCol_Separator] = ImVec4(0.20f, 0.20f, 0.20f, 0.60f);
        style.Colors[ImGuiCol_SeparatorHovered] = ImVec4(0.30f, 0.30f, 0.30f, 0.78f);
        style.Colors[ImGuiCol_SeparatorActive] = ImVec4(0.40f, 0.40f, 0.40f, 1.00f);
        style.Colors[ImGuiCol_ResizeGrip] = ImVec4(0.26f, 0.59f, 0.98f, 0.20f);
        style.Colors[ImGuiCol_ResizeGripHovered] = ImVec4(0.26f, 0.59f, 0.98f, 0.67f);
        style.Colors[ImGuiCol_ResizeGripActive] = ImVec4(0.26f, 0.59f, 0.98f, 0.95f);
        style.Colors[ImGuiCol_Tab] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
        style.Colors[ImGuiCol_TabHovered] = ImVec4(0.38f, 0.38f, 0.38f, 0.80f);
        style.Colors[ImGuiCol_TabSelected] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_TabDimmed] = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
        style.Colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
        style.Colors[ImGuiCol_PlotLines] = ImVec4(0.61f, 0.61f, 0.61f, 1.00f);
        style.Colors[ImGuiCol_PlotLinesHovered] = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
        style.Colors[ImGuiCol_PlotHistogram] = ImVec4(0.90f, 0.70f, 0.00f, 1.00f);
        style.Colors[ImGuiCol_PlotHistogramHovered] = ImVec4(1.00f, 0.60f, 0.00f, 1.00f);
        style.Colors[ImGuiCol_TextSelectedBg] = ImVec4(0.26f, 0.59f, 0.98f, 0.35f);
        style.Colors[ImGuiCol_DragDropTarget] = ImVec4(1.00f, 1.00f, 0.00f, 0.90f);
        style.Colors[ImGuiCol_NavHighlight] = ImVec4(0.26f, 0.59f, 0.98f, 1.00f);
        style.Colors[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
        style.Colors[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
        style.Colors[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);

        // Setup Platform/Renderer bindings
        ImGui_ImplWin32_Init(g_hwnd);
        ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

        return true;
    }

    void Shutdown() {
        ImGui_ImplDX11_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        CleanupDeviceD3D();
        DestroyWindow(g_hwnd);
    }

    bool BeginFrame() {
        if (!g_Running) return false;

        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT)
                g_Running = false;
        }
        if (!g_Running) return false;

        // Start the Dear ImGui frame
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        return true;
    }

    void EndFrame() {
        ImGui::EndFrame();

        ImGui::Render();
        const float clear_color[] = { 0.0f, 0.0f, 0.0f, 0.0f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0);
    }

    // Drawing functions
    void DrawLine(float x1, float y1, float x2, float y2, unsigned int color, float thickness) {
        ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
        draw_list->AddLine(ImVec2(x1, y1), ImVec2(x2, y2), color, thickness);
    }

    void DrawRect(float x, float y, float w, float h, unsigned int color, float thickness) {
        ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
        draw_list->AddRect(ImVec2(x, y), ImVec2(x + w, y + h), color, 0.0f, 0, thickness);
    }

    void DrawFilledRect(float x, float y, float w, float h, unsigned int color) {
        ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
        draw_list->AddRectFilled(ImVec2(x, y), ImVec2(x + w, y + h), color);
    }

    void DrawText(float x, float y, unsigned int color, float fontSize, const char* fmt, ...) {
        char buffer[1024];
        va_list args;
        va_start(args, fmt);
        vsnprintf(buffer, sizeof(buffer), fmt, args);
        va_end(args);

        ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
        draw_list->AddText(nullptr, fontSize, ImVec2(x, y), color, buffer);
    }

    void DrawCircle(float cx, float cy, float radius, unsigned int color, int segments, float thickness) {
        ImDrawList* draw_list = ImGui::GetBackgroundDrawList();
        draw_list->AddCircle(ImVec2(cx, cy), radius, color, segments, thickness);
    }

    // GUI rendering
    void RenderGUI() {
        if (!bShowMenu) return;

        ImGui::SetNextWindowSize(ImVec2(600, 400), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos(ImVec2(100, 100), ImGuiCond_FirstUseEver);

        ImGui::Begin("Fortnite Cheat", &bShowMenu, ImGuiWindowFlags_NoCollapse);

        // Tab bar
        if (ImGui::BeginTabBar("Tabs")) {
            for (int i = 0; i < TAB_COUNT; i++) {
                if (ImGui::BeginTabItem(TabNames[i])) {
                    CurrentTab = i;
                    ImGui::EndTabItem();
                }
            }
            ImGui::EndTabBar();
        }

        ImGui::Separator();

        // Tab content
        switch (CurrentTab) {
            case TAB_AIMBOT:
                ImGui::Text("Aimbot Settings");
                ImGui::Separator();
                ImGui::Checkbox("Enabled", &Config::Aimbot::Enabled);
                if (Config::Aimbot::Enabled) {
                    ImGui::SliderFloat("FOV", &Config::Aimbot::FOV, 10.0f, 300.0f);
                    ImGui::SliderFloat("Smoothing", &Config::Aimbot::Smoothing, 1.0f, 20.0f);
                    ImGui::Combo("Target Bone", &Config::Aimbot::TargetBone, "Head\0Neck\0Chest\0");
                    ImGui::Checkbox("Visibility Check", &Config::Aimbot::VisibilityCheck);
                    ImGui::Checkbox("Team Check", &Config::Aimbot::TeamCheck);
                    ImGui::Checkbox("Auto Shoot", &Config::Aimbot::AutoShoot);
                }
                break;

            case TAB_VISUALS:
                ImGui::Text("ESP Settings");
                ImGui::Separator();
                ImGui::Checkbox("ESP Enabled", &Config::ESP::Enabled);
                if (Config::ESP::Enabled) {
                    ImGui::Checkbox("Box ESP", &Config::ESP::BoxESP);
                    ImGui::Checkbox("Skeleton", &Config::ESP::Skeleton);
                    ImGui::Checkbox("Health Bar", &Config::ESP::HealthBar);
                    ImGui::Checkbox("Name + Distance", &Config::ESP::NameDistance);
                    ImGui::Checkbox("Weapon Info", &Config::ESP::WeaponInfo);
                    ImGui::Checkbox("Snaplines", &Config::ESP::Snaplines);
                    ImGui::Checkbox("Chest ESP", &Config::ESP::ChestESP);
                    ImGui::Checkbox("Loot ESP", &Config::ESP::LootESP);
                }
                break;

            case TAB_MISC:
                ImGui::Text("Misc Settings");
                ImGui::Separator();

                ImGui::Text("Triggerbot");
                ImGui::Checkbox("Enabled", &Config::Triggerbot::Enabled);
                if (Config::Triggerbot::Enabled) {
                    ImGui::SliderInt("Delay (ms)", &Config::Triggerbot::Delay, 10, 500);
                    ImGui::Checkbox("Hold Key", &Config::Triggerbot::HoldKey);
                }

                ImGui::Separator();
                ImGui::Text("No Recoil");
                ImGui::Checkbox("Enabled", &Config::NoRecoil::Enabled);
                if (Config::NoRecoil::Enabled) {
                    ImGui::SliderFloat("Reduction", &Config::NoRecoil::RecoilReduction, 0.0f, 1.0f);
                }

                ImGui::Separator();
                ImGui::Text("No Spread");
                ImGui::Checkbox("Enabled", &Config::NoSpread::Enabled);
                if (Config::NoSpread::Enabled) {
                    ImGui::SliderFloat("Reduction", &Config::NoSpread::SpreadReduction, 0.0f, 1.0f);
                }

                ImGui::Separator();
                ImGui::Text("FOV Changer");
                ImGui::Checkbox("Enabled", &Config::FOVChanger::Enabled);
                if (Config::FOVChanger::Enabled) {
                    ImGui::SliderFloat("FOV", &Config::FOVChanger::FOVValue, 60.0f, 150.0f);
                }

                ImGui::Separator();
                ImGui::Text("God Mode");
                ImGui::Checkbox("Enabled", &Config::GodMode::Enabled);
                if (Config::GodMode::Enabled) {
                    ImGui::Checkbox("Storm Protection", &Config::GodMode::StormProtection);
                    ImGui::SliderFloat("Health Override", &Config::GodMode::HealthOverride, 0.0f, 500.0f);
                    ImGui::Checkbox("Infinite Materials", &Config::GodMode::InfiniteMaterials);
                }
                break;

            case TAB_AUTOFARM:
                ImGui::Text("Auto Farm Settings");
                ImGui::Separator();
                ImGui::Checkbox("Auto Farm Enabled", &Config::AutoFarm::Enabled);
                if (Config::AutoFarm::Enabled) {
                    ImGui::Checkbox("Auto Land from Bus", &Config::AutoFarm::AutoLand);
                    ImGui::Checkbox("Auto Loot", &Config::AutoFarm::AutoLoot);
                    ImGui::Checkbox("Auto Farm Materials", &Config::AutoFarm::AutoFarmMaterials);
                    ImGui::Checkbox("Move to Safe Zone", &Config::AutoFarm::MoveToSafeZone);
                    ImGui::Checkbox("Auto Chests", &Config::AutoFarm::AutoChests);
                    ImGui::SliderFloat("Farm Radius", &Config::AutoFarm::FarmRadius, 100.0f, 2000.0f);
                    ImGui::SliderInt("Min Materials", &Config::AutoFarm::MinMaterials, 100, 2000);
                }
                break;
        }

        ImGui::End();
    }

    // DX11 setup
    bool CreateDeviceD3D(HWND hWnd) {
        DXGI_SWAP_CHAIN_DESC sd;
        ZeroMemory(&sd, sizeof(sd));
        sd.BufferCount = 2;
        sd.BufferDesc.Width = 0;
        sd.BufferDesc.Height = 0;
        sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.BufferDesc.RefreshRate.Numerator = 60;
        sd.BufferDesc.RefreshRate.Denominator = 1;
        sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.OutputWindow = hWnd;
        sd.SampleDesc.Count = 1;
        sd.SampleDesc.Quality = 0;
        sd.Windowed = TRUE;
        sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

        UINT createDeviceFlags = 0;
        D3D_FEATURE_LEVEL featureLevel;
        const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };

        HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
            createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
            &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
        if (res == DXGI_ERROR_UNSUPPORTED)
            res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr,
                createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd,
                &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
        if (res != S_OK)
            return false;

        CreateRenderTarget();
        return true;
    }

    void CleanupDeviceD3D() {
        CleanupRenderTarget();
        if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
        if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
        if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
    }

    void CreateRenderTarget() {
        ID3D11Texture2D* pBackBuffer;
        g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }

    void CleanupRenderTarget() {
        if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
    }

    LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;

        switch (msg) {
            case WM_SIZE:
                if (wParam == SIZE_MINIMIZED)
                    return 0;
                ScreenWidth = (UINT)LOWORD(lParam);
                ScreenHeight = (UINT)HIWORD(lParam);
                CleanupRenderTarget();
                if (g_pSwapChain) {
                    g_pSwapChain->ResizeBuffers(0, ScreenWidth, ScreenHeight, DXGI_FORMAT_UNKNOWN, 0);
                    CreateRenderTarget();
                }
                return 0;
            case WM_SYSCOMMAND:
                if ((wParam & 0xfff0) == SC_KEYMENU)
                    return 0;
                break;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
}

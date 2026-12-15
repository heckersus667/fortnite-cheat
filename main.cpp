#include <windows.h>
#include <iostream>
#include <thread>
#include <chrono>
#include <filesystem>

#include "Offsets.h"
#include "Driver.h"
#include "Config.h"
#include "Structures.h"
#include "Renderer.h"
#include "Overlay.h"
#include "Aimbot.h"
#include "ESP.h"
#include "Triggerbot.h"
#include "NoRecoil.h"
#include "GodMode.h"
#include "AutoFarm.h"
#include "Logger.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dwmapi.lib")

// Global state
struct GameState {
    HANDLE hProcess;
    uintptr_t baseAddress;
    uintptr_t localPawn;
    uintptr_t localController;
    Renderer::CameraInfo camera;
    bool isInitialized;
};

GameState g_GameState = { nullptr, 0, 0, 0, {}, false };

// Initialize game state
bool InitializeGame() {
    LOG("=== Starting game initialization ===");
    
    // Get Fortnite process
    DWORD processId = Driver::GetProcessId(L"FortniteClient-Win64-Shipping.exe");
    if (!processId) {
        LOG_ERROR("Fortnite process not found");
        std::cerr << "[!] Fortnite process not found" << std::endl;
        return false;
    }

    g_GameState.hProcess = Driver::GetProcessHandle(processId);
    if (!g_GameState.hProcess || g_GameState.hProcess == INVALID_HANDLE_VALUE) {
        LOG_ERROR("Failed to get process handle");
        std::cerr << "[!] Failed to get process handle" << std::endl;
        return false;
    }

    // Get base address
    LOG("Attempting to get base address...");
    g_GameState.baseAddress = Driver::GetModuleBase(g_GameState.hProcess, L"FortniteClient-Win64-Shipping.exe");
    if (!g_GameState.baseAddress) {
        LOG_ERROR("Failed to get base address - check logs for module list");
        std::cerr << "[!] Failed to get base address - check logs directory for details" << std::endl;
        return false;
    }

    LOG_HEX("Base address", g_GameState.baseAddress);
    
    std::cout << "[+] Fortnite process found (PID: " << processId << ")" << std::endl;
    std::cout << "[+] Base address: 0x" << std::hex << g_GameState.baseAddress << std::endl;
    
    LOG_SUCCESS("Game initialization completed successfully");

    g_GameState.isInitialized = true;
    return true;
}

// Update camera info
void UpdateCamera() {
    if (!g_GameState.baseAddress) return;

    uintptr_t world = Driver::Read<uintptr_t>(g_GameState.hProcess, g_GameState.baseAddress + Offsets::UWORLD);
    if (!world) return;

    uintptr_t localPlayer = Driver::Read<uintptr_t>(g_GameState.hProcess, world + 0x108);
    if (!localPlayer) return;

    uintptr_t viewInfo = Driver::Read<uintptr_t>(g_GameState.hProcess, localPlayer + 0x730);
    if (!viewInfo) return;

    g_GameState.camera.Location = Driver::Read<Vector3>(g_GameState.hProcess, viewInfo + 0x420);
    g_GameState.camera.Rotation = Driver::Read<FRotator>(g_GameState.hProcess, viewInfo + 0x430);
    g_GameState.camera.FOV = Driver::Read<float>(g_GameState.hProcess, viewInfo + 0x440);
}

// Get local player pawn and controller
void UpdateLocalPlayer() {
    if (!g_GameState.baseAddress) return;

    uintptr_t world = Driver::Read<uintptr_t>(g_GameState.hProcess, g_GameState.baseAddress + Offsets::UWORLD);
    if (!world) return;

    uintptr_t localPlayer = Driver::Read<uintptr_t>(g_GameState.hProcess, world + 0x108);
    if (!localPlayer) return;

    g_GameState.localPawn = Driver::Read<uintptr_t>(g_GameState.hProcess, localPlayer + 0x338);
    g_GameState.localController = Driver::Read<uintptr_t>(g_GameState.hProcess, localPlayer + 0x30);
}

// Update player cache for ESP/Aimbot
void UpdatePlayerCache() {
    if (!g_GameState.baseAddress || !g_GameState.localPawn) return;

    Aimbot::CachedPlayers.clear();

    uintptr_t world = Driver::Read<uintptr_t>(g_GameState.hProcess, g_GameState.baseAddress + Offsets::UWORLD);
    if (!world) return;

    uintptr_t level = Driver::Read<uintptr_t>(g_GameState.hProcess, world + 0x160);
    if (!level) return;

    uintptr_t actorList = Driver::Read<uintptr_t>(g_GameState.hProcess, level + 0x98);
    int actorCount = Driver::Read<int>(g_GameState.hProcess, level + 0xA0);

    if (actorCount < 0 || actorCount > 1000) return;

    int myTeamIndex = Driver::Read<int>(g_GameState.hProcess, g_GameState.localPawn + Offsets::PlayerState + Offsets::TeamIndex);

    for (int i = 0; i < actorCount; i++) {
        uintptr_t actor = Driver::Read<uintptr_t>(g_GameState.hProcess, actorList + i * sizeof(uintptr_t));
        if (!actor || actor == g_GameState.localPawn) continue;

        // Check if it's a player pawn (simplified check)
        uintptr_t playerState = Driver::Read<uintptr_t>(g_GameState.hProcess, actor + Offsets::PlayerState);
        if (!playerState) continue;

        int teamIndex = Driver::Read<int>(g_GameState.hProcess, playerState + Offsets::TeamIndex);

        // Team check
        if (Config::Aimbot::TeamCheck && teamIndex == myTeamIndex) continue;

        // Get player data
        Aimbot::PlayerData player;
        player.Actor = actor;
        player.Pawn = actor;
        player.Controller = g_GameState.localController;
        player.Mesh = Driver::Read<uintptr_t>(g_GameState.hProcess, actor + Offsets::Mesh);
        player.RootComponent = Driver::Read<uintptr_t>(g_GameState.hProcess, actor + Offsets::RootComponent);
        player.Position = Driver::Read<Vector3>(g_GameState.hProcess, player.RootComponent + Offsets::RelativeLocation);
        player.Health = Driver::Read<float>(g_GameState.hProcess, actor + Offsets::Health);
        player.MaxHealth = Driver::Read<float>(g_GameState.hProcess, actor + Offsets::MaxHealth);
        player.Distance = Renderer::GetDistance(g_GameState.camera.Location, player.Position);
        player.TeamIndex = teamIndex;
        player.bIsDying = Driver::Read<bool>(g_GameState.hProcess, actor + 0x708);
        player.bIsDBNO = Driver::Read<bool>(g_GameState.hProcess, actor + 0x709);

        // Get head bone position
        if (player.Mesh) {
            player.HeadPosition = Aimbot::GetBonePosition(g_GameState.hProcess, player.Mesh, (int)EBoneIndex::Head);
        }

        // Visibility check
        player.IsVisible = Config::Aimbot::VisibilityCheck ? 
            Aimbot::IsVisible(g_GameState.hProcess, g_GameState.localController, actor) : true;

        // Get player name (simplified)
        player.Name = "Player";

        if (player.Health > 0) {
            Aimbot::CachedPlayers.push_back(player);
        }
    }
}

// Main game loop
void GameLoop() {
    LOG("Starting game loop");
    
    while (g_GameState.isInitialized) {
        // Update game state
        UpdateCamera();
        UpdateLocalPlayer();
        UpdatePlayerCache();

        // Run modules
        Aimbot::Run(g_GameState.hProcess, g_GameState.baseAddress);
        Triggerbot::Run(g_GameState.hProcess, g_GameState.baseAddress, g_GameState.localPawn);
        NoRecoil::Run(g_GameState.hProcess, g_GameState.baseAddress, g_GameState.localPawn);
        GodMode::Run(g_GameState.hProcess, g_GameState.baseAddress, g_GameState.localPawn);
        AutoFarm::Run(g_GameState.hProcess, g_GameState.baseAddress, g_GameState.localPawn, g_GameState.localController);

        // Limit to 60 FPS
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}

// Render loop
void RenderLoop() {
    LOG("Starting render loop");
    
    Overlay::InitParams params;
    params.hInstance = GetModuleHandle(nullptr);
    params.screenWidth = GetSystemMetrics(SM_CXSCREEN);
    params.screenHeight = GetSystemMetrics(SM_CYSCREEN);

    if (!Overlay::Init(params)) {
        LOG_ERROR("Failed to initialize overlay");
        std::cerr << "[!] Failed to initialize overlay" << std::endl;
        return;
    }

    LOG_SUCCESS("Overlay initialized successfully");
    std::cout << "[+] Overlay initialized" << std::endl;

    while (Overlay::bRunning) {
        if (!Overlay::BeginFrame()) break;

        // Render ESP
        if (g_GameState.isInitialized) {
            ESP::Render(nullptr, Aimbot::CachedPlayers, g_GameState.camera,
                       Overlay::ScreenWidth, Overlay::ScreenHeight);
        }

        // Render GUI
        Overlay::RenderGUI();

        Overlay::EndFrame();
    }

    Overlay::Shutdown();
    LOG("Overlay shutdown");
}

// Menu toggle
void MenuToggleThread() {
    while (true) {
        if (GetAsyncKeyState(Config::GUI::MenuKey) & 1) {
            Overlay::bShowMenu = !Overlay::bShowMenu;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

int main() {
    // Initialize logger
    Logger::Instance().Init();
    
    // Console setup
    AllocConsole();
    FILE* fptr;
    freopen_s(&fptr, "CONOUT$", "w", stdout);
    freopen_s(&fptr, "CONOUT$", "w", stderr);
    freopen_s(&fptr, "CONIN$", "r", stdin);

    std::cout << "=====================================" << std::endl;
    std::cout << "   Fortnite External Cheat v1.0.2" << std::endl;
    std::cout << "   Build 44.00 Offsets" << std::endl;
    std::cout << "=====================================" << std::endl;
    std::cout << std::endl;
    std::cout << "[i] Logging to: " << Logger::Instance().GetLogPath() << std::endl;
    std::cout << std::endl;

    LOG("=== Cheat started ===");
    LOG_HEX("Console output", (uintptr_t)stdout);

    // Initialize game
    if (!InitializeGame()) {
        LOG_ERROR("Game initialization failed");
        std::cout << "[!] Press ENTER to exit..." << std::endl;
        std::cin.get();
        LOG("User pressed ENTER to exit");
        return 1;
    }

    LOG_SUCCESS("Game initialized successfully");
    std::cout << "[+] Game initialized successfully" << std::endl;
    std::cout << "[+] Press HOME to toggle menu" << std::endl;
    std::cout << "[+] Press END to exit" << std::endl;
    std::cout << std::endl;

    // Initialize modules
    LOG("Initializing modules...");
    Aimbot::Init();
    Triggerbot::Init();
    NoRecoil::Init();
    GodMode::Init();
    AutoFarm::Init();
    LOG_SUCCESS("All modules initialized");

    // Start threads
    LOG("Starting threads...");
    std::thread menuThread(MenuToggleThread);
    std::thread gameThread(GameLoop);
    std::thread renderThread(RenderLoop);

    LOG("All threads started, entering main loop");

    // Wait for exit key
    while (true) {
        if (GetAsyncKeyState(VK_END) & 1) {
            LOG("User pressed END, exiting...");
            std::cout << "[!] Exiting..." << std::endl;
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    LOG("Shutting down...");

    // Cleanup
    Overlay::bRunning = false;
    g_GameState.isInitialized = false;

    menuThread.join();
    gameThread.join();
    renderThread.join();

    if (g_GameState.hProcess) {
        CloseHandle(g_GameState.hProcess);
    }

    // Free console
    FreeConsole();

    LOG("=== Cheat shutdown complete ===");

    return 0;
}

// DLL entry point (if compiled as DLL)
BOOL APIENTRY DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved) {
    switch (dwReason) {
        case DLL_PROCESS_ATTACH:
            DisableThreadLibraryCalls(hModule);
            // Start main in a new thread
            CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)main, nullptr, 0, nullptr);
            break;
        case DLL_PROCESS_DETACH:
            break;
    }
    return TRUE;
}

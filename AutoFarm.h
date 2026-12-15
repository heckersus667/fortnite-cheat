#pragma once
#include "Structures.h"
#include <windows.h>
#include <vector>
#include <string>

namespace AutoFarm {
    enum class FarmState {
        Idle,
        DroppingFromBus,
        Looting,
        FarmingMaterials,
        MovingToSafeZone,
        AvoidingStorm,
        Fighting,
        ChestLooting,
    };

    struct LootItem {
        Vector3 Position;
        float Distance;
        std::string Name;
        uintptr_t Actor;
        int Rarity; // 0=common, 1=uncommon, 2=rare, 3=epic, 4=legendary
    };

    struct ChestData {
        Vector3 Position;
        float Distance;
        uintptr_t Actor;
        bool bOpened;
    };

    void Init();
    void Run(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController);

    // State machine
    void UpdateState(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController);

    // Sub-functions
    void DropFromBus(HANDLE hProcess, uintptr_t localPawn, uintptr_t localController);
    void FindAndLootItems(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController);
    void FarmMaterials(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController);
    void MoveToSafeZone(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController);
    void AvoidStorm(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController);
    void LootChests(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController);

    // Movement helpers
    void MoveToPosition(HANDLE hProcess, uintptr_t localPawn, uintptr_t localController, Vector3 target);
    void AimAtPosition(HANDLE hProcess, uintptr_t localController, Vector3 target);
    void PickaxeSwing(HANDLE hProcess, uintptr_t localController);

    // Get storm safe zone info
    Vector3 GetSafeZoneCenter(HANDLE hProcess, uintptr_t baseAddress);
    float GetSafeZoneRadius(HANDLE hProcess, uintptr_t baseAddress);
    bool IsInStorm(HANDLE hProcess, uintptr_t localPawn);

    // Collect nearby loot
    std::vector<LootItem> GetNearbyLoot(HANDLE hProcess, uintptr_t baseAddress, Vector3 playerPos, float radius);
    std::vector<ChestData> GetNearbyChests(HANDLE hProcess, uintptr_t baseAddress, Vector3 playerPos, float radius);

    extern FarmState CurrentState;
    extern Vector3 TargetPosition;
    extern DWORD StateTimer;
    extern bool bAutoFarmRunning;
}

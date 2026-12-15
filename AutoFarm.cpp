#include "AutoFarm.h"
#include "Config.h"
#include "Offsets.h"
#include "Driver.h"
#include "Renderer.h"
#include <cmath>
#include <algorithm>

namespace AutoFarm {
    FarmState CurrentState = FarmState::Idle;
    Vector3 TargetPosition;
    DWORD StateTimer = 0;
    bool bAutoFarmRunning = false;

    // Movement input flags
    constexpr uintptr_t ControlRotation = 0x344;
    constexpr uintptr_t InputComponent = 0x1D8;
    constexpr uintptr_t MoveForward = 0x320;
    constexpr uintptr_t MoveRight = 0x324;
    constexpr uintptr_t bWantsToSprint = 0x1D98;
    constexpr uintptr_t bPressedJump = 0x258;

    void Init() {
        CurrentState = FarmState::Idle;
        TargetPosition = Vector3();
        StateTimer = 0;
        bAutoFarmRunning = false;
    }

    Vector3 GetSafeZoneCenter(HANDLE hProcess, uintptr_t baseAddress) {
        uintptr_t gameState = Driver::Read<uintptr_t>(hProcess, baseAddress + Offsets::GameState);
        if (!gameState) return Vector3();

        // Safe zone center (next circle)
        Vector3 safeZoneCenter;
        safeZoneCenter.x = Driver::Read<float>(hProcess, gameState + 0x1C50);
        safeZoneCenter.y = Driver::Read<float>(hProcess, gameState + 0x1C54);
        safeZoneCenter.z = Driver::Read<float>(hProcess, gameState + 0x1C58);

        return safeZoneCenter;
    }

    float GetSafeZoneRadius(HANDLE hProcess, uintptr_t baseAddress) {
        uintptr_t gameState = Driver::Read<uintptr_t>(hProcess, baseAddress + Offsets::GameState);
        if (!gameState) return 0.0f;

        return Driver::Read<float>(hProcess, gameState + 0x1C60);
    }

    bool IsInStorm(HANDLE hProcess, uintptr_t localPawn) {
        unsigned char bInStorm = Driver::Read<unsigned char>(hProcess, localPawn + 0x220);
        return bInStorm != 0;
    }

    void MoveToPosition(HANDLE hProcess, uintptr_t localPawn, uintptr_t localController, Vector3 target) {
        if (!localPawn || !localController) return;

        Vector3 myPos = Driver::Read<Vector3>(hProcess, localPawn + Offsets::RootComponent + Offsets::RelativeLocation);
        Vector3 direction = target - myPos;
        float distance = direction.Length();
        if (distance < 1.0f) return;

        // Calculate angles to target
        float yaw = atan2f(direction.y, direction.x) * 180.0f / 3.14159265f;
        float pitch = -asinf(direction.z / distance) * 180.0f / 3.14159265f;

        // Set control rotation
        FRotator rot;
        rot.Pitch = pitch;
        rot.Yaw = yaw;
        rot.Roll = 0.0f;
        Driver::Write<FRotator>(hProcess, localController + ControlRotation, rot);

        // Move forward
        float moveForward = 1.0f;
        Driver::Write<float>(hProcess, localPawn + MoveForward, moveForward);

        // Sprint
        unsigned char sprint = 1;
        Driver::Write<unsigned char>(hProcess, localPawn + bWantsToSprint, sprint);
    }

    void AimAtPosition(HANDLE hProcess, uintptr_t localController, Vector3 target) {
        if (!localController) return;

        uintptr_t localPawn = Driver::Read<uintptr_t>(hProcess, localController + Offsets::AcknowledgedPawn);
        if (!localPawn) return;

        Vector3 myPos = Driver::Read<Vector3>(hProcess, localPawn + Offsets::RootComponent + Offsets::RelativeLocation);
        Vector3 direction = target - myPos;
        float distance = direction.Length();

        float yaw = atan2f(direction.y, direction.x) * 180.0f / 3.14159265f;
        float pitch = -asinf(direction.z / distance) * 180.0f / 3.14159265f;

        FRotator rot;
        rot.Pitch = pitch;
        rot.Yaw = yaw;
        rot.Roll = 0.0f;
        Driver::Write<FRotator>(hProcess, localController + ControlRotation, rot);
    }

    void PickaxeSwing(HANDLE hProcess, uintptr_t localController) {
        if (!localController) return;

        // Simulate left mouse click for pickaxe swing
        INPUT input[2];
        ZeroMemory(input, sizeof(input));

        input[0].type = INPUT_MOUSE;
        input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        input[1].type = INPUT_MOUSE;
        input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;

        SendInput(2, input, sizeof(INPUT));
    }

    std::vector<LootItem> GetNearbyLoot(HANDLE hProcess, uintptr_t baseAddress, Vector3 playerPos, float radius) {
        std::vector<LootItem> loot;

        uintptr_t world = Driver::Read<uintptr_t>(hProcess, baseAddress + Offsets::UWORLD);
        if (!world) return loot;

        uintptr_t level = Driver::Read<uintptr_t>(hProcess, world + 0x160);
        if (!level) return loot;

        uintptr_t actorList = Driver::Read<uintptr_t>(hProcess, level + 0x98);
        int actorCount = Driver::Read<int>(hProcess, level + 0xA0);

        for (int i = 0; i < actorCount; i++) {
            uintptr_t actor = Driver::Read<uintptr_t>(hProcess, actorList + i * sizeof(uintptr_t));
            if (!actor) continue;

            Vector3 pos = Driver::Read<Vector3>(hProcess, actor + Offsets::RootComponent + Offsets::RelativeLocation);
            float dist = Renderer::GetDistance(playerPos, pos);

            if (dist > radius) continue;

            // Check if it's a pickup (FortPickupActor)
            // Class name check would go here, simplified for now
            LootItem item;
            item.Position = pos;
            item.Distance = dist;
            item.Actor = actor;
            item.Rarity = 0;
            loot.push_back(item);
        }

        return loot;
    }

    std::vector<ChestData> GetNearbyChests(HANDLE hProcess, uintptr_t baseAddress, Vector3 playerPos, float radius) {
        std::vector<ChestData> chests;
        // Similar to loot but filtering for chest actors
        return chests;
    }

    void DropFromBus(HANDLE hProcess, uintptr_t localPawn, uintptr_t localController) {
        if (!localPawn || !localController) return;

        // Press F to drop from battle bus
        INPUT input;
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = 0x46; // F key
        input.ki.dwFlags = 0;
        input.ki.time = 0;
        input.ki.dwExtraInfo = 0;
        SendInput(1, &input, sizeof(INPUT));

        input.ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, &input, sizeof(INPUT));
    }

    void FarmMaterials(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController) {
        if (!localPawn || !localController) return;

        // Find nearest harvestable object (tree, rock, car)
        // Look for nearby actors that can be harvested
        // Aim at them and swing pickaxe

        // Simplified: just swing in a circle
        static float sweepAngle = 0.0f;
        sweepAngle += 45.0f;
        if (sweepAngle >= 360.0f) sweepAngle = 0.0f;

        Vector3 myPos = Driver::Read<Vector3>(hProcess, localPawn + Offsets::RootComponent + Offsets::RelativeLocation);
        Vector3 target = myPos;
        target.x += cosf(sweepAngle * 3.14159265f / 180.0f) * 200.0f;
        target.y += sinf(sweepAngle * 3.14159265f / 180.0f) * 200.0f;

        AimAtPosition(hProcess, localController, target);

        static DWORD lastSwing = 0;
        DWORD now = GetTickCount();
        if (now - lastSwing > 400) {
            PickaxeSwing(hProcess, localController);
            lastSwing = now;
        }
    }

    void FindAndLootItems(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController) {
        if (!localPawn || !localController) return;

        Vector3 myPos = Driver::Read<Vector3>(hProcess, localPawn + Offsets::RootComponent + Offsets::RelativeLocation);
        auto loot = GetNearbyLoot(hProcess, baseAddress, myPos, 2000.0f);

        if (loot.empty()) {
            CurrentState = FarmState::FarmingMaterials;
            return;
        }

        // Find closest valuable item
        std::sort(loot.begin(), loot.end(), [](const LootItem& a, const LootItem& b) {
            return a.Distance < b.Distance;
        });

        // Move to closest item
        MoveToPosition(hProcess, localPawn, localController, loot[0].Position);

        // Pick up when close enough
        if (loot[0].Distance < 100.0f) {
            INPUT input;
            input.type = INPUT_KEYBOARD;
            input.ki.wVk = 0x45; // E key
            input.ki.dwFlags = 0;
            input.ki.time = 0;
            input.ki.dwExtraInfo = 0;
            SendInput(1, &input, sizeof(INPUT));
            input.ki.dwFlags = KEYEVENTF_KEYUP;
            SendInput(1, &input, sizeof(INPUT));
        }
    }

    void MoveToSafeZone(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController) {
        Vector3 safeZoneCenter = GetSafeZoneCenter(hProcess, baseAddress);
        if (safeZoneCenter.x == 0 && safeZoneCenter.y == 0) return;

        MoveToPosition(hProcess, localPawn, localController, safeZoneCenter);
    }

    void AvoidStorm(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController) {
        MoveToSafeZone(hProcess, baseAddress, localPawn, localController);
    }

    void LootChests(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController) {
        Vector3 myPos = Driver::Read<Vector3>(hProcess, localPawn + Offsets::RootComponent + Offsets::RelativeLocation);
        auto chests = GetNearbyChests(hProcess, baseAddress, myPos, 1000.0f);

        if (chests.empty()) {
            CurrentState = FarmState::Looting;
            return;
        }

        std::sort(chests.begin(), chests.end(), [](const ChestData& a, const ChestData& b) {
            return a.Distance < b.Distance;
        });

        if (chests[0].Distance < 200.0f && !chests[0].bOpened) {
            // Aim at chest
            AimAtPosition(hProcess, localController, chests[0].Position);

            // Open chest
            static DWORD lastOpen = 0;
            DWORD now = GetTickCount();
            if (now - lastOpen > 500) {
                INPUT input;
                input.type = INPUT_KEYBOARD;
                input.ki.wVk = 0x45; // E key
                input.ki.dwFlags = 0;
                input.ki.time = 0;
                input.ki.dwExtraInfo = 0;
                SendInput(1, &input, sizeof(INPUT));
                input.ki.dwFlags = KEYEVENTF_KEYUP;
                SendInput(1, &input, sizeof(INPUT));
                lastOpen = now;
            }
        } else {
            MoveToPosition(hProcess, localPawn, localController, chests[0].Position);
        }
    }

    void UpdateState(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController) {
        // Priority: Storm avoidance > God Mode > Chests > Loot > Farm materials
        if (IsInStorm(hProcess, localPawn)) {
            CurrentState = FarmState::AvoidingStorm;
            return;
        }

        // Check for chests nearby
        Vector3 myPos = Driver::Read<Vector3>(hProcess, localPawn + Offsets::RootComponent + Offsets::RelativeLocation);
        auto chests = GetNearbyChests(hProcess, baseAddress, myPos, 500.0f);
        if (!chests.empty() && Config::AutoFarm::AutoChests) {
            CurrentState = FarmState::ChestLooting;
            return;
        }

        // Check for loot
        auto loot = GetNearbyLoot(hProcess, baseAddress, myPos, 1000.0f);
        if (!loot.empty() && Config::AutoFarm::AutoLoot) {
            CurrentState = FarmState::Looting;
            return;
        }

        // Default: farm materials
        if (Config::AutoFarm::AutoFarmMaterials) {
            CurrentState = FarmState::FarmingMaterials;
            return;
        }

        // Move to safe zone
        if (Config::AutoFarm::MoveToSafeZone) {
            CurrentState = FarmState::MovingToSafeZone;
            return;
        }

        CurrentState = FarmState::Idle;
    }

    void Run(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn, uintptr_t localController) {
        if (!Config::AutoFarm::Enabled) {
            CurrentState = FarmState::Idle;
            bAutoFarmRunning = false;
            return;
        }

        bAutoFarmRunning = true;

        // Update state machine
        UpdateState(hProcess, baseAddress, localPawn, localController);

        // Execute current state
        switch (CurrentState) {
            case FarmState::DroppingFromBus:
                DropFromBus(hProcess, localPawn, localController);
                break;
            case FarmState::Looting:
                FindAndLootItems(hProcess, baseAddress, localPawn, localController);
                break;
            case FarmState::FarmingMaterials:
                FarmMaterials(hProcess, baseAddress, localPawn, localController);
                break;
            case FarmState::MovingToSafeZone:
                MoveToSafeZone(hProcess, baseAddress, localPawn, localController);
                break;
            case FarmState::AvoidingStorm:
                AvoidStorm(hProcess, baseAddress, localPawn, localController);
                break;
            case FarmState::ChestLooting:
                LootChests(hProcess, baseAddress, localPawn, localController);
                break;
            case FarmState::Fighting:
                // Combat handled by aimbot/triggerbot
                break;
            case FarmState::Idle:
                break;
        }
    }
}

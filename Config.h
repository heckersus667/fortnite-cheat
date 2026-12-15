#pragma once
#include <windows.h>
#include <string>

namespace Config {
    // Aimbot Settings
    namespace Aimbot {
        inline bool Enabled = true;
        inline float FOV = 90.0f;
        inline float Smoothing = 5.0f;
        inline int TargetBone = 0; // 0 = head, 1 = neck, 2 = chest
        inline bool VisibilityCheck = true;
        inline bool TeamCheck = true;
        inline bool AimKey = true;
        inline int AimKeyValue = VK_RBUTTON; // Right mouse button
        inline bool AutoShoot = false;
    }

    // ESP Settings
    namespace ESP {
        inline bool Enabled = true;
        inline bool BoxESP = true;
        inline bool Skeleton = true;
        inline bool HealthBar = true;
        inline bool NameDistance = true;
        inline bool WeaponInfo = true;
        inline bool Snaplines = false;
        inline bool ChestESP = true;
        inline bool LootESP = true;
        inline bool VehicleESP = false;
    }

    // Triggerbot Settings
    namespace Triggerbot {
        inline bool Enabled = false;
        inline int Delay = 50; // ms
        inline bool HoldKey = true;
        inline int HoldKeyValue = VK_LSHIFT;
    }

    // No Recoil/Spread
    namespace NoRecoil {
        inline bool Enabled = true;
        inline float RecoilReduction = 0.9f; // 0.9 = 90% reduction
    }

    namespace NoSpread {
        inline bool Enabled = true;
        inline float SpreadReduction = 0.9f;
    }

    // FOV Changer
    namespace FOVChanger {
        inline bool Enabled = false;
        inline float FOVValue = 100.0f;
    }

    // God Mode
    namespace GodMode {
        inline bool Enabled = false;
        inline bool StormProtection = true;
        inline float HealthOverride = 100.0f;
        inline bool InfiniteMaterials = false;
    }

    // Auto Farm
    namespace AutoFarm {
        inline bool Enabled = false;
        inline bool AutoLand = true;
        inline bool AutoLoot = true;
        inline bool AutoFarmMaterials = true;
        inline bool MoveToSafeZone = true;
        inline bool AutoChests = true;
        inline float FarmRadius = 500.0f;
        inline int MinMaterials = 500;
    }

    // GUI Settings
    namespace GUI {
        inline bool ShowMenu = true;
        inline int MenuKey = VK_HOME;
        inline float MenuX = 100.0f;
        inline float MenuY = 100.0f;
    }
}

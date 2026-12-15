#include "GodMode.h"
#include "Config.h"
#include "Offsets.h"
#include "Driver.h"

namespace GodMode {
    bool bGodModeActive = false;
    float OriginalStormDamage = 0.0f;
    uintptr_t StormDamageAddress = 0;

    // Storm-related offsets
    constexpr uintptr_t StormDamagePerTick = 0x218;
    constexpr uintptr_t CurrentStormDamage = 0x21C;
    constexpr uintptr_t bIsInStorm = 0x220;
    constexpr uintptr_t SafeZonePhase = 0x1C48;

    // Player state offsets
    constexpr uintptr_t bGodMode = 0x790;
    constexpr uintptr_t bInvulnerable = 0x794;

    void Init() {
        bGodModeActive = false;
        OriginalStormDamage = 0.0f;
        StormDamageAddress = 0;
    }

    void Run(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn) {
        if (!Config::GodMode::Enabled) return;
        if (!localPawn) return;

        // God Mode - set invulnerability flags
        unsigned char godFlag = 1;
        uintptr_t playerState = Driver::Read<uintptr_t>(hProcess, localPawn + Offsets::PlayerState);
        if (playerState) {
            Driver::Write<unsigned char>(hProcess, playerState + bGodMode, godFlag);
            Driver::Write<unsigned char>(hProcess, playerState + bInvulnerable, godFlag);
        }

        // Health override
        if (Config::GodMode::HealthOverride > 0) {
            Driver::Write<float>(hProcess, localPawn + Offsets::Health, Config::GodMode::HealthOverride);
            Driver::Write<float>(hProcess, localPawn + Offsets::MaxHealth, Config::GodMode::HealthOverride);
        }

        // Storm protection
        if (Config::GodMode::StormProtection) {
            // Zero out storm damage
            uintptr_t gameState = Driver::Read<uintptr_t>(hProcess, baseAddress + Offsets::GameState);
            if (gameState) {
                Driver::Write<float>(hProcess, gameState + StormDamagePerTick, 0.0f);
                Driver::Write<float>(hProcess, gameState + CurrentStormDamage, 0.0f);
            }

            // Set storm flag to false
            unsigned char inStorm = 0;
            Driver::Write<unsigned char>(hProcess, localPawn + bIsInStorm, inStorm);
        }

        // Infinite materials
        if (Config::GodMode::InfiniteMaterials) {
            // Material resource offsets (wood, brick, metal)
            constexpr uintptr_t WoodResource = 0xD30;
            constexpr uintptr_t BrickResource = 0xD34;
            constexpr uintptr_t MetalResource = 0xD38;

            int maxMaterials = 999;
            uintptr_t playerState = Driver::Read<uintptr_t>(hProcess, localPawn + Offsets::PlayerState);
            if (playerState) {
                Driver::Write<int>(hProcess, playerState + WoodResource, maxMaterials);
                Driver::Write<int>(hProcess, playerState + BrickResource, maxMaterials);
                Driver::Write<int>(hProcess, playerState + MetalResource, maxMaterials);
            }
        }

        bGodModeActive = true;
    }
}

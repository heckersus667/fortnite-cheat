#include "Triggerbot.h"
#include "Config.h"
#include "Offsets.h"
#include "Driver.h"
#include <windows.h>

namespace Triggerbot {
    DWORD LastShotTime = 0;

    void Init() {
        LastShotTime = 0;
    }

    bool IsEnemyInCrosshair(HANDLE hProcess, uintptr_t localPawn) {
        if (!localPawn) return false;

        // Check if there's a targeted actor
        uintptr_t playerController = Driver::Read<uintptr_t>(hProcess, localPawn + 0x30);
        if (!playerController) return false;

        // Read the current target actor (Fortnite stores this in the PC)
        uintptr_t targetActor = Driver::Read<uintptr_t>(hProcess, playerController + 0x1220);
        if (!targetActor) return false;

        // Check if target is valid enemy
        int targetTeam = Driver::Read<int>(hProcess, targetActor + Offsets::PlayerState + Offsets::TeamIndex);
        int myTeam = Driver::Read<int>(hProcess, localPawn + Offsets::PlayerState + Offsets::TeamIndex);

        if (Config::Aimbot::TeamCheck && targetTeam == myTeam) return false;

        float targetHealth = Driver::Read<float>(hProcess, targetActor + Offsets::Health);
        return targetHealth > 0.0f;
    }

    void Shoot() {
        // Simulate mouse click for shooting
        INPUT input[2];
        ZeroMemory(input, sizeof(input));

        // Mouse down
        input[0].type = INPUT_MOUSE;
        input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;

        // Mouse up
        input[1].type = INPUT_MOUSE;
        input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;

        SendInput(2, input, sizeof(INPUT));
    }

    void Run(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn) {
        if (!Config::Triggerbot::Enabled) return;
        if (!localPawn) return;

        // Check hold key
        if (Config::Triggerbot::HoldKey) {
            if (!(GetAsyncKeyState(Config::Triggerbot::HoldKeyValue) & 0x8000)) return;
        }

        DWORD currentTime = GetTickCount();
        if (currentTime - LastShotTime < (DWORD)Config::Triggerbot::Delay) return;

        if (IsEnemyInCrosshair(hProcess, localPawn)) {
            Shoot();
            LastShotTime = currentTime;
        }
    }
}

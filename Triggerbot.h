#pragma once
#include <windows.h>

namespace Triggerbot {
    void Init();
    void Run(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn);
    
    // Crosshair target check
    bool IsEnemyInCrosshair(HANDLE hProcess, uintptr_t localPawn);
    
    // Shoot
    void Shoot();
    
    extern DWORD LastShotTime;
}

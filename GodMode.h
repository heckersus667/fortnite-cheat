#pragma once
#include <windows.h>

namespace GodMode {
    void Init();
    void Run(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn);

    extern bool bGodModeActive;
    extern float OriginalStormDamage;
    extern uintptr_t StormDamageAddress;
}

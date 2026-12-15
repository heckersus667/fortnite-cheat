#pragma once
#include <windows.h>

namespace NoRecoil {
    void Init();
    void Run(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn);

    extern float CachedRecoilX;
    extern float CachedRecoilY;
    extern float CachedSpreadX;
    extern float CachedSpreadY;
}

#include "NoRecoil.h"
#include "Config.h"
#include "Offsets.h"
#include "Driver.h"

namespace NoRecoil {
    float CachedRecoilX = 0.0f;
    float CachedRecoilY = 0.0f;
    float CachedSpreadX = 0.0f;
    float CachedSpreadY = 0.0f;

    // Weapon recoil/spread offsets
    constexpr uintptr_t CurrentSpread = 0x1B28;
    constexpr uintptr_t RecoilX = 0x1B30;
    constexpr uintptr_t RecoilY = 0x1B34;
    constexpr uintptr_t SpreadX = 0x1B2C;
    constexpr uintptr_t SpreadY = 0x1B38;
    constexpr uintptr_t RecoilVert = 0x1B40;

    void Init() {
        CachedRecoilX = 0.0f;
        CachedRecoilY = 0.0f;
        CachedSpreadX = 0.0f;
        CachedSpreadY = 0.0f;
    }

    void Run(HANDLE hProcess, uintptr_t baseAddress, uintptr_t localPawn) {
        if (!localPawn) return;

        uintptr_t currentWeapon = Driver::Read<uintptr_t>(hProcess, localPawn + Offsets::CurrentWeapon);
        if (!currentWeapon) return;

        // No Recoil
        if (Config::NoRecoil::Enabled) {
            float targetRecoil = CachedRecoilX * (1.0f - Config::NoRecoil::RecoilReduction);

            uintptr_t weaponData = Driver::Read<uintptr_t>(hProcess, currentWeapon + Offsets::WeaponData);
            if (weaponData) {
                Driver::Write<float>(hProcess, weaponData + RecoilX, targetRecoil);
                Driver::Write<float>(hProcess, weaponData + RecoilY, targetRecoil);
                Driver::Write<float>(hProcess, weaponData + RecoilVert, targetRecoil * 0.5f);
            }
        }

        // No Spread
        if (Config::NoSpread::Enabled) {
            float targetSpread = CachedSpreadX * (1.0f - Config::NoSpread::SpreadReduction);

            uintptr_t weaponData = Driver::Read<uintptr_t>(hProcess, currentWeapon + Offsets::WeaponData);
            if (weaponData) {
                Driver::Write<float>(hProcess, weaponData + CurrentSpread, targetSpread);
                Driver::Write<float>(hProcess, weaponData + SpreadX, targetSpread);
                Driver::Write<float>(hProcess, weaponData + SpreadY, targetSpread);
            }
        }
    }
}

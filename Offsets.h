#pragma once
#include <cstdint>

// Fortnite Build 44.00-CL-61384392 Offsets
// Source: https://pastehub.org/fortnite

namespace Offsets {
    // Core Offsets
    constexpr uintptr_t UWORLD = 0x1bdd0240;
    constexpr uintptr_t gEngine = 0x1bdd1cc8;
    constexpr uintptr_t GameViewport = 0xb70;
    constexpr uintptr_t GameInstance = 0x248;
    constexpr uintptr_t GameState = 0x1d0;
    
    // Component Offsets
    constexpr uintptr_t RootComponent = 0x1b0;
    constexpr uintptr_t ComponentToWorld = 0x1e0;
    constexpr uintptr_t BoneArray = 0x660;
    constexpr uintptr_t BoneArray_cache = 0x670;
    constexpr uintptr_t PlayerArray = 0x290;
    
    // Location/Rotation
    constexpr uintptr_t RelativeLocation = 0x138;
    constexpr uintptr_t LocationPointer = 0x180;
    constexpr uintptr_t RotationPointer = 0x190;
    
    // Timing
    constexpr uintptr_t Seconds = 0x1a0;
    constexpr uintptr_t FOV = 0x37c;
    constexpr uintptr_t ServerWorldTime = 0x2b0;
    
    // Player/Actor Offsets
    constexpr uintptr_t PlayerState = 0x2a8;
    constexpr uintptr_t PlayerController = 0x30;
    constexpr uintptr_t AcknowledgedPawn = 0x2a8;
    constexpr uintptr_t Mesh = 0x280;
    constexpr uintptr_t Health = 0x79c;
    constexpr uintptr_t MaxHealth = 0x798;
    constexpr uintptr_t TeamIndex = 0x1081;
    constexpr uintptr_t WeaponData = 0x3f0;
    constexpr uintptr_t CurrentWeapon = 0x878;
    constexpr uintptr_t AmmoCount = 0xd98;
    constexpr uintptr_t bIsReloading = 0x331;
    
    // Name/Display
    constexpr uintptr_t PlayerName = 0x308;
    constexpr uintptr_t DisplayName = 0xa50;
}

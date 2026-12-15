#pragma once
#include "Structures.h"
#include "Renderer.h"
#include <vector>
#include <string>

namespace Aimbot {
    struct PlayerData {
        uintptr_t Actor;
        uintptr_t Pawn;
        uintptr_t Controller;
        uintptr_t Mesh;
        uintptr_t RootComponent;
        Vector3 Position;
        Vector3 HeadPosition;
        float Health;
        float MaxHealth;
        float Distance;
        int TeamIndex;
        bool bIsDying;
        bool bIsDBNO;
        std::string Name;
        bool IsVisible;
    };

    void Init();
    void Run(HANDLE hProcess, uintptr_t baseAddress);
    
    // Bone world position
    Vector3 GetBonePosition(HANDLE hProcess, uintptr_t mesh, int boneIndex);
    
    // Visibility check
    bool IsVisible(HANDLE hProcess, uintptr_t playerController, uintptr_t targetPawn);
    
    // Smooth aim
    void SmoothAimToTarget(Vector2 target, Vector2 current, float smoothing, int screenWidth, int screenHeight);
    
    // Get best target
    int GetBestTarget(const std::vector<PlayerData>& players, Vector2 crosshair);
    
    extern std::vector<PlayerData> CachedPlayers;
    extern bool bIsAiming;
    extern int CurrentTarget;
}

#include "Aimbot.h"
#include "Driver.h"
#include "Config.h"
#include "Offsets.h"
#include <cmath>
#include <algorithm>

namespace Aimbot {
    std::vector<PlayerData> CachedPlayers;
    bool bIsAiming = false;
    int CurrentTarget = -1;

    Vector3 GetBonePosition(HANDLE hProcess, uintptr_t mesh, int boneIndex) {
        if (!mesh) return Vector3();

        uintptr_t boneArray = Driver::Read<uintptr_t>(hProcess, mesh + Offsets::BoneArray);
        if (!boneArray) {
            boneArray = Driver::Read<uintptr_t>(hProcess, mesh + Offsets::BoneArray_cache);
        }
        if (!boneArray) return Vector3();

        FTransform boneTransform = Driver::Read<FTransform>(hProcess, boneArray + boneIndex * sizeof(FTransform));
        FTransform componentToWorld = Driver::Read<FTransform>(hProcess, mesh + Offsets::ComponentToWorld);

        // Bone matrix calc
        FMatrix boneMatrix;
        float sx = boneTransform.Rotation.x, sy = boneTransform.Rotation.y, sz = boneTransform.Rotation.z, sw = boneTransform.Rotation.w;
        float cx = componentToWorld.Rotation.x, cy = componentToWorld.Rotation.y, cz = componentToWorld.Rotation.z, cw = componentToWorld.Rotation.w;

        // Quaternion multiply
        float qx = sw * cx + sx * cw + sy * cz - sz * cy;
        float qy = sw * cy - sx * cz + sy * cw + sz * cx;
        float qz = sw * cz + sx * cy - sy * cx + sz * cw;
        float qw = sw * cw - sx * cx - sy * cy - sz * cz;

        // Build rotation matrix from quaternion
        float xx = qx * qx, yy = qy * qy, zz = qz * qz;
        float xy = qx * qy, xz = qx * qz, yz = qy * qz;
        float wx = qw * qx, wy = qw * qy, wz = qw * qz;

        boneMatrix.M[0][0] = 1.f - 2.f * (yy + zz);
        boneMatrix.M[0][1] = 2.f * (xy + wz);
        boneMatrix.M[0][2] = 2.f * (xz - wy);
        boneMatrix.M[1][0] = 2.f * (xy - wz);
        boneMatrix.M[1][1] = 1.f - 2.f * (xx + zz);
        boneMatrix.M[1][2] = 2.f * (yz + wx);
        boneMatrix.M[2][0] = 2.f * (xz + wy);
        boneMatrix.M[2][1] = 2.f * (yz - wx);
        boneMatrix.M[2][2] = 1.f - 2.f * (xx + yy);

        Vector3 bonePos;
        bonePos.x = boneTransform.Translation.x * componentToWorld.Scale3D.x;
        bonePos.y = boneTransform.Translation.y * componentToWorld.Scale3D.y;
        bonePos.z = boneTransform.Translation.z * componentToWorld.Scale3D.z;

        Vector3 result;
        result.x = bonePos.x * boneMatrix.M[0][0] + bonePos.y * boneMatrix.M[0][1] + bonePos.z * boneMatrix.M[0][2] + componentToWorld.Translation.x;
        result.y = bonePos.x * boneMatrix.M[1][0] + bonePos.y * boneMatrix.M[1][1] + bonePos.z * boneMatrix.M[1][2] + componentToWorld.Translation.y;
        result.z = bonePos.x * boneMatrix.M[2][0] + bonePos.y * boneMatrix.M[2][1] + bonePos.z * boneMatrix.M[2][2] + componentToWorld.Translation.z;

        return result;
    }

    bool IsVisible(HANDLE hProcess, uintptr_t playerController, uintptr_t targetPawn) {
        if (!playerController || !targetPawn) return false;
        // LineTrace visibility check
        uintptr_t traceFunc = Driver::Read<uintptr_t>(hProcess, playerController + 0x618);
        if (!traceFunc) return false;
        
        float hitResult[4] = { 0 };
        // Simplified - in real implementation, would call LineTraceSingleByChannel
        // For external cheat, we use actor render opacity or cached visibility
        return true;
    }

    int GetBestTarget(const std::vector<PlayerData>& players, Vector2 crosshair) {
        float bestFOV = Config::Aimbot::FOV;
        int bestIndex = -1;

        for (int i = 0; i < players.size(); i++) {
            if (players[i].Health <= 0) continue;
            if (players[i].bIsDying || players[i].bIsDBNO) continue;
            if (Config::Aimbot::VisibilityCheck && !players[i].IsVisible) continue;

            Vector2 headScreen;
            // Would need camera to calculate this
            float fov = sqrtf(powf(0 - crosshair.x, 2) + powf(0 - crosshair.y, 2));

            if (fov < bestFOV) {
                bestFOV = fov;
                bestIndex = i;
            }
        }

        return bestIndex;
    }

    void SmoothAimToTarget(Vector2 target, Vector2 current, float smoothing, int screenWidth, int screenHeight) {
        float centerX = screenWidth / 2.0f;
        float centerY = screenHeight / 2.0f;

        float targetX = target.x - centerX;
        float targetY = target.y - centerY;

        float moveX = targetX / smoothing;
        float moveY = targetY / smoothing;

        // Clamp
        if (moveX > 150) moveX = 150;
        if (moveX < -150) moveX = -150;
        if (moveY > 150) moveY = 150;
        if (moveY < -150) moveY = -150;

        INPUT input;
        input.type = INPUT_MOUSE;
        input.mi.mouseData = 0;
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        input.mi.time = 0;
        input.mi.dwExtraInfo = 0;

        input.mi.dx = (LONG)moveX;
        input.mi.dy = (LONG)moveY;
        SendInput(1, &input, sizeof(INPUT));
    }

    void Init() {
        CachedPlayers.clear();
        CurrentTarget = -1;
        bIsAiming = false;
    }

    void Run(HANDLE hProcess, uintptr_t baseAddress) {
        if (!Config::Aimbot::Enabled) return;

        // Check aim key
        bIsAiming = GetAsyncKeyState(Config::Aimbot::AimKeyValue) & 0x8000;

        if (!bIsAiming) {
            CurrentTarget = -1;
            return;
        }

        if (CurrentTarget < 0 || CurrentTarget >= CachedPlayers.size()) {
            CurrentTarget = -1;
            return;
        }

        PlayerData& target = CachedPlayers[CurrentTarget];
        if (target.Health <= 0) {
            CurrentTarget = -1;
            return;
        }

        // Get target bone position (handled in overlay via WorldToScreen)
        // Smooth aim is called from the render loop
    }
}

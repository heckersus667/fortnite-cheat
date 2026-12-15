#pragma once
#include "Aimbot.h"
#include "Structures.h"
#include "Renderer.h"
#include <d3d11.h>
#include <string>

namespace ESP {
    void Init();
    void Render(ID3D11DeviceContext* pContext, const std::vector<Aimbot::PlayerData>& players,
                const Renderer::CameraInfo& camera, int screenWidth, int screenHeight);

    void DrawBox(Vector2 topScreen, Vector2 bottomScreen, Renderer::Color color, float thickness);
    void DrawSkeleton(ID3D11DeviceContext* pContext, uintptr_t mesh, HANDLE hProcess,
                      const Renderer::CameraInfo& camera, int screenWidth, int screenHeight);
    void DrawHealthBar(Vector2 topScreen, Vector2 bottomScreen, float health, float maxHealth);
    void DrawNameAndDistance(Vector2 pos, const std::string& name, float distance);
    void DrawWeaponInfo(Vector2 pos, const std::string& weaponName);
    void DrawSnapline(Vector2 target, int screenWidth, int screenHeight, Renderer::Color color);
    void DrawFOVCircle(int centerX, int centerY, float radius, Renderer::Color color);
    void DrawCrosshair(int centerX, int centerY, float size, Renderer::Color color);
}

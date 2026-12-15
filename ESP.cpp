#include "ESP.h"
#include "Overlay.h"
#include "Config.h"
#include "Offsets.h"
#include "Driver.h"
#include <cstdio>

namespace ESP {
    void Init() {}

    void DrawBox(Vector2 topScreen, Vector2 bottomScreen, Renderer::Color color, float thickness) {
        float height = abs(topScreen.y - bottomScreen.y);
        float width = height * 0.65f;
        float x = topScreen.x - width / 2;
        float y = topScreen.y;

        unsigned int col = ((unsigned int)(color.a * 255) << 24) |
                           ((unsigned int)(color.b * 255) << 16) |
                           ((unsigned int)(color.g * 255) << 8) |
                           ((unsigned int)(color.r * 255));

        // Corner box style
        float cornerW = width * 0.25f;
        float cornerH = height * 0.25f;

        // Top-left
        Overlay::DrawLine(x, y, x + cornerW, y, col, thickness);
        Overlay::DrawLine(x, y, x, y + cornerH, col, thickness);

        // Top-right
        Overlay::DrawLine(x + width, y, x + width - cornerW, y, col, thickness);
        Overlay::DrawLine(x + width, y, x + width, y + cornerH, col, thickness);

        // Bottom-left
        Overlay::DrawLine(x, y + height, x + cornerW, y + height, col, thickness);
        Overlay::DrawLine(x, y + height, x, y + height - cornerH, col, thickness);

        // Bottom-right
        Overlay::DrawLine(x + width, y + height, x + width - cornerW, y + height, col, thickness);
        Overlay::DrawLine(x + width, y + height, x + width, y + height - cornerH, col, thickness);
    }

    void DrawHealthBar(Vector2 topScreen, Vector2 bottomScreen, float health, float maxHealth) {
        float height = abs(topScreen.y - bottomScreen.y);
        float width = height * 0.65f;
        float x = topScreen.x - width / 2 - 6;
        float y = topScreen.y;
        float barHeight = height;

        float ratio = health / maxHealth;
        float fillHeight = barHeight * ratio;

        Renderer::Color barColor = Renderer::Color::FromHealth(health, maxHealth);
        unsigned int col = ((unsigned int)(barColor.a * 255) << 24) |
                           ((unsigned int)(barColor.b * 255) << 16) |
                           ((unsigned int)(barColor.g * 255) << 8) |
                           ((unsigned int)(barColor.r * 255));

        // Background
        Overlay::DrawRect(x - 1, y, 3, barHeight, 0xFF000000, 1.0f);

        // Fill
        Overlay::DrawRect(x, y + barHeight - fillHeight, 2, fillHeight, col, 1.0f);
    }

    void DrawNameAndDistance(Vector2 pos, const std::string& name, float distance) {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s [%.0fm]", name.c_str(), distance);
        Overlay::DrawText(pos.x, pos.y - 16, 0xFFFFFFFF, 12.0f, buffer);
    }

    void DrawWeaponInfo(Vector2 pos, const std::string& weaponName) {
        Overlay::DrawText(pos.x, pos.y, 0xFFFFFFAA, 11.0f, weaponName.c_str());
    }

    void DrawSnapline(Vector2 target, int screenWidth, int screenHeight, Renderer::Color color) {
        unsigned int col = ((unsigned int)(color.a * 255) << 24) |
                           ((unsigned int)(color.b * 255) << 16) |
                           ((unsigned int)(color.g * 255) << 8) |
                           ((unsigned int)(color.r * 255));

        Overlay::DrawLine(screenWidth / 2.0f, (float)screenHeight, target.x, target.y, col, 1.0f);
    }

    void DrawFOVCircle(int centerX, int centerY, float radius, Renderer::Color color) {
        unsigned int col = ((unsigned int)(color.a * 255) << 24) |
                           ((unsigned int)(color.b * 255) << 16) |
                           ((unsigned int)(color.g * 255) << 8) |
                           ((unsigned int)(color.r * 255));

        Overlay::DrawCircle((float)centerX, (float)centerY, radius, col, 64, 1.5f);
    }

    void DrawCrosshair(int centerX, int centerY, float size, Renderer::Color color) {
        unsigned int col = ((unsigned int)(color.a * 255) << 24) |
                           ((unsigned int)(color.b * 255) << 16) |
                           ((unsigned int)(color.g * 255) << 8) |
                           ((unsigned int)(color.r * 255));

        float s = size;
        Overlay::DrawLine(centerX - s, centerY, centerX - 2, centerY, col, 1.5f);
        Overlay::DrawLine(centerX + 2, centerY, centerX + s, centerY, col, 1.5f);
        Overlay::DrawLine(centerX, centerY - s, centerX, centerY - 2, col, 1.5f);
        Overlay::DrawLine(centerX, centerY + 2, centerX, centerY + s, col, 1.5f);
    }

    void DrawSkeleton(ID3D11DeviceContext* pContext, uintptr_t mesh, HANDLE hProcess,
                      const Renderer::CameraInfo& camera, int screenWidth, int screenHeight) {
        // Bone connections: bone1 -> bone2
        struct BoneConnection {
            int bone1;
            int bone2;
        };

        static BoneConnection connections[] = {
            { (int)EBoneIndex::Head, (int)EBoneIndex::Neck },
            { (int)EBoneIndex::Neck, (int)EBoneIndex::Chest },
            { (int)EBoneIndex::Chest, (int)EBoneIndex::Pelvis },
            { (int)EBoneIndex::Chest, (int)EBoneIndex::LeftShoulder },
            { (int)EBoneIndex::Chest, (int)EBoneIndex::RightShoulder },
            { (int)EBoneIndex::LeftShoulder, (int)EBoneIndex::LeftElbow },
            { (int)EBoneIndex::RightShoulder, (int)EBoneIndex::RightElbow },
            { (int)EBoneIndex::LeftElbow, (int)EBoneIndex::LeftHand },
            { (int)EBoneIndex::RightElbow, (int)EBoneIndex::RightHand },
            { (int)EBoneIndex::Pelvis, (int)EBoneIndex::LeftKnee },
            { (int)EBoneIndex::Pelvis, (int)EBoneIndex::RightKnee },
            { (int)EBoneIndex::LeftKnee, (int)EBoneIndex::LeftFoot },
            { (int)EBoneIndex::RightKnee, (int)EBoneIndex::RightFoot },
        };

        for (auto& conn : connections) {
            Vector3 bone1Pos = Aimbot::GetBonePosition(hProcess, mesh, conn.bone1);
            Vector3 bone2Pos = Aimbot::GetBonePosition(hProcess, mesh, conn.bone2);

            Vector2 bone1Screen, bone2Screen;
            if (!Renderer::WorldToScreen(bone1Pos, bone1Screen, camera, screenWidth, screenHeight)) continue;
            if (!Renderer::WorldToScreen(bone2Pos, bone2Screen, camera, screenWidth, screenHeight)) continue;

            Overlay::DrawLine(bone1Screen.x, bone1Screen.y, bone2Screen.x, bone2Screen.y, 0xFFFFFFFF, 1.2f);
        }
    }

    void Render(ID3D11DeviceContext* pContext, const std::vector<Aimbot::PlayerData>& players,
                const Renderer::CameraInfo& camera, int screenWidth, int screenHeight) {
        if (!Config::ESP::Enabled) return;

        for (const auto& player : players) {
            if (player.Health <= 0) continue;
            if (player.bIsDying || player.bIsDBNO) continue;

            Vector2 headScreen, feetScreen;
            Vector3 headPos = player.HeadPosition;
            Vector3 feetPos = player.Position;
            feetPos.z -= 70.0f; // Feet offset

            if (!Renderer::WorldToScreen(headPos, headScreen, camera, screenWidth, screenHeight)) continue;
            if (!Renderer::WorldToScreen(feetPos, feetScreen, camera, screenWidth, screenHeight)) continue;

            // Distance-based color fade
            float alpha = 1.0f;
            if (player.Distance > 300.0f) alpha = 1.0f - (player.Distance - 300.0f) / 200.0f;
            if (alpha < 0.2f) alpha = 0.2f;

            Renderer::Color color = player.IsVisible ? Renderer::Color::Red() : Renderer::Color::Yellow();

            if (Config::ESP::BoxESP) {
                DrawBox(headScreen, feetScreen, color, 1.5f);
            }

            if (Config::ESP::HealthBar) {
                DrawHealthBar(headScreen, feetScreen, player.Health, player.MaxHealth);
            }

            if (Config::ESP::Skeleton && player.Mesh) {
                DrawSkeleton(pContext, player.Mesh, nullptr, camera, screenWidth, screenHeight);
            }

            if (Config::ESP::NameDistance) {
                Vector2 namePos = { headScreen.x, headScreen.y };
                DrawNameAndDistance(namePos, player.Name, player.Distance);
            }

            if (Config::ESP::Snaplines) {
                DrawSnapline(feetScreen, screenWidth, screenHeight, color);
            }
        }

        // Aimbot FOV circle
        if (Config::Aimbot::Enabled) {
            DrawFOVCircle(screenWidth / 2, screenHeight / 2, Config::Aimbot::FOV, Renderer::Color(1.0f, 1.0f, 0.0f, 0.5f));
        }

        // Crosshair
        DrawCrosshair(screenWidth / 2, screenHeight / 2, 8.0f, Renderer::Color::White());
    }
}

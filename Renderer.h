#pragma once
#include "Structures.h"
#include <d3d11.h>
#include <DirectXMath.h>

namespace Renderer {
    // Camera data
    struct CameraInfo {
        Vector3 Location;
        FRotator Rotation;
        float FOV;
        FMatrix ProjectionMatrix;
    };

    // World to Screen
    bool WorldToScreen(const Vector3& world, Vector2& screen, const CameraInfo& camera, int screenWidth, int screenHeight);

    // Calculate distance in meters
    float GetDistance(const Vector3& from, const Vector3& to);

    // Color helper
    struct Color {
        float r, g, b, a;
        Color(float r, float g, float b, float a = 1.0f) : r(r), g(g), b(b), a(a) {}

        static Color Red() { return { 1.0f, 0.0f, 0.0f, 1.0f }; }
        static Color Green() { return { 0.0f, 1.0f, 0.0f, 1.0f }; }
        static Color Blue() { return { 0.0f, 0.5f, 1.0f, 1.0f }; }
        static Color Yellow() { return { 1.0f, 1.0f, 0.0f, 1.0f }; }
        static Color White() { return { 1.0f, 1.0f, 1.0f, 1.0f }; }
        static Color Cyan() { return { 0.0f, 1.0f, 1.0f, 1.0f }; }
        static Color Orange() { return { 1.0f, 0.5f, 0.0f, 1.0f }; }
        static Color Purple() { return { 0.5f, 0.0f, 1.0f, 1.0f }; }

        // Health-based color (green to red)
        static Color FromHealth(float health, float maxHealth) {
            float ratio = health / maxHealth;
            return { 1.0f - ratio, ratio, 0.0f, 1.0f };
        }

        // Rarity colors (Fortnite)
        static Color Gray() { return { 0.6f, 0.6f, 0.6f, 1.0f }; }
        static Color Rare() { return { 0.0f, 0.3f, 1.0f, 1.0f }; }
        static Color Epic() { return { 0.6f, 0.0f, 1.0f, 1.0f }; }
        static Color Legendary() { return { 1.0f, 0.6f, 0.0f, 1.0f }; }
    };
}

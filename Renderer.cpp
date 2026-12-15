#include "Renderer.h"
#include <cmath>

namespace Renderer {
    // Matrix multiplication
    FMatrix MultiplyMatrix(const FMatrix& a, const FMatrix& b) {
        FMatrix result;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                result.M[i][j] = a.M[i][0] * b.M[0][j] +
                                 a.M[i][1] * b.M[1][j] +
                                 a.M[i][2] * b.M[2][j] +
                                 a.M[i][3] * b.M[3][j];
            }
        }
        return result;
    }

    // Vector to matrix from rotation
    FMatrix RotationToMatrix(const FRotator& rotation) {
        float pitch = rotation.Pitch * 3.14159265f / 180.0f;
        float yaw = rotation.Yaw * 3.14159265f / 180.0f;
        float roll = rotation.Roll * 3.14159265f / 180.0f;

        float SP = sinf(pitch), CP = cosf(pitch);
        float SY = sinf(yaw),   CY = cosf(yaw);
        float SR = sinf(roll),  CR = cosf(roll);

        FMatrix matrix;
        matrix.M[0][0] = CP * CY;
        matrix.M[0][1] = CP * SY;
        matrix.M[0][2] = SP;
        matrix.M[0][3] = 0.0f;

        matrix.M[1][0] = SR * SP * CY - CR * SY;
        matrix.M[1][1] = SR * SP * SY + CR * CY;
        matrix.M[1][2] = -SR * CP;
        matrix.M[1][3] = 0.0f;

        matrix.M[2][0] = -(CR * SP * CY + SR * SY);
        matrix.M[2][1] = CY * SR - CR * SP * SY;
        matrix.M[2][2] = CR * CP;
        matrix.M[2][3] = 0.0f;

        matrix.M[3][0] = 0.0f;
        matrix.M[3][1] = 0.0f;
        matrix.M[3][2] = 0.0f;
        matrix.M[3][3] = 1.0f;

        return matrix;
    }

    bool WorldToScreen(const Vector3& world, Vector2& screen, const CameraInfo& camera, int screenWidth, int screenHeight) {
        // Build view-projection from camera
        FMatrix viewMatrix = RotationToMatrix(camera.Rotation);

        // Translation
        Vector3 vAxisX = { viewMatrix.M[0][0], viewMatrix.M[0][1], viewMatrix.M[0][2] };
        Vector3 vAxisY = { viewMatrix.M[1][0], viewMatrix.M[1][1], viewMatrix.M[1][2] };
        Vector3 vAxisZ = { viewMatrix.M[2][0], viewMatrix.M[2][1], viewMatrix.M[2][2] };

        Vector3 delta = world - camera.Location;

        float dX = delta.Dot(vAxisX);
        float dY = delta.Dot(vAxisY);
        float dZ = delta.Dot(vAxisZ);

        if (dZ < 0.1f) return false;

        float fov = camera.FOV > 0.0f ? camera.FOV : 80.0f;
        float screenCenterX = screenWidth / 2.0f;
        float screenCenterY = screenHeight / 2.0f;

        float maxFOV = fov * 1.0f;
        float scaleX = screenCenterX / tanf(maxFOV * 3.14159265f / 360.0f);
        float scaleY = screenCenterY / tanf(maxFOV * 3.14159265f / 360.0f);

        screen.x = screenCenterX + dX * scaleX / dZ;
        screen.y = screenCenterY - dY * scaleY / dZ;

        return screen.x >= 0 && screen.x <= screenWidth && screen.y >= 0 && screen.y <= screenHeight;
    }

    float GetDistance(const Vector3& from, const Vector3& to) {
        return from.Distance(to) * 0.01f; // Convert to meters
    }
}

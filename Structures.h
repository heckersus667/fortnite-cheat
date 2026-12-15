#pragma once
#include <cstdint>
#include <d3d11.h>
#include <DirectXMath.h>

struct Vector2 {
    float x, y;
    Vector2() : x(0), y(0) {}
    Vector2(float x, float y) : x(x), y(y) {}
    Vector2 operator+(const Vector2& v) const { return { x + v.x, y + v.y }; }
    Vector2 operator-(const Vector2& v) const { return { x - v.x, y - v.y }; }
    Vector2 operator*(float s) const { return { x * s, y * s }; }
    float Length() const { return sqrtf(x * x + y * y); }
};

struct Vector3 {
    float x, y, z;
    Vector3() : x(0), y(0), z(0) {}
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vector3 operator+(const Vector3& v) const { return { x + v.x, y + v.y, z + v.z }; }
    Vector3 operator-(const Vector3& v) const { return { x - v.x, y - v.y, z - v.z }; }
    Vector3 operator*(float s) const { return { x * s, y * s, z * s }; }
    Vector3 operator/(float s) const { return { x / s, y / s, z / s }; }
    float Length() const { return sqrtf(x * x + y * y + z * z); }
    float Distance(const Vector3& v) const { return (*this - v).Length(); }
    float Dot(const Vector3& v) const { return x * v.x + y * v.y + z * v.z; }
};

struct Vector4 {
    float x, y, z, w;
    Vector4() : x(0), y(0), z(0), w(0) {}
    Vector4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
};

struct FQuat {
    float x, y, z, w;
};

struct FRotator {
    float Pitch, Yaw, Roll;
};

struct FMatrix {
    float M[4][4];
};

struct FTransform {
    FQuat Rotation;
    Vector3 Translation;
    char Pad[4];
    Vector3 Scale3D;
};

struct FMinimalViewInfo {
    Vector3 Location;
    FRotator Rotation;
    float FOV;
};

struct FPlayerKey {
    DWORD64 Controller;
    DWORD64 Pawn;
};

// Bone indices for Fortnite
enum class EBoneIndex : int {
    Head = 109,
    Neck = 67,
    Chest = 37,
    Pelvis = 2,
    LeftShoulder = 9,
    RightShoulder = 38,
    LeftElbow = 10,
    RightElbow = 39,
    LeftHand = 11,
    RightHand = 40,
    LeftKnee = 77,
    RightKnee = 83,
    LeftFoot = 78,
    RightFoot = 84,
    LeftAnkle = 78,
    RightAnkle = 84,
};

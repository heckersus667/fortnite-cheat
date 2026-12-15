#pragma once
#include <windows.h>
#include <d3d11.h>
#include <string>

namespace Overlay {
    struct InitParams {
        HINSTANCE hInstance;
        int screenWidth;
        int screenHeight;
    };

    bool Init(InitParams params);
    void Shutdown();
    bool BeginFrame();
    void EndFrame();
    void RenderGUI();

    // Drawing primitives
    void DrawLine(float x1, float y1, float x2, float y2, unsigned int color, float thickness);
    void DrawRect(float x, float y, float w, float h, unsigned int color, float thickness);
    void DrawFilledRect(float x, float y, float w, float h, unsigned int color);
    void DrawText(float x, float y, unsigned int color, float fontSize, const char* fmt, ...);
    void DrawCircle(float cx, float cy, float radius, unsigned int color, int segments, float thickness);

    // Menu state
    extern bool bShowMenu;
    extern bool bRunning;
    extern int ScreenWidth;
    extern int ScreenHeight;

    // Font
    extern ID3D11ShaderResourceView* pFontTexture;
}

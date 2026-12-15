# Fortnite External Cheat

External overlay cheat for Fortnite Build 44.00 with ImGui GUI.

## Features

### Aimbot
- Target selection (Head/Neck/Chest)
- Adjustable FOV and smoothing
- Visibility check
- Team check
- Auto-shoot option

### ESP / Visuals
- 2D Corner Boxes
- Skeleton rendering
- Health bars (color-coded)
- Name + Distance display
- Weapon info
- Snaplines
- Chest ESP
- Loot ESP
- Aimbot FOV circle
- Crosshair

### Triggerbot
- Auto-fire when crosshair is on enemy
- Configurable delay
- Hold key activation

### No Recoil / No Spread
- Adjustable reduction percentage
- Works on current weapon

### FOV Changer
- Override field of view (60-150)

### God Mode
- Storm damage protection
- Health override
- Infinite materials (wood/brick/metal)

### Auto Farm
- Auto-drop from battle bus
- Auto-loot nearby items
- Auto-farm materials (trees/rocks)
- Move to safe zone
- Avoid storm
- Chest looting

## Build Instructions

### Prerequisites
1. Visual Studio 2019/2022 with C++ workload
2. CMake 3.16+
3. DirectX 11 SDK (comes with Visual Studio)
4. ImGui (download from https://github.com/ocornut/imgui)

### Setup

1. **Download ImGui:**
   ```bash
   cd vendor
   git clone https://github.com/ocornut/imgui.git
   ```

2. **Build with CMake:**
   ```bash
   mkdir build
   cd build
   cmake ..
   cmake --build . --config Release
   ```

3. **Or use Visual Studio:**
   - Open Visual Studio
   - File -> Open -> CMake
   - Select the CMakeLists.txt
   - Build -> Build All

### Running

1. Start Fortnite
2. Run the cheat as **Administrator**
3. Press **HOME** to toggle the menu
4. Press **END** to exit

### Controls
- **HOME** - Toggle GUI menu
- **END** - Exit cheat
- **Right Mouse Button** - Aimbot activation (configurable)

## File Structure

```
ids/
├── main.cpp           # Entry point, game loop
├── Overlay.cpp/h      # DX11 overlay + ImGui GUI
├── Renderer.cpp/h     # World-to-screen, math
├── Aimbot.cpp/h       # Aimbot logic
├── ESP.cpp/h          # ESP rendering
├── Triggerbot.cpp/h   # Triggerbot
├── NoRecoil.cpp/h     # No recoil/spread
├── GodMode.cpp/h      # God mode features
├── AutoFarm.cpp/h     # Auto farm bot
├── Config.h           # Settings structure
├── Driver.h           # Memory read/write
├── Offsets.h          # Game offsets
├── Structures.h       # Game structures
├── CMakeLists.txt     # Build config
└── README.md          # This file
```

## Offsets

Offsets are for **Fortnite Build 44.00-CL-61384392** (Dec 11, 2026 dump).

Key offsets:
- `UWORLD`: 0x1bdd0240
- `GameState`: 0x1d0
- `RootComponent`: 0x1b0
- `RelativeLocation`: 0x138
- `Mesh`: 0x280
- `BoneArray`: 0x660
- `Health`: 0x79c
- `TeamIndex`: 0x1081

See `Offsets.h` for complete list.

## Notes

- This is an **external** cheat (reads/writes memory, no DLL injection)
- Requires administrator privileges for memory access
- Overlay uses DX11 with transparency
- Designed for 1920x1080 resolution
- May need offset updates after game patches

## Disclaimer

This is for educational purposes only. Using cheats in online games violates terms of service and can result in bans. Use at your own risk.

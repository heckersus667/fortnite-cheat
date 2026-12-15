cmake_minimum_required(VERSION 3.16)
project(FortniteCheat VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ImGui sources (you need to download these)
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/vendor/imgui)

# Source files
set(SOURCES
    main.cpp
    Overlay.cpp
    Renderer.cpp
    Aimbot.cpp
    ESP.cpp
    Triggerbot.cpp
    NoRecoil.cpp
    GodMode.cpp
    AutoFarm.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)

# Header files
set(HEADERS
    Offsets.h
    Driver.h
    Config.h
    Structures.h
    Renderer.h
    Overlay.h
    Aimbot.h
    ESP.h
    Triggerbot.h
    NoRecoil.h
    GodMode.h
    AutoFarm.h
)

# Add executable
add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${HEADERS})

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

# Link libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    d3d11
    dxgi
    dwmapi
    psapi
)

# Windows subsystem
if(MSVC)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
        LINK_FLAGS "/ENTRY:mainCRTStartup"
    )
endif()

# Copy DLLs if needed
if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "Build complete!"
    )
endif()

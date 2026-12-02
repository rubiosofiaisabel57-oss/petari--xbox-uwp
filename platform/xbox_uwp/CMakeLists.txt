cmake_minimum_required(VERSION 3.21)
project(PetariXboxPlatform LANGUAGES CXX)

add_library(petari_xbox_platform STATIC
    src/D3D11Renderer.cpp
    src/DynamicResolution.cpp
    src/UwpStorage.cpp
)

target_include_directories(petari_xbox_platform PUBLIC include)
target_compile_features(petari_xbox_platform PUBLIC cxx_std_20)
target_compile_definitions(petari_xbox_platform PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(petari_xbox_platform PUBLIC d3d11 dxgi d3dcompiler windowsapp)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
    message(WARNING "This prototype is intended for the WindowsStore/UWP toolchain.")
endif()

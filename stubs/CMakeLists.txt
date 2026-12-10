# Builds the PC replacements for the 3DS camera, motion and microphone
# services as a small library, plus a self-test program.
#
#   cmake -S stubs -B build/stubs -G Ninja
#   cmake --build build/stubs
#   build/stubs/stub_smoke        (Windows: build\stubs\stub_smoke.exe)
cmake_minimum_required(VERSION 3.16)
project(face_raiders_pc_stubs C)

set(CMAKE_C_STANDARD 11)
find_package(SDL2 REQUIRED CONFIG)

add_library(frpc_hle STATIC
    src/hle_cam_sdl.c
    src/hle_hid_motion_sdl.c
    src/hle_mic_sdl.c)
target_include_directories(frpc_hle PUBLIC include)
target_link_libraries(frpc_hle PUBLIC SDL2::SDL2)
if(NOT WIN32)
    target_link_libraries(frpc_hle PUBLIC m)
endif()

add_executable(stub_smoke test/stub_smoke.c)
target_link_libraries(stub_smoke PRIVATE frpc_hle)
if(TARGET SDL2::SDL2main)
    target_link_libraries(stub_smoke PRIVATE SDL2::SDL2main)
endif()

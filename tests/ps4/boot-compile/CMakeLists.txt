cmake_minimum_required(VERSION 3.20)
project(ps4_boot_compile C CXX ASM)
include(${PS4_KIT}/ps4-kit.cmake)
set(root ${CMAKE_CURRENT_LIST_DIR}/../../..)
# Compile only: the real game target must use private generated headers and
# code. This asset-free check cannot establish guest ABI/link compatibility.
add_library(ps4_boot_compile OBJECT
    ${root}/runtime/ps4/boot_main.cpp
    ${root}/runtime/ps4/input_ps4.cpp
    ${root}/runtime/ps4/audio_ps4.cpp
    ${root}/runtime/ps4/log_ps4.cpp
    ${root}/runtime/ps4/crash_ps4.cpp
    ${root}/runtime/ps4/steam_unavailable.cpp
    ${root}/runtime/ps4/platform_ps4.cpp
    ${root}/runtime/ps4/guest_memory_ps4.cpp
    ${root}/runtime/gpu/memory_watch.cpp)
target_compile_features(ps4_boot_compile PRIVATE cxx_std_20)
target_compile_definitions(ps4_boot_compile PRIVATE MW3_TITLE=1 MW3_PS4_BOOT=1 MW2_DIAGNOSTICS=0)
target_include_directories(ps4_boot_compile PRIVATE
    ${root}/runtime ${root}/tests/ps4/fake ${PS4_KIT}/runtime)
# Cover rendering-specific boot limits without private game inputs or linking.
add_library(ps4_render_boot_compile OBJECT ${root}/runtime/ps4/boot_main.cpp)
target_compile_features(ps4_render_boot_compile PRIVATE cxx_std_20)
target_compile_definitions(ps4_render_boot_compile PRIVATE MW3_TITLE=1 MW3_PS4_BOOT=1 MW3_PS4_RENDER=1 MW2_DIAGNOSTICS=0)
target_include_directories(ps4_render_boot_compile PRIVATE ${root}/runtime ${PS4_KIT}/runtime)
add_subdirectory(${root}/third_party/ffmpeg-xenia ${CMAKE_CURRENT_BINARY_DIR}/ffmpeg-xenia)

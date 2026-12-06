cmake_minimum_required(VERSION 3.20)
project(vulkan_test C CXX ASM)
include(${PS4_KIT}/ps4-kit.cmake)
add_executable(vulkan_test main.cpp)
target_compile_features(vulkan_test PRIVATE cxx_std_20)
target_include_directories(vulkan_test PRIVATE ../../../runtime)
ps4_kit_app(vulkan_test)
ps4_kit_link_mesa(vulkan_test)
# Compile the runtime's platform loader too, without pulling in guest code.
# The probe uses local entry pointers so it can diagnose missing functions.
add_library(runtime_loader_check OBJECT ../../../runtime/gpu/vulkan/loader.cpp)
target_compile_features(runtime_loader_check PRIVATE cxx_std_20)
target_compile_definitions(runtime_loader_check PRIVATE MW3_PS4_BOOT=1 MW2_HAVE_VULKAN=1 MW2_VULKAN_DYNAMIC=1)
target_include_directories(runtime_loader_check PRIVATE ${PS4_KIT}/gpu ${PS4_MESA_SRC}/include)
foreach (fn getaddrinfo open close stat lstat mkdir rmdir unlink rename access getcwd chdir fchdir
        fstatat openat unlinkat fchmodat utimensat realpath readlink statvfs fstatvfs)
    target_link_options(vulkan_test PRIVATE "LINKER:--undefined=${fn}")
endforeach ()

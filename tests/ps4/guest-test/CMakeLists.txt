cmake_minimum_required(VERSION 3.20)
project(guest_test C CXX ASM)
include(${PS4_KIT}/ps4-kit.cmake)
set(root ${CMAKE_CURRENT_LIST_DIR}/../../..)
add_executable(guest_test main.cpp ${root}/runtime/ps4/guest_memory_ps4.cpp)
target_compile_features(guest_test PRIVATE cxx_std_20)
target_compile_definitions(guest_test PRIVATE MW3_TITLE=1)
# The stub log.h and the stand-in ppc_config.h come before runtime/.
target_include_directories(guest_test PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${root}/tests/ps4/fake ${root}/runtime)
ps4_kit_app(guest_test)
# With netfs off, a wrapped name this small test never calls has no C library
# member loaded behind it, and create-fself then finds no module for it.
foreach (fn getaddrinfo open close stat lstat mkdir rmdir unlink rename access getcwd chdir fchdir
        fstatat openat unlinkat fchmodat utimensat realpath readlink statvfs fstatvfs)
    target_link_options(guest_test PRIVATE "LINKER:--undefined=${fn}")
endforeach ()

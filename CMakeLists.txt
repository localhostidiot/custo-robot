cmake_minimum_required(VERSION 3.21)
project(CustomRoboStarlet LANGUAGES C CXX ASM)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR
   NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
    message(FATAL_ERROR "This port targets AArch64 Linux. Use the ARM64 cross toolchain on an x86-64 host.")
endif()

set(PORT_DEPS "${CMAKE_CURRENT_SOURCE_DIR}/.deps" CACHE PATH "Prepared host source dependencies")
set(GC_STARLET_DIR "${PORT_DEPS}/starlet" CACHE PATH "Pinned Starlet checkout")
if(NOT EXISTS "${PORT_DEPS}/gc-recomp/CMakeLists.txt" OR
   NOT EXISTS "${GC_STARLET_DIR}/third_party/zstd/lib/zstd.h")
    message(FATAL_ERROR "Run python3 tools/prepare.py before configuring the build.")
endif()

set(GC_BUILD_RECOMPILER OFF CACHE BOOL "Build the separate C translator" FORCE)
set(GC_BACKEND ON CACHE BOOL "Build the AArch64 runtime translator" FORCE)
set(GC_FRONTEND ON CACHE BOOL "Build the SDL2 and GLES frontend" FORCE)
set(GC_TESTS OFF CACHE BOOL "Build upstream test programs" FORCE)
set(GC_DSP_LLE OFF CACHE BOOL "Build the optional Dolphin DSP interpreter" FORCE)
set(STARLET_DSP_REPLAY OFF CACHE BOOL "Build the DSP replay tool" FORCE)
set(STARLET_GLES ON CACHE BOOL "Build the GLES renderer" FORCE)
set(STARLET_HOST ON CACHE BOOL "Build SDL2 audio and controls" FORCE)
set(STARLET_TESTS OFF CACHE BOOL "Build upstream Starlet tests" FORCE)
set(SPO_DIR "${PORT_DEPS}/unused-overlay" CACHE PATH "Optional upstream settings overlay" FORCE)

# The pinned sources also build with Clang, which already provides this intrinsic.
add_compile_options("$<$<COMPILE_LANG_AND_ID:CXX,GNU>:-include${CMAKE_CURRENT_SOURCE_DIR}/cmake/gcc-compat.hpp>")
add_subdirectory("${PORT_DEPS}/gc-recomp" "${CMAKE_CURRENT_BINARY_DIR}/gc-recomp" EXCLUDE_FROM_ALL)
target_include_directories(gcrt_frontend SYSTEM PRIVATE "${STARLET_GLES_INCLUDE_DIR}")

add_executable(custom-robo-starlet src/main.cpp src/startup_menu.cpp src/fps_overlay.cpp)
target_include_directories(custom-robo-starlet SYSTEM PRIVATE "${SDL2_INCLUDE_DIR}" "${STARLET_GLES_INCLUDE_DIR}")
target_compile_features(custom-robo-starlet PRIVATE cxx_std_17)
set_target_properties(custom-robo-starlet PROPERTIES ENABLE_EXPORTS ON)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(custom-robo-starlet PRIVATE -static-libstdc++)
endif()

include("${CMAKE_CURRENT_SOURCE_DIR}/station.cmake")
custom_robo_add_station(custom-robo-starlet)
install(TARGETS custom-robo-starlet RUNTIME DESTINATION bin)

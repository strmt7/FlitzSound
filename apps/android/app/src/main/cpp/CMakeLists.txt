# 3.22: the CMake bundled with the Android SDK on CI runners; this file
# uses no newer features (the root CMakeLists keeps its 3.24 floor).
cmake_minimum_required(VERSION 3.22)
project(flitzsound_android CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Shared codec core, compiled for Android, plus the JNI bridge.
add_library(flitzsound_core STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../core/src/codec.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../core/src/flitzsound_c.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../core/src/wav.cpp
)
target_include_directories(flitzsound_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../core/include
)

add_library(flitzsound_jni SHARED jni_bridge.cpp)
target_link_libraries(flitzsound_jni PRIVATE flitzsound_core)

# 16 KB page-size devices (Play requirement at targetSdk 35): align
# ELF LOAD segments to 16 KB regardless of NDK default. Verified on
# the produced .so by tools/check_16kb_alignment.py in CI; the flag
# alone is not the claim.
target_link_options(flitzsound_jni PRIVATE
    -Wl,-z,max-page-size=16384
    -Wl,-z,common-page-size=16384
)

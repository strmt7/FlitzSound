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
# Generated version header from the repo-root VERSION file (single
# source of truth, docs/VERSIONING.md), mirroring the root build so
# fs_version_string() never falls back to 0.0.0-dev on Android.
set(FLITZSOUND_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../)
file(READ "${FLITZSOUND_ROOT}/VERSION" PROJECT_VERSION)
string(STRIP "${PROJECT_VERSION}" PROJECT_VERSION)
string(REPLACE "." ";" _flitz_version_parts "${PROJECT_VERSION}")
list(GET _flitz_version_parts 0 PROJECT_VERSION_MAJOR)
list(GET _flitz_version_parts 1 PROJECT_VERSION_MINOR)
list(GET _flitz_version_parts 2 PROJECT_VERSION_PATCH)
configure_file(${FLITZSOUND_ROOT}/core/include/flitzsound/version.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/flitzsound/version.hpp @ONLY)
target_include_directories(flitzsound_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../../core/include
    ${CMAKE_CURRENT_BINARY_DIR}/generated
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

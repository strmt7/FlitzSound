cmake_minimum_required(VERSION 3.24)
project(flitzsound_android CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Shared codec core, compiled for Android. JNI bridge lands in milestone M4.
add_library(flitzsound_core STATIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../core/src/codec.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../core/src/flitzsound_c.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../core/src/wav.cpp
)
target_include_directories(flitzsound_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../core/include
)

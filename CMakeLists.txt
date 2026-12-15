cmake_minimum_required(VERSION 3.24)
project(FlitzSound VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(FLITZSOUND_BUILD_CLI "Build the flitzsound command-line tool" ON)
option(FLITZSOUND_BUILD_TESTS "Build the test suite" ON)
option(FLITZSOUND_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

# The codec core is dependency-free portable C++20: the same source builds
# for Windows 11 (MSVC), Android (NDK/Clang) and Linux (GCC/Clang). GPU
# acceleration is an optional encoder-side accelerator behind this core;
# decoding never depends on a GPU. See docs/GPU.md.
add_library(flitzsound_core
    core/src/codec.cpp
    core/src/wav.cpp
    core/src/flitzsound_c.cpp
)
target_include_directories(flitzsound_core PUBLIC core/include)

if(MSVC)
    target_compile_options(flitzsound_core PRIVATE /W4 /permissive- /EHsc)
    if(FLITZSOUND_WARNINGS_AS_ERRORS)
        target_compile_options(flitzsound_core PRIVATE /WX)
    endif()
else()
    target_compile_options(flitzsound_core PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
    if(FLITZSOUND_WARNINGS_AS_ERRORS)
        target_compile_options(flitzsound_core PRIVATE -Werror)
    endif()
endif()

if(FLITZSOUND_BUILD_CLI)
    add_executable(flitzsound cli/main.cpp)
    target_link_libraries(flitzsound PRIVATE flitzsound_core)
endif()

if(FLITZSOUND_BUILD_TESTS)
    enable_testing()
    add_executable(flitzsound_tests tests/test_codec.cpp)
    target_link_libraries(flitzsound_tests PRIVATE flitzsound_core)
    add_test(NAME flitzsound_tests COMMAND flitzsound_tests)
    add_executable(flitzsound_c_tests tests/test_c_api.c)
    target_link_libraries(flitzsound_c_tests PRIVATE flitzsound_core)
    add_test(NAME flitzsound_c_tests COMMAND flitzsound_c_tests)
    add_executable(flitzsound_fuzz_smoke tests/fuzz_decode.cpp)
    target_link_libraries(flitzsound_fuzz_smoke PRIVATE flitzsound_core)
    add_test(NAME flitzsound_fuzz_smoke COMMAND flitzsound_fuzz_smoke 2000)
endif()

option(FLITZSOUND_BUILD_SHARED "Build shared core library for P/Invoke" OFF)
if(FLITZSOUND_BUILD_SHARED)
    add_library(flitzsound_core_shared SHARED
        core/src/codec.cpp core/src/wav.cpp core/src/flitzsound_c.cpp)
    target_include_directories(flitzsound_core_shared PUBLIC core/include)
    set_target_properties(flitzsound_core_shared PROPERTIES
        OUTPUT_NAME flitzsound_core WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

option(FLITZSOUND_BUILD_GPU "Build Vulkan encoder-search backend" OFF)
if(FLITZSOUND_BUILD_GPU)
    find_package(Vulkan REQUIRED)
    add_library(flitzsound_gpu gpu/src/gpu_search.cpp gpu/src/gpu_encoder.cpp)
    target_include_directories(flitzsound_gpu PUBLIC gpu/include)
    # The adapter implements the core's SearchAccelerator interface;
    # the core itself never depends on the GPU library.
    target_link_libraries(flitzsound_gpu PUBLIC flitzsound_core Vulkan::Vulkan)
    if(FLITZSOUND_BUILD_CLI)
        target_link_libraries(flitzsound PRIVATE flitzsound_gpu)
        target_compile_definitions(flitzsound PRIVATE FLITZSOUND_HAVE_GPU=1)
    endif()
    if(FLITZSOUND_BUILD_TESTS)
        add_executable(flitzsound_gpu_tests tests/test_gpu.cpp)
        target_link_libraries(flitzsound_gpu_tests PRIVATE flitzsound_gpu)
        add_test(NAME flitzsound_gpu_tests COMMAND flitzsound_gpu_tests)
    endif()
endif()

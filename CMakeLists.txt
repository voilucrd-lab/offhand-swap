cmake_minimum_required(VERSION 3.22)
project(OffhandSwap LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT ANDROID)
    message(FATAL_ERROR "Build with the Android NDK toolchain (see README.md / .github/workflows/build.yml)")
endif()

include(FetchContent)

# Same preloader SDK commit that ModMenuBE (an existing LeviLauncher-Android mod) is built against.
FetchContent_Declare(
    preloader_android
    GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
    GIT_TAG cc08b40a31471d3e2dedb267f5f17b28da2b0604
    SOURCE_SUBDIR cmake/preloader-sdk
)
FetchContent_Declare(
    fmt
    URL https://github.com/fmtlib/fmt/archive/refs/tags/11.2.0.tar.gz
)
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
)
set(FMT_DOC OFF CACHE BOOL "" FORCE)
set(FMT_TEST OFF CACHE BOOL "" FORCE)
set(FMT_INSTALL OFF CACHE BOOL "" FORCE)
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(preloader_android fmt nlohmann_json)

if(NOT TARGET preloader)
    add_subdirectory("${preloader_android_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/_preloader_android")
endif()

add_library(OffhandSwap SHARED main.cpp)

target_include_directories(OffhandSwap PRIVATE "${preloader_android_SOURCE_DIR}/include")
target_compile_options(OffhandSwap PRIVATE
    -fvisibility=hidden -fvisibility-inlines-hidden -Wall -Wno-unused-parameter)
target_link_options(OffhandSwap PRIVATE "-Wl,-z,max-page-size=16384")
target_link_libraries(OffhandSwap PRIVATE preloader fmt::fmt log)

add_custom_command(TARGET OffhandSwap POST_BUILD
    COMMAND "${CMAKE_STRIP}" --strip-unneeded "$<TARGET_FILE:OffhandSwap>"
    VERBATIM)

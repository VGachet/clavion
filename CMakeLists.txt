# SPDX-License-Identifier: GPL-3.0-or-later
cmake_minimum_required(VERSION 3.22)

project(Clavion VERSION 0.0.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    option(CLAVION_UNIVERSAL "Build a universal (arm64 + x86_64) binary" OFF)
    if(CLAVION_UNIVERSAL)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(CLAVION_BUILD_PLUGIN "Build the JUCE plugin (VST3, AU, Standalone)" ON)
option(CLAVION_BUILD_TESTS  "Build the unit tests"                        ON)
option(CLAVION_WERROR       "Treat warnings as errors in project code"   OFF)
option(CLAVION_COPY_PLUGIN  "Copy the built plugin to the system plug-in folders" ON)

# Attribution shown in the About box and required by NOTICE (GPLv3 section 7b).
set(CLAVION_AUTHOR   "Temper Lab"                  CACHE STRING "Author credited in the plugin")
set(CLAVION_REPO_URL "https://github.com/VGachet/clavion" CACHE STRING "Project URL credited in the plugin")

set(CLAVION_JUCE_DIR "" CACHE PATH "Optional local JUCE checkout (skips the download)")
set(CLAVION_JUCE_TAG "8.0.15")
set(CLAVION_CATCH2_TAG "v3.16.1")

# ---------------------------------------------------------------------------
# Warnings for project code (never applied to third-party code)
# ---------------------------------------------------------------------------
add_library(clavion_warnings INTERFACE)
if(MSVC)
    target_compile_options(clavion_warnings INTERFACE /W4 /permissive- $<$<BOOL:${CLAVION_WERROR}>:/WX>)
else()
    target_compile_options(clavion_warnings INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion
        $<$<BOOL:${CLAVION_WERROR}>:-Werror>)
endif()

include(FetchContent)

add_subdirectory(core)

if(CLAVION_BUILD_TESTS)
    FetchContent_Declare(Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG        ${CLAVION_CATCH2_TAG}
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(Catch2)
    list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)

    enable_testing()
    add_subdirectory(tests)
endif()

if(CLAVION_BUILD_PLUGIN)
    if(CLAVION_JUCE_DIR)
        add_subdirectory(${CLAVION_JUCE_DIR} ${CMAKE_BINARY_DIR}/juce EXCLUDE_FROM_ALL)
    else()
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG        ${CLAVION_JUCE_TAG}
            GIT_SHALLOW    TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    add_subdirectory(plugin)
endif()

cmake_minimum_required(VERSION 4.0.3)
project(Deli LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CONFIGURATION_TYPES "Debug;Release;Dist" CACHE STRING
    "Supported build configurations" FORCE
)

if(NOT CMAKE_BUILD_TYPE)
    message(STATUS "No build type specified, defaulting to 'Debug'.")
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose build type" FORCE)
endif()

if(MSVC)
    # Debug: Symbols ON, Optimization OFF
    set(CMAKE_CXX_FLAGS_DEBUG "/MDd /Zi /Od" CACHE STRING "MSVC Debug flags" FORCE)
    # Release: Symbols ON, Optimization ON
    set(CMAKE_CXX_FLAGS_RELEASE "/MD /Zi /O2" CACHE STRING "MSVC Release flags" FORCE)
    # Dist: Symbols OFF, Optimization ON
    set(CMAKE_CXX_FLAGS_DIST "/MD /O2" CACHE STRING "MSVC Distribution flags" FORCE)
else()
    # --- GCC/Clang Compiler Flags ---
    # Debug: Symbols ON, Optimization OFF
    set(CMAKE_CXX_FLAGS_DEBUG "-g" CACHE STRING "GCC/Clang Debug flags" FORCE)
    # Release: Symbols ON, Optimization ON
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -g" CACHE STRING "GCC/Clang Release flags" FORCE)
    # Dist: Symbols OFF, Optimization ON
    set(CMAKE_CXX_FLAGS_DIST "-O3" CACHE STRING "GCC/Clang Distribution flags" FORCE)
endif()

set(output_suffix "${CMAKE_BUILD_TYPE}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${output_suffix}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${output_suffix}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/${output_suffix}")

add_subdirectory(Engine)
add_subdirectory(App)

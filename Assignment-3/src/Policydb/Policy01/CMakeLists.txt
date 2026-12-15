cmake_minimum_required(VERSION 3.15)

# Project name
project(DLLModuleVerifier)

# Specify C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Add the executable target using the new main.cpp file
add_executable(DLLModuleVerifier main.cpp)

# Link with pe-parse
find_package(pe-parse CONFIG REQUIRED)
target_link_libraries(DLLModuleVerifier PRIVATE pe-parse::pe-parse)

# Include vcpkg toolchain
set(CMAKE_TOOLCHAIN_FILE "C:/Users/adwai/source/repos/vcpkg/scripts/buildsystems/vcpkg.cmake" CACHE STRING "Vcpkg toolchain file")

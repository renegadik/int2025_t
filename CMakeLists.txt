cmake_minimum_required(VERSION 3.12)

project(
    int2025_t
    VERSION 1.0
    DESCRIPTION "arbitrary-precision integer (2025-bit)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(src)
add_subdirectory(bin)

enable_testing()
add_subdirectory(tests)
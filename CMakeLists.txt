cmake_minimum_required(VERSION 3.20)
project(Rui VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

# RED4ext SDK
FetchContent_Declare(
    RED4ext.SDK
    GIT_REPOSITORY https://github.com/WopsS/RED4ext.SDK.git
    GIT_TAG master
)
FetchContent_MakeAvailable(RED4ext.SDK)

# Catch2 for tests
FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.5.2
)
FetchContent_MakeAvailable(Catch2)

# Enable CTest so `catch_discover_tests()` in plugin/tests/CMakeLists.txt
# registers each TEST_CASE as an individual ctest entry.
enable_testing()

add_subdirectory(plugin)

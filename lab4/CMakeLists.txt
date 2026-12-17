cmake_minimum_required(VERSION 3.16)
project(GenericSortingAndGraph CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(lab4_lib INTERFACE)
target_include_directories(lab4_lib INTERFACE include)

add_executable(lab4_cli cli/main.cpp)
target_link_libraries(lab4_cli PRIVATE lab4_lib)

enable_testing()

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(lab4_tests tests/test_sorting.cpp tests/test_graph.cpp)
target_link_libraries(lab4_tests PRIVATE lab4_lib gtest_main)

include(GoogleTest)
gtest_discover_tests(lab4_tests)

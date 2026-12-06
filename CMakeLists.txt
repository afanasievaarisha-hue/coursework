cmake_minimum_required(VERSION 3.16)
project(extrema_array_search LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(extrema_app src/main.cpp)
target_include_directories(extrema_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(extrema_tests tests/test_extrema.cpp)
target_include_directories(extrema_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

enable_testing()
add_test(NAME extrema_tests COMMAND extrema_tests)

if(MSVC)
    target_compile_options(extrema_app PRIVATE /W4 /permissive-)
    target_compile_options(extrema_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(extrema_app PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(extrema_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

cmake_minimum_required(VERSION 3.16)
project(algebra CXX)

# Full C++23 (std::format, std::print, std::expected) needs GCC 13+ / Clang 16+.
# Bump CMAKE_CXX_STANDARD to 23 when the toolchain allows it.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(algebra_demo src/main.cpp)
target_include_directories(algebra_demo PRIVATE include)
target_compile_options(algebra_demo PRIVATE -Wall -Wextra)

enable_testing()
add_executable(algebra_tests tests/expression_tests.cpp)
target_include_directories(algebra_tests PRIVATE include)
target_compile_options(algebra_tests PRIVATE -Wall -Wextra)
add_test(NAME algebra_tests COMMAND algebra_tests)

add_executable(algebra_equality_tests tests/equality_tests.cpp)
target_include_directories(algebra_equality_tests PRIVATE include)
target_compile_options(algebra_equality_tests PRIVATE -Wall -Wextra)
add_test(NAME algebra_equality_tests COMMAND algebra_equality_tests)

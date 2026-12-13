# Program built against an installed tinypbrt (find_package): the C library, the C++ wrapper and, with
# TINYPBRT_TEST_MODULES, its module (import tinypbrt;). Used by the install job of CI:
#   cmake -S tests/install -B build-install-test -DCMAKE_PREFIX_PATH=<prefix> [-DTINYPBRT_TEST_MODULES=ON]
cmake_minimum_required(VERSION 3.30)
project(tinypbrt-install-test LANGUAGES C CXX)

option(TINYPBRT_TEST_MODULES "Build also the program using import tinypbrt;" OFF)

find_package(tinypbrt REQUIRED CONFIG)
find_package(tinypbrt_cpp REQUIRED CONFIG)

enable_testing()

add_executable(c-api main.c)
target_link_libraries(c-api PRIVATE tinypbrt::tinypbrt)
add_test(NAME c-api COMMAND c-api)

add_executable(cpp-wrapper main.cpp)
target_link_libraries(cpp-wrapper PRIVATE tinypbrt::tinypbrt_cpp)
add_test(NAME cpp-wrapper COMMAND cpp-wrapper)

if (TINYPBRT_TEST_MODULES)
    add_executable(cpp-module module.cpp)
    target_link_libraries(cpp-module PRIVATE tinypbrt::modules)
    add_test(NAME cpp-module COMMAND cpp-module)
endif()

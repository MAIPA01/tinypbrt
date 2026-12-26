# Program built against an installed tinypbrt (find_package): the C library, the C++ wrapper and, with
# TINYPBRT_TEST_MODULES, its module (import tinypbrt;, compiled here from the installed interface). mstd and fmt are
# installed with tinypbrt or separately (TINYPBRT_MSTD_EXTERNAL). Used for the packages of releases (package.yml):
#   cmake -S tests/install -B build-install-test -DCMAKE_PREFIX_PATH="<prefix>;<mstd prefix>" [-DTINYPBRT_TEST_MODULES=ON]
cmake_minimum_required(VERSION 3.23...4.1)
project(tinypbrt-install-test LANGUAGES C CXX)

option(TINYPBRT_TEST_MODULES "Build also the program using import tinypbrt;" OFF)

find_package(tinypbrt REQUIRED CONFIG)
if (TINYPBRT_TEST_MODULES)
    find_package(tinypbrt_cpp REQUIRED CONFIG COMPONENTS modules)
else()
    find_package(tinypbrt_cpp REQUIRED CONFIG)
endif()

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

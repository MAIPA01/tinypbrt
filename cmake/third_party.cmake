set(DOWNLOAD_GTEST ${TINYPBRT_BUILD_TESTS})
set(DOWNLOAD_BENCHMARK ${TINYPBRT_BUILD_BENCHMARKS})

# GTEST
if(DOWNLOAD_GTEST)
    # INSTALL_GTEST OFF: cmake --install installs only tinypbrt (and mstd and fmt of the C++ wrapper)
    CPMAddPackage(
        NAME googletest
        GITHUB_REPOSITORY google/googletest
        GIT_TAG v1.17.0
        OPTIONS "INSTALL_GTEST OFF"
    )

    if (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        include(CheckCXXCompilerFlag)
        check_cxx_compiler_flag(-Wno-character-conversion TINYPBRT_HAS_NO_CHARACTER_CONVERSION)
    endif()

    foreach(GTEST_TARGET gtest gtest_main gmock gmock_main)
        if (TARGET ${GTEST_TARGET})
            get_target_property(GTEST_TARGET_IMPORTED ${GTEST_TARGET} IMPORTED)
            if (NOT GTEST_TARGET_IMPORTED)
                tinypbrt_enable_sanitizers(${GTEST_TARGET})
                # googletest 1.17.0 converts char8_t to char32_t (google/googletest#4762), clang 21+ warns about it and
                # googletest builds itself with -WX under clang-cl
                if (TINYPBRT_HAS_NO_CHARACTER_CONVERSION)
                    target_compile_options(${GTEST_TARGET} PRIVATE -Wno-character-conversion)
                endif()
            endif()
        endif()
    endforeach()
endif()

# GOOGLE BENCHMARK
if(DOWNLOAD_BENCHMARK)
    CPMAddPackage(
        NAME benchmark
        GITHUB_REPOSITORY google/benchmark
        VERSION 1.9.5
        OPTIONS
            "BENCHMARK_ENABLE_TESTING OFF"
            "BENCHMARK_ENABLE_GTEST_TESTS OFF"
            "BENCHMARK_ENABLE_INSTALL OFF"
            "BENCHMARK_INSTALL_DOCS OFF"
            "BENCHMARK_ENABLE_WERROR OFF"
    )

    foreach(BENCHMARK_TARGET benchmark benchmark_main)
        if (TARGET ${BENCHMARK_TARGET})
            get_target_property(BENCHMARK_TARGET_IMPORTED ${BENCHMARK_TARGET} IMPORTED)
            if (NOT BENCHMARK_TARGET_IMPORTED)
                tinypbrt_enable_sanitizers(${BENCHMARK_TARGET})
            endif()
        endif()
    endforeach()
endif()

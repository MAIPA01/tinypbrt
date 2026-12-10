# mstd (https://github.com/MAIPA01/mstd) for the C++ wrapper: mstd::flags (load option flags) and the asserts of the
# wrapper (TPBRT_ASSERT). mstd needs fmt, which is added here so that it is installed together with tinypbrt.
set(TINYPBRT_MSTD_VERSION 1.5.6)
set(TINYPBRT_FMT_VERSION 12.1.0)

if (TINYPBRT_BUILD_CPP_WRAPPER)
    if (NOT TARGET fmt::fmt)
        CPMAddPackage(
            NAME fmt
            GITHUB_REPOSITORY fmtlib/fmt
            GIT_TAG ${TINYPBRT_FMT_VERSION}
            OPTIONS
                "FMT_INSTALL ${TINYPBRT_INSTALL}"
                "FMT_TEST OFF"
                "FMT_DOC OFF"
        )
    endif()

    if (NOT TARGET mstd::mstd)
        CPMAddPackage(
            NAME mstd
            GITHUB_REPOSITORY MAIPA01/mstd
            VERSION ${TINYPBRT_MSTD_VERSION}
            GIT_TAG v${TINYPBRT_MSTD_VERSION}
            OPTIONS
                "MSTD_BUILD_TESTS OFF"
                "MSTD_BUILD_COVERAGE OFF"
                "MSTD_BUILD_DOCUMENTATION OFF"
                "MSTD_ENABLE_CLANG_TIDY OFF"
                # mstd 1.5.6 cannot install itself as a subproject (it looks for its files in CMAKE_SOURCE_DIR), the
                # installed tinypbrt_cpp package finds an installed mstd with find_dependency
                "MSTD_INSTALL OFF"
                "MSTD_ENABLE_CXX20 ON"
        )
    endif()
endif()

# Gives TARGET the headers of mstd, fmt and MSTD_ENABLE_CXX20. The mstd::mstd target itself is linked only by the installed
# package (tinypbrt_cppConfig.cmake): in the build it would also give every program linking the wrapper -Werror, -static,
# -flto and the precompiled header of mstd, which break the shared library and the sanitizer builds.
function(tinypbrt_link_mstd TARGET SCOPE)
    get_target_property(MSTD_INCLUDE_DIRS mstd INTERFACE_INCLUDE_DIRECTORIES)
    string(REGEX REPLACE "^\\$<BUILD_INTERFACE:(.*)>$" "\\1" MSTD_INCLUDE_DIRS "${MSTD_INCLUDE_DIRS}")
    target_include_directories(${TARGET} SYSTEM ${SCOPE} "$<BUILD_INTERFACE:${MSTD_INCLUDE_DIRS}>")
    target_link_libraries(${TARGET} ${SCOPE} $<BUILD_INTERFACE:fmt::fmt>)
    target_compile_definitions(${TARGET} ${SCOPE} MSTD_ENABLE_CXX20)
endfunction()

# mstd (https://github.com/MAIPA01/mstd) for the C++ wrapper: mstd::flags (load option flags), mstd::unique_types,
# mstd::uvec2 and the asserts of the wrapper (tpbrt_assert). mstd adds fmt itself. Like in mstd (fmt, MSTD_FMT_EXTERNAL):
# mstd and fmt downloaded with CPM are installed together with tinypbrt, with TINYPBRT_MSTD_EXTERNAL an installed
# mstd is used (find_package) and not installed with tinypbrt (the packages of releases are built like that). An
# installed tinypbrt_cpp finds mstd with find_dependency(mstd) in both cases.
set(TINYPBRT_MSTD_VERSION 3.0.0)

if (TINYPBRT_BUILD_CPP_WRAPPER AND NOT TARGET mstd::mstd)
    if (TINYPBRT_MSTD_EXTERNAL)
        find_package(mstd ${TINYPBRT_MSTD_VERSION} CONFIG REQUIRED)
    else()
        CPMAddPackage(
            NAME mstd
            GITHUB_REPOSITORY MAIPA01/mstd
            VERSION ${TINYPBRT_MSTD_VERSION}
            GIT_TAG v${TINYPBRT_MSTD_VERSION}
            SYSTEM ON
            OPTIONS
                "MSTD_BUILD_TESTS OFF"
                "MSTD_BUILD_EXAMPLES OFF"
                "MSTD_ENABLE_CLANG_FORMAT OFF"
                "MSTD_INSTALL ${TINYPBRT_INSTALL}"
        )
    endif()
endif()

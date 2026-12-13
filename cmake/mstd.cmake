# mstd (https://github.com/MAIPA01/mstd) for the C++ wrapper: mstd::flags (load option flags), mstd::unique_types and the
# asserts of the wrapper (tpbrt_assert). mstd adds fmt itself; both are installed together with tinypbrt.
set(TINYPBRT_MSTD_VERSION 2.1.0)

if (TINYPBRT_BUILD_CPP_WRAPPER AND NOT TARGET mstd::mstd)
    CPMAddPackage(
        NAME mstd
        GITHUB_REPOSITORY MAIPA01/mstd
        VERSION ${TINYPBRT_MSTD_VERSION}
        GIT_TAG v${TINYPBRT_MSTD_VERSION}
        SYSTEM ON
        OPTIONS
            "MSTD_BUILD_TESTS OFF"
            "MSTD_ENABLE_CLANG_FORMAT OFF"
            "MSTD_INSTALL ${TINYPBRT_INSTALL}"
    )
endif()

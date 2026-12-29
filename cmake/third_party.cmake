include_guard(GLOBAL)

# mstd (https://github.com/MAIPA01/mstd) for the C++ wrapper: mstd::flags, mstd::expected, mstd::unique_types, mstd::uvec2,
# enum_range and the asserts of the wrapper. mstd adds fmt itself. mstd and fmt downloaded with CPM are installed together with
# tinypbrt, with TINYPBRT_MSTD_EXTERNAL an installed mstd is used and not installed with tinypbrt (the packages of
# releases are built like that). An installed tinypbrt_cpp finds mstd with find_dependency(mstd) in both cases.
set(TINYPBRT_MSTD_VERSION 3.3.0)

# with TINYPBRT_INSTALL_TEST the dependencies of the library come from the installed package (find_dependency)
if(TINYPBRT_BUILD_CPP_WRAPPER AND NOT TINYPBRT_INSTALL_TEST AND NOT TINYPBRT_MSTD_EXTERNAL AND NOT TARGET mstd::mstd)
	set(_TINYPBRT_DOWNLOAD_MSTD ON)
endif()

if(TINYPBRT_BUILD_TESTS AND NOT TARGET GTest::gtest_main)
	set(_TINYPBRT_DOWNLOAD_GTEST ON)
endif()

if(TINYPBRT_BUILD_BENCHMARKS AND NOT TARGET benchmark::benchmark)
	set(_TINYPBRT_DOWNLOAD_BENCHMARK ON)
endif()

if(_TINYPBRT_DOWNLOAD_MSTD OR _TINYPBRT_DOWNLOAD_GTEST OR _TINYPBRT_DOWNLOAD_BENCHMARK OR TINYPBRT_ENABLE_LOAD_IMAGES
   OR TINYPBRT_ENABLE_LOAD_GZIP)
	include(${CMAKE_CURRENT_LIST_DIR}/get_cpm.cmake)
endif()

# MSTD
if(_TINYPBRT_DOWNLOAD_MSTD)
	CPMAddPackage(NAME mstd GITHUB_REPOSITORY MAIPA01/mstd VERSION ${TINYPBRT_MSTD_VERSION} GIT_TAG v${TINYPBRT_MSTD_VERSION}
		SYSTEM ON OPTIONS "MSTD_BUILD_TESTS OFF" "MSTD_BUILD_EXAMPLES OFF" "MSTD_ENABLE_CLANG_FORMAT OFF"
		"MSTD_INSTALL ${TINYPBRT_INSTALL}"
	)
elseif(TINYPBRT_BUILD_CPP_WRAPPER AND NOT TINYPBRT_INSTALL_TEST AND NOT TARGET mstd::mstd)
	find_package(mstd ${TINYPBRT_MSTD_VERSION} CONFIG REQUIRED)
endif()

# GOOGLE TESTS
if(_TINYPBRT_DOWNLOAD_GTEST)
	CPMAddPackage(NAME googletest GITHUB_REPOSITORY google/googletest GIT_TAG v1.17.0 SYSTEM ON
		OPTIONS "INSTALL_GTEST OFF" "gtest_force_shared_crt ON"
	)
	# googletest builds itself with -WX for MSVC and clang-cl, Clang 21+ warns in gtest-printers.h (char8_t to char32_t,
	# -Wcharacter-conversion, googletest issue 4762)
	if(MSVC)
		foreach(TINYPBRT_GTEST_TARGET gtest gtest_main gmock gmock_main)
			if(TARGET ${TINYPBRT_GTEST_TARGET})
				target_compile_options(${TINYPBRT_GTEST_TARGET} PRIVATE /WX-)
			endif()
		endforeach()
	endif()
endif()

# GOOGLE BENCHMARK
if(_TINYPBRT_DOWNLOAD_BENCHMARK)
	CPMAddPackage(NAME benchmark GITHUB_REPOSITORY google/benchmark GIT_TAG v1.9.5 SYSTEM ON
		OPTIONS "BENCHMARK_ENABLE_TESTING OFF" "BENCHMARK_ENABLE_INSTALL OFF" "BENCHMARK_INSTALL_DOCS OFF"
		"BENCHMARK_ENABLE_WERROR OFF"
	)
endif()

# STB_IMAGE AND TINYEXR (TINYPBRT_ENABLE_LOAD_IMAGES, TINYPBRT_ENABLE_LOAD_GZIP)
include(${CMAKE_CURRENT_LIST_DIR}/stb_image.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/load_images.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/load_gzip.cmake)

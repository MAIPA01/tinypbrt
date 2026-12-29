cmake_minimum_required(VERSION 3.23...4.1)
# The only place where the version of tinypbrt is set in CMake: tools/update_version.py changes it in every file
project(tinypbrt
	VERSION 3.0.0
	DESCRIPTION "pbrt-v4 scene loader in C11 with a header-only C++20 wrapper"
	HOMEPAGE_URL "https://github.com/MAIPA01/tinypbrt"
	LANGUAGES C CXX
)

# region OPTIONS
option(BUILD_SHARED_LIBS 					"Build shared libraries" 																	OFF)
option(TINYPBRT_BUILD_SHARED 				"Build tinypbrt as a shared library" 														${BUILD_SHARED_LIBS})
option(TINYPBRT_BUILD_CPP_WRAPPER 			"Build the C++20 wrapper (tinypbrt::tinypbrt_cpp)" 											ON)
option(TINYPBRT_BUILD_TESTS 				"Build tests" 																				${PROJECT_IS_TOP_LEVEL})
option(TINYPBRT_BUILD_MODULES 				"Build the C++20 module of the wrapper (import tinypbrt;), requires CMake 3.28+ and Ninja or Visual Studio" OFF)
option(TINYPBRT_BUILD_EXAMPLES 				"Build examples (run as tests with TINYPBRT_BUILD_TESTS)" 									${PROJECT_IS_TOP_LEVEL})
option(TINYPBRT_BUILD_BENCHMARKS 			"Build benchmarks of the C API and the C++ wrapper (Google Benchmark)" 						OFF)
option(TINYPBRT_BUILD_COVERAGE 				"Enable coverage reporting (clang only)" 													OFF)
option(TINYPBRT_BUILD_FUZZERS 				"Build libFuzzer targets of the scene parser (clang only)" 									OFF)
option(TINYPBRT_ENABLE_SANITIZERS 			"Build the library, tests and examples with AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang)" OFF)
option(TINYPBRT_ENABLE_THREAD_SANITIZER 	"Build the library, tests and examples with ThreadSanitizer (GCC/Clang)" 					OFF)
option(TINYPBRT_BUILD_DOCUMENTATION 		"Add documentation target (tinypbrt_docs)" 													OFF)

option(TINYPBRT_ENABLE_CLANG_TIDY 			"Run clang-tidy while building the library, tests, examples and benchmarks" 				OFF)
option(TINYPBRT_ENABLE_CLANG_FORMAT 		"Add clang-format targets (tinypbrt_format, tinypbrt_format_check)" 						${PROJECT_IS_TOP_LEVEL})

option(TINYPBRT_INSTALL 					"Enables installation of this project" 														${PROJECT_IS_TOP_LEVEL})
option(TINYPBRT_INSTALL_TEST 				"Builds tests against installed tinypbrt (CMAKE_PREFIX_PATH must point to it)" 				OFF)

option(TINYPBRT_MSTD_EXTERNAL 				"Use an installed mstd instead of downloading it (tested and compatible mstd version: 3.3.0)" OFF)
option(TINYPBRT_STB_IMAGE_EXTERNAL 			"Use stb_image.h from the system or the parent project (tested and compatible version: 2.34)" OFF)
option(TINYPBRT_TINYEXR_EXTERNAL 			"Use a tinyexr target from the parent project (tested and compatible tinyexr version: 3.4.0)" OFF)

option(TINYPBRT_ENABLE_LOAD_IMAGES 			"Read images of the scene with stb_image and tinyexr (TPBRT_LOAD_OPTION_FLAG_LOAD_IMAGES)" 	OFF)
option(TINYPBRT_ENABLE_LOAD_GZIP 			"Read .gz scene files with the zlib of stb_image" 											OFF)
option(TINYPBRT_DISABLE_ASSERT_ON_RELEASE 	"Turns the asserts of the C++ wrapper into (void)0 in release builds (NDEBUG)" 				OFF)
option(TINYPBRT_SYNC_VERSION 				"Write PROJECT_VERSION into README.md and examples/cpm_project when configuring" 			${PROJECT_IS_TOP_LEVEL})
# endregion

# C++ sources are not scanned for modules: targets that import modules turn it on (CXX_SCAN_FOR_MODULES), module
# interface units (FILE_SET CXX_MODULES) are always scanned
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# region VERSION
include(${PROJECT_SOURCE_DIR}/cmake/version_sync.cmake)
if(TINYPBRT_SYNC_VERSION)
	tinypbrt_sync_version(SOURCE_DIR ${PROJECT_SOURCE_DIR} VERSION ${PROJECT_VERSION})
endif()
# endregion

# full paths, because a file with the same name in the parent project's CMAKE_MODULE_PATH would be found first
include(${PROJECT_SOURCE_DIR}/cmake/warnings.cmake)
include(${PROJECT_SOURCE_DIR}/cmake/third_party.cmake)
if(TINYPBRT_ENABLE_CLANG_TIDY)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_tidy.cmake)
endif()

if(NOT TINYPBRT_INSTALL_TEST)
	add_subdirectory(src)
else()
	# the tests and examples of the installed package (find_package here: imported targets are seen only below)
	if(TINYPBRT_BUILD_MODULES)
		set(TINYPBRT_TEST_COMPONENTS COMPONENTS modules)
	endif()
	find_package(tinypbrt ${PROJECT_VERSION_MAJOR} REQUIRED CONFIG)
	find_package(tinypbrt_cpp ${PROJECT_VERSION_MAJOR} REQUIRED CONFIG ${TINYPBRT_TEST_COMPONENTS})
endif()

if(TINYPBRT_BUILD_TESTS)
	enable_testing()
	add_subdirectory(tests)

	if(PROJECT_IS_TOP_LEVEL)
		# fails when README.md or examples mention another version than project() (e.g. TINYPBRT_SYNC_VERSION=OFF in CI)
		add_test(NAME tinypbrt-version-check
			COMMAND ${CMAKE_COMMAND} -DTINYPBRT_SOURCE_DIR=${PROJECT_SOURCE_DIR} -DTINYPBRT_VERSION=${PROJECT_VERSION}
				-DTINYPBRT_CHECK_ONLY=ON -P ${PROJECT_SOURCE_DIR}/cmake/version_sync.cmake
		)
	endif()
endif()

if(TINYPBRT_BUILD_EXAMPLES)
	add_subdirectory(examples)
endif()

if(TINYPBRT_BUILD_COVERAGE AND TINYPBRT_BUILD_TESTS)
	include(${PROJECT_SOURCE_DIR}/cmake/coverage_report.cmake)
	get_property(TINYPBRT_COVERAGE_EXE_TARGETS GLOBAL PROPERTY TINYPBRT_COVERAGE_EXE_TARGETS)
	tinypbrt_setup_coverage_report(TEST_TARGET tinypbrt-tests EXE_TARGETS ${TINYPBRT_COVERAGE_EXE_TARGETS} FORMAT html)
endif()

if(TINYPBRT_BUILD_BENCHMARKS)
	add_subdirectory(benchmarks)
endif()

if(TINYPBRT_ENABLE_CLANG_FORMAT)
	include(${PROJECT_SOURCE_DIR}/cmake/clang_format.cmake)
endif()

if(TINYPBRT_BUILD_DOCUMENTATION)
	include(${PROJECT_SOURCE_DIR}/cmake/doxygen.cmake)
endif()

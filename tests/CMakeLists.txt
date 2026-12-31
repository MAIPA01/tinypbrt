include(GoogleTest)

# region TINYPBRT_TARGETS
# the tests check also internal functions of the parser (headers of src/c/src), so with a shared library they use its
# static copy; with TINYPBRT_INSTALL_TEST the installed (static) package (found in CMakeLists.txt)
if(TINYPBRT_INSTALL_TEST)
	set(TINYPBRT_TESTED tinypbrt::tinypbrt)
	set(TINYPBRT_CPP_TESTED tinypbrt::tinypbrt_cpp)
elseif(TARGET tinypbrt_static)
	set(TINYPBRT_TESTED tinypbrt_static)
	# the wrapper without the shared library: the C headers without TPBRT_SHARED_LIBS do not use dllimport
	if(TARGET tinypbrt_cpp)
		add_library(tinypbrt_cpp_tested INTERFACE)
		target_link_libraries(tinypbrt_cpp_tested INTERFACE tinypbrt_static mstd::mstd)
		target_include_directories(tinypbrt_cpp_tested INTERFACE ${PROJECT_SOURCE_DIR}/src/cpp/include)
		# only the properties of the wrapper: $<TARGET_PROPERTY> would add TPBRT_SHARED_LIBS of the shared library
		get_target_property(TINYPBRT_CPP_DEFINITIONS tinypbrt_cpp INTERFACE_COMPILE_DEFINITIONS)
		get_target_property(TINYPBRT_CPP_OPTIONS tinypbrt_cpp INTERFACE_COMPILE_OPTIONS)
		target_compile_definitions(tinypbrt_cpp_tested INTERFACE ${TINYPBRT_CPP_DEFINITIONS})
		target_compile_options(tinypbrt_cpp_tested INTERFACE ${TINYPBRT_CPP_OPTIONS})
		target_compile_features(tinypbrt_cpp_tested INTERFACE cxx_std_20)
		set(TINYPBRT_CPP_TESTED tinypbrt_cpp_tested)
	endif()
else()
	set(TINYPBRT_TESTED tinypbrt::tinypbrt)
	if(TARGET tinypbrt_cpp)
		set(TINYPBRT_CPP_TESTED tinypbrt::tinypbrt_cpp)
	endif()
endif()
# endregion

# region C_TESTS
# tests of the C library (c/, C++20 with GoogleTest)
file(GLOB TINYPBRT_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/c/*_tests.cpp)
add_executable(tinypbrt-tests ${TINYPBRT_TEST_SOURCES} ${CMAKE_CURRENT_SOURCE_DIR}/test_environment.cpp)
target_link_libraries(tinypbrt-tests PRIVATE ${TINYPBRT_TESTED} GTest::gtest_main)
target_compile_features(tinypbrt-tests PRIVATE cxx_std_20)
target_include_directories(tinypbrt-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/src/c/src)
# clang-tidy does not read a PCH of another version of Clang, Clang has no coverage mapping of code from a PCH
if(NOT TINYPBRT_ENABLE_CLANG_TIDY AND NOT TINYPBRT_BUILD_COVERAGE)
	target_precompile_headers(tinypbrt-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/pch.hpp)
endif()
tinypbrt_configure_program(tinypbrt-tests)
gtest_discover_tests(tinypbrt-tests DISCOVERY_MODE PRE_TEST TEST_PREFIX "c:")

# the C API compiled as strict C (also every public C header), C11 without CMAKE_C_STANDARD
add_executable(tinypbrt-c-api-tests ${CMAKE_CURRENT_SOURCE_DIR}/c_api/c_api_tests.c)
target_link_libraries(tinypbrt-c-api-tests PRIVATE ${TINYPBRT_TESTED})
if(NOT CMAKE_C_STANDARD)
	set_target_properties(tinypbrt-c-api-tests PROPERTIES C_STANDARD 11)
endif()
set_target_properties(tinypbrt-c-api-tests PROPERTIES C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
target_compile_definitions(tinypbrt-c-api-tests PRIVATE TINYPBRT_PROJECT_VERSION="${PROJECT_VERSION}")
tinypbrt_configure_program(tinypbrt-c-api-tests COVERAGE)
add_test(NAME tinypbrt-c-api-tests COMMAND tinypbrt-c-api-tests)
# endregion

# region CPP_TESTS
# tests of the C++ wrapper (cpp/)
if(DEFINED TINYPBRT_CPP_TESTED)
	file(GLOB TINYPBRT_CPP_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cpp/*_tests.cpp)
	add_executable(tinypbrt-cpp-tests ${TINYPBRT_CPP_TEST_SOURCES} ${CMAKE_CURRENT_SOURCE_DIR}/test_environment.cpp)
	target_link_libraries(tinypbrt-cpp-tests PRIVATE ${TINYPBRT_CPP_TESTED} GTest::gtest_main)
	target_include_directories(tinypbrt-cpp-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/cpp ${CMAKE_CURRENT_SOURCE_DIR}
		${PROJECT_SOURCE_DIR}/src/c/src
	)
	target_compile_definitions(tinypbrt-cpp-tests PRIVATE
		TINYPBRT_EXAMPLE_SCENES_DIR="${PROJECT_SOURCE_DIR}/examples/scenes" TINYPBRT_PROJECT_VERSION="${PROJECT_VERSION}"
		TINYPBRT_FORMAT_PAGE="${PROJECT_SOURCE_DIR}/docs/pages/pbrt_v4_format.md"
	)
	tinypbrt_configure_program(tinypbrt-cpp-tests COVERAGE)
	# NO_PRETTY_TYPES: the typed tests of enums have long type names
	gtest_discover_tests(tinypbrt-cpp-tests DISCOVERY_MODE PRE_TEST TEST_PREFIX "cpp:" NO_PRETTY_TYPES)
endif()
# endregion

# region NO_EXCEPTIONS_TEST
# the wrapper compiles and works without exceptions
if(DEFINED TINYPBRT_CPP_TESTED AND NOT MSVC)
	add_executable(tinypbrt-no-exceptions-test ${CMAKE_CURRENT_SOURCE_DIR}/no_exceptions/no_exceptions.cpp)
	target_link_libraries(tinypbrt-no-exceptions-test PRIVATE ${TINYPBRT_CPP_TESTED})
	target_compile_options(tinypbrt-no-exceptions-test PRIVATE -fno-exceptions)
	tinypbrt_configure_program(tinypbrt-no-exceptions-test COVERAGE)
	add_test(NAME tinypbrt-no-exceptions-test COMMAND tinypbrt-no-exceptions-test)
endif()
# endregion

# region FUZZERS
# libFuzzer targets, every one is also a short ctest (run them longer with: <target> -max_total_time=120)
if(TINYPBRT_BUILD_FUZZERS)
	file(GLOB TINYPBRT_FUZZ_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/fuzz_*.cpp)
	foreach(TINYPBRT_FUZZ_SOURCE ${TINYPBRT_FUZZ_SOURCES})
		get_filename_component(TINYPBRT_FUZZ_NAME ${TINYPBRT_FUZZ_SOURCE} NAME_WE)
		add_executable(${TINYPBRT_FUZZ_NAME} ${TINYPBRT_FUZZ_SOURCE})
		target_link_libraries(${TINYPBRT_FUZZ_NAME} PRIVATE ${TINYPBRT_TESTED})
		target_compile_options(${TINYPBRT_FUZZ_NAME} PRIVATE -fsanitize=fuzzer)
		target_link_options(${TINYPBRT_FUZZ_NAME} PRIVATE -fsanitize=fuzzer)
		tinypbrt_configure_program(${TINYPBRT_FUZZ_NAME})
		# fuzz_<name>.dict: words of the input (libFuzzer dictionary)
		set(TINYPBRT_FUZZ_DICT ${CMAKE_CURRENT_SOURCE_DIR}/fuzz/${TINYPBRT_FUZZ_NAME}.dict)
		if(EXISTS ${TINYPBRT_FUZZ_DICT})
			add_test(NAME ${TINYPBRT_FUZZ_NAME} COMMAND ${TINYPBRT_FUZZ_NAME} -runs=20000 -dict=${TINYPBRT_FUZZ_DICT})
		else()
			add_test(NAME ${TINYPBRT_FUZZ_NAME} COMMAND ${TINYPBRT_FUZZ_NAME} -runs=20000)
		endif()
	endforeach()
endif()
# endregion

# region MODULE_TESTS
# the wrapper through import tinypbrt; (TINYPBRT_BUILD_MODULES)
if(TARGET tinypbrt::modules)
	add_executable(tinypbrt-module-tests ${CMAKE_CURRENT_SOURCE_DIR}/modules/module_tests.cpp
		${CMAKE_CURRENT_SOURCE_DIR}/test_environment.cpp
	)
	target_link_libraries(tinypbrt-module-tests PRIVATE tinypbrt::modules GTest::gtest_main)
	set_target_properties(tinypbrt-module-tests PROPERTIES CXX_SCAN_FOR_MODULES ON)
	tinypbrt_configure_program(tinypbrt-module-tests COVERAGE)
	gtest_discover_tests(tinypbrt-module-tests DISCOVERY_MODE PRE_TEST TEST_PREFIX "module:")
endif()
# endregion

# benchmarks of the C API (c_api_benchmarks.cpp, also of scene files given as arguments) and of the C++ wrapper against
# the same work through the C API (wrapper_benchmarks.cpp): one program tinypbrt-benchmarks
if(NOT CMAKE_BUILD_TYPE STREQUAL "Release" AND NOT CMAKE_CONFIGURATION_TYPES)
	message(STATUS "tinypbrt-benchmarks: CMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}, use Release for meaningful numbers")
endif()

add_executable(tinypbrt-benchmarks ${CMAKE_CURRENT_SOURCE_DIR}/c_api_benchmarks.cpp ${CMAKE_CURRENT_SOURCE_DIR}/scene_generators.hpp)
target_include_directories(tinypbrt-benchmarks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(tinypbrt-benchmarks PRIVATE tinypbrt::tinypbrt benchmark::benchmark)
target_compile_features(tinypbrt-benchmarks PRIVATE cxx_std_17)
if(TARGET tinypbrt::tinypbrt_cpp)
	target_sources(tinypbrt-benchmarks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/wrapper_benchmarks.cpp)
	target_link_libraries(tinypbrt-benchmarks PRIVATE tinypbrt::tinypbrt_cpp)
endif()
tinypbrt_configure_program(tinypbrt-benchmarks)

if(TINYPBRT_BUILD_TESTS)
	add_test(NAME tinypbrt-benchmarks COMMAND tinypbrt-benchmarks --benchmark_min_time=1x)
	set_tests_properties(tinypbrt-benchmarks PROPERTIES LABELS benchmarks)
endif()

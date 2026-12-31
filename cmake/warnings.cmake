include_guard(GLOBAL)

# strict warnings, sanitizers and coverage only for code of this project (the library when tinypbrt is the top level
# project, tests, examples, benchmarks, fuzzers), they are never forced on users of tinypbrt
add_library(tinypbrt_warnings INTERFACE)
if(CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" OR MSVC)
	target_compile_options(tinypbrt_warnings INTERFACE /W4 /WX /utf-8
		$<$<COMPILE_LANGUAGE:CXX>:/permissive- /bigobj /Zc:__cplusplus>
		# clang-cl always has a conforming preprocessor (the option is unused there, an error with /WX)
		$<$<COMPILE_LANG_AND_ID:C,MSVC>:/Zc:preprocessor>
		$<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/Zc:preprocessor>
		# Visual Studio 2022 also reports constants in the conditions of asserts and checks
		$<$<AND:$<COMPILE_LANG_AND_ID:C,MSVC>,$<VERSION_LESS:$<C_COMPILER_VERSION>,19.50>>:/wd4127>
		$<$<AND:$<COMPILE_LANG_AND_ID:CXX,MSVC>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,19.50>>:/wd4127>
	)
else()
	target_compile_options(tinypbrt_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror
		$<$<COMPILE_LANGUAGE:C>:-Wvla>
		# #pragma region of the C headers is known since GCC 13 (the C library supports older ones)
		$<$<AND:$<COMPILE_LANG_AND_ID:C,GNU>,$<VERSION_LESS:$<C_COMPILER_VERSION>,13>>:-Wno-unknown-pragmas>
	)
endif()

if(TINYPBRT_ENABLE_SANITIZERS OR TINYPBRT_ENABLE_THREAD_SANITIZER)
	if(MSVC)
		message(FATAL_ERROR "TINYPBRT_ENABLE_SANITIZERS and TINYPBRT_ENABLE_THREAD_SANITIZER require GCC or Clang")
	endif()
	if(TINYPBRT_ENABLE_SANITIZERS AND TINYPBRT_ENABLE_THREAD_SANITIZER)
		message(FATAL_ERROR "ThreadSanitizer cannot be combined with AddressSanitizer")
	endif()
	if(TINYPBRT_ENABLE_THREAD_SANITIZER)
		set(TINYPBRT_SANITIZER_FLAGS -fsanitize=thread -fno-omit-frame-pointer)
	else()
		set(TINYPBRT_SANITIZER_FLAGS -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
	endif()
	target_compile_options(tinypbrt_warnings INTERFACE ${TINYPBRT_SANITIZER_FLAGS})
	target_link_options(tinypbrt_warnings INTERFACE ${TINYPBRT_SANITIZER_FLAGS})
endif()

# libFuzzer gets the coverage of the library too (the fuzzers link -fsanitize=fuzzer, tests/CMakeLists.txt)
if(TINYPBRT_BUILD_FUZZERS)
	if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang" OR NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		message(FATAL_ERROR "TINYPBRT_BUILD_FUZZERS requires clang (libFuzzer) for C and C++")
	endif()
	target_compile_options(tinypbrt_warnings INTERFACE -fsanitize=fuzzer-no-link,address,undefined -fno-sanitize-recover=all)
	target_link_options(tinypbrt_warnings INTERFACE -fsanitize=address,undefined)
endif()

# the code of the library is compiled in its own targets, so they are instrumented like the programs which run it
if(TINYPBRT_BUILD_COVERAGE)
	if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang" OR NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		message(FATAL_ERROR "TINYPBRT_BUILD_COVERAGE requires clang (llvm-cov) for C and C++")
	endif()
	target_compile_options(tinypbrt_warnings INTERFACE -fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc)
	target_link_options(tinypbrt_warnings INTERFACE -fprofile-instr-generate)
endif()

# a test, example, benchmark or fuzzer: warnings of the project, clang-tidy (TINYPBRT_ENABLE_CLANG_TIDY, CONFIG as in
# tinypbrt_enable_clang_tidy), the DLLs of a shared tinypbrt next to it on Windows and, with COVERAGE, in the coverage
# report (cmake/coverage_report.cmake)
function(tinypbrt_configure_program TARGET)
	cmake_parse_arguments(PARSE_ARGV 1 PROGRAM "COVERAGE" "CONFIG" "")
	target_link_libraries(${TARGET} PRIVATE tinypbrt_warnings)
	if(TINYPBRT_ENABLE_CLANG_TIDY)
		if(DEFINED PROGRAM_CONFIG)
			tinypbrt_enable_clang_tidy(${TARGET} CONFIG ${PROGRAM_CONFIG})
		else()
			tinypbrt_enable_clang_tidy(${TARGET})
		endif()
	endif()
	# only an executable has $<TARGET_RUNTIME_DLLS> (tinypbrt-example-utils is a static library)
	get_target_property(PROGRAM_TYPE ${TARGET} TYPE)
	if(WIN32 AND (TINYPBRT_BUILD_SHARED OR BUILD_SHARED_LIBS) AND PROGRAM_TYPE STREQUAL "EXECUTABLE")
		set(PROGRAM_DLLS $<TARGET_RUNTIME_DLLS:${TARGET}>)
		add_custom_command(TARGET ${TARGET} POST_BUILD COMMAND ${CMAKE_COMMAND} -E
			"$<IF:$<BOOL:${PROGRAM_DLLS}>,copy_if_different;${PROGRAM_DLLS};$<TARGET_FILE_DIR:${TARGET}>,true>"
			COMMAND_EXPAND_LISTS
		)
	endif()
	if(PROGRAM_COVERAGE)
		set_property(GLOBAL APPEND PROPERTY TINYPBRT_COVERAGE_EXE_TARGETS ${TARGET})
	endif()
endfunction()

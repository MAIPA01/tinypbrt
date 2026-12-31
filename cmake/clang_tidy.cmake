include_guard(GLOBAL)

option(TINYPBRT_CLANG_TIDY_WARNINGS_AS_ERRORS "Treat clang-tidy warnings as errors" ON)

# runs clang-tidy on every C++ source of TARGET while it is compiled (config: the nearest .clang-tidy file or CONFIG, e.g.
# for generated sources outside the repository), headers of the wrapper are checked through the sources which include
# them. The C code (the library, tests/c_api, C examples) is not checked: it keeps its own style (src/c/src/.clang-tidy).
function(tinypbrt_enable_clang_tidy TARGET)
	cmake_parse_arguments(PARSE_ARGV 1 CLANG_TIDY "" "CONFIG" "")
	find_program(TINYPBRT_CLANG_TIDY_EXE NAMES clang-tidy REQUIRED)

	# only the headers of the wrapper, the filter does not end with "$": a Makefile reads "$" and the next character
	# as a variable
	set(TINYPBRT_CLANG_TIDY_COMMAND ${TINYPBRT_CLANG_TIDY_EXE} --header-filter=^${PROJECT_SOURCE_DIR}/src/.*\\.hpp --quiet)

	if(DEFINED CLANG_TIDY_CONFIG)
		list(APPEND TINYPBRT_CLANG_TIDY_COMMAND --config-file=${CLANG_TIDY_CONFIG})
	endif()

	if(TINYPBRT_CLANG_TIDY_WARNINGS_AS_ERRORS)
		list(APPEND TINYPBRT_CLANG_TIDY_COMMAND --warnings-as-errors=*)
	endif()

	# MSVC specific flags are not understood by clang-tidy
	if(MSVC)
		list(APPEND TINYPBRT_CLANG_TIDY_COMMAND --extra-arg=/EHsc)
	endif()

	set_target_properties(${TARGET} PROPERTIES CXX_CLANG_TIDY "${TINYPBRT_CLANG_TIDY_COMMAND}")
	message(STATUS "clang-tidy enabled for target: ${TARGET}")
endfunction()

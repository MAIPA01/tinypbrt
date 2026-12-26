include_guard(GLOBAL)

option(TINYPBRT_CLANG_TIDY_WARNINGS_AS_ERRORS "Treat clang-tidy warnings as errors" ON)

# runs clang-tidy on every source of TARGET while it is compiled, headers of tinypbrt are checked through the sources
# which include them. C++ sources: the nearest .clang-tidy file or CONFIG (e.g. for generated sources outside the
# repository), only the headers of the wrapper (*.hpp). C sources (the library, tests/c_api, C examples): the
# configuration of the C library (src/src/.clang-tidy), only the C headers.
function(tinypbrt_enable_clang_tidy TARGET)
	cmake_parse_arguments(PARSE_ARGV 1 CLANG_TIDY "" "CONFIG" "")
	find_program(TINYPBRT_CLANG_TIDY_EXE NAMES clang-tidy REQUIRED)

	# the filters do not end with "$": a Makefile reads "$" and the next character as a variable
	set(TINYPBRT_CLANG_TIDY_COMMAND ${TINYPBRT_CLANG_TIDY_EXE} --quiet)
	if(TINYPBRT_CLANG_TIDY_WARNINGS_AS_ERRORS)
		list(APPEND TINYPBRT_CLANG_TIDY_COMMAND --warnings-as-errors=*)
	endif()

	set(TINYPBRT_CLANG_TIDY_C_COMMAND ${TINYPBRT_CLANG_TIDY_COMMAND} --header-filter=^${PROJECT_SOURCE_DIR}/src/.*\\.h
		--config-file=${PROJECT_SOURCE_DIR}/src/src/.clang-tidy
	)
	set(TINYPBRT_CLANG_TIDY_CXX_COMMAND ${TINYPBRT_CLANG_TIDY_COMMAND} --header-filter=^${PROJECT_SOURCE_DIR}/src/.*\\.hpp)
	if(DEFINED CLANG_TIDY_CONFIG)
		list(APPEND TINYPBRT_CLANG_TIDY_CXX_COMMAND --config-file=${CLANG_TIDY_CONFIG})
	endif()

	# MSVC specific flags are not understood by clang-tidy
	if(MSVC)
		list(APPEND TINYPBRT_CLANG_TIDY_CXX_COMMAND --extra-arg=/EHsc)
	endif()

	set_target_properties(${TARGET} PROPERTIES C_CLANG_TIDY "${TINYPBRT_CLANG_TIDY_C_COMMAND}"
		CXX_CLANG_TIDY "${TINYPBRT_CLANG_TIDY_CXX_COMMAND}"
	)
	message(STATUS "clang-tidy enabled for target: ${TARGET}")
endfunction()

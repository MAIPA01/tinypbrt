include_guard(GLOBAL)

# adds target coverage_report_<TEST_TARGET> which runs every ctest test (the examples need their arguments) and generates
# source based coverage report of the code of the library (sources of tests are ignored). TEST_TARGET and EXE_TARGETS
# are the programs whose coverage mapping goes to the report, tests first: llvm-cov uses the first program with a
# function. The programs are instrumented by tinypbrt_warnings (cmake/warnings.cmake), like the library.
function(tinypbrt_setup_coverage_report)
	cmake_parse_arguments(PARSE_ARGV 0 COVERAGE "" "TEST_TARGET;FORMAT;OUTPUT_DIR" "EXE_TARGETS")

	if(NOT DEFINED COVERAGE_TEST_TARGET OR NOT TARGET ${COVERAGE_TEST_TARGET})
		message(FATAL_ERROR "Please provide explicitly TEST_TARGET which is a target.")
	endif()

	# real path of compiler (e.g. /usr/bin/clang++-18 -> /usr/lib/llvm-18/bin/clang) is next to llvm tools
	get_filename_component(LLVM_BIN_DIR ${CMAKE_CXX_COMPILER} REALPATH)
	get_filename_component(LLVM_BIN_DIR ${LLVM_BIN_DIR} DIRECTORY)
	find_program(LLVM_PROFDATA NAMES llvm-profdata HINTS ${LLVM_BIN_DIR} REQUIRED)
	find_program(LLVM_COV NAMES llvm-cov HINTS ${LLVM_BIN_DIR} REQUIRED)

	if(NOT DEFINED COVERAGE_FORMAT)
		set(COVERAGE_FORMAT html)
	endif()

	if(NOT DEFINED COVERAGE_OUTPUT_DIR)
		set(COVERAGE_OUTPUT_DIR ${CMAKE_BINARY_DIR}/coverage_report)
	endif()

	set(EXE_TARGETS ${COVERAGE_TEST_TARGET} ${COVERAGE_EXE_TARGETS})
	set(PROFRAW_DIR ${COVERAGE_OUTPUT_DIR}/profraw)
	set(PROFDATA_FILE ${COVERAGE_OUTPUT_DIR}/coverage.profdata)
	set(EXE_FILES $<TARGET_FILE:${COVERAGE_TEST_TARGET}>)
	foreach(EXE_TARGET ${COVERAGE_EXE_TARGETS})
		list(APPEND EXE_FILES -object $<TARGET_FILE:${EXE_TARGET}>)
	endforeach()
	# the code of a shared library is not in the programs
	if(TARGET tinypbrt)
		get_target_property(TINYPBRT_TYPE tinypbrt TYPE)
		if(TINYPBRT_TYPE STREQUAL "SHARED_LIBRARY")
			list(APPEND EXE_FILES -object $<TARGET_FILE:tinypbrt>)
		endif()
	endif()
	set(IGNORE_REGEX "-ignore-filename-regex=[\\\\/](tests|examples|benchmarks|third_party|_deps)[\\\\/]")

	add_custom_target(coverage_report_${COVERAGE_TEST_TARGET}
		COMMAND ${CMAKE_COMMAND} -E rm -rf ${COVERAGE_OUTPUT_DIR}
		COMMAND ${CMAKE_COMMAND} -E make_directory ${PROFRAW_DIR}
		COMMAND ${CMAKE_COMMAND} -E env LLVM_PROFILE_FILE=${PROFRAW_DIR}/%p-%m.profraw
			${CMAKE_CTEST_COMMAND} --test-dir ${CMAKE_BINARY_DIR} --output-on-failure
		COMMAND ${CMAKE_COMMAND} -DLLVM_PROFDATA=${LLVM_PROFDATA} -DPROFRAW_DIR=${PROFRAW_DIR} -DOUTPUT=${PROFDATA_FILE}
			-P ${PROJECT_SOURCE_DIR}/cmake/coverage_merge.cmake
		COMMAND ${LLVM_COV} show ${EXE_FILES} -instr-profile=${PROFDATA_FILE} -format=${COVERAGE_FORMAT}
			-output-dir=${COVERAGE_OUTPUT_DIR} "${IGNORE_REGEX}" -show-mcdc -show-line-counts-or-regions -show-expansions
			-show-instantiations -show-directory-coverage -show-branches=percent
		COMMAND ${LLVM_COV} report ${EXE_FILES} -instr-profile=${PROFDATA_FILE} "${IGNORE_REGEX}"
		# the merged data is kept (tools/coverage/check_coverage.py), the data of every process is not
		COMMAND ${CMAKE_COMMAND} -E rm -rf ${PROFRAW_DIR}
		DEPENDS ${EXE_TARGETS}
		WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
		COMMENT "Generating coverage report (format: ${COVERAGE_FORMAT}) in ${COVERAGE_OUTPUT_DIR}"
		VERBATIM
	)
endfunction()

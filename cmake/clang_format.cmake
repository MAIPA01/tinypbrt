include_guard(GLOBAL)

find_program(TINYPBRT_CLANG_FORMAT_EXE NAMES clang-format)

if(NOT TINYPBRT_CLANG_FORMAT_EXE)
	message(STATUS "clang-format not found, format targets will not be available")
	return()
endif()

# C code has its own .clang-format files (src/, examples/, tests/c_api/) which inherit the main one
file(GLOB_RECURSE TINYPBRT_FORMAT_FILES CONFIGURE_DEPENDS
	${PROJECT_SOURCE_DIR}/src/*.h
	${PROJECT_SOURCE_DIR}/src/*.c
	${PROJECT_SOURCE_DIR}/src/*.hpp
	${PROJECT_SOURCE_DIR}/src/*.mpp
	${PROJECT_SOURCE_DIR}/tests/*.hpp
	${PROJECT_SOURCE_DIR}/tests/*.cpp
	${PROJECT_SOURCE_DIR}/tests/*.c
	${PROJECT_SOURCE_DIR}/examples/*.h
	${PROJECT_SOURCE_DIR}/examples/*.c
	${PROJECT_SOURCE_DIR}/examples/*.cpp
	${PROJECT_SOURCE_DIR}/benchmarks/*.hpp
	${PROJECT_SOURCE_DIR}/benchmarks/*.cpp
)

add_custom_target(tinypbrt_format
	COMMAND ${TINYPBRT_CLANG_FORMAT_EXE} -i --style=file ${TINYPBRT_FORMAT_FILES}
	WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
	COMMENT "Formatting tinypbrt sources with clang-format"
	VERBATIM
)

add_custom_target(tinypbrt_format_check
	COMMAND ${TINYPBRT_CLANG_FORMAT_EXE} --dry-run --Werror --style=file ${TINYPBRT_FORMAT_FILES}
	WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
	COMMENT "Checking formatting of tinypbrt sources with clang-format"
	VERBATIM
)

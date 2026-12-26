# every example is a program tinypbrt-example-<name> (C, examples/<name>/main.c) or tinypbrt-cpp-example-<name> (C++,
# examples/cpp/<name>/main.cpp) and a ctest test (label examples) with the scenes of examples/scenes: the output has to
# contain the lines listed after "// Output:" in the comment at the top of the source
set(TINYPBRT_EXAMPLE_SCENES ${CMAKE_CURRENT_SOURCE_DIR}/scenes)
set(TINYPBRT_C_EXAMPLES quickstart scene_info load_from_memory materials lights export_obj)
set(TINYPBRT_CPP_EXAMPLES quickstart scene_info materials)

set(TINYPBRT_EXAMPLE_ARGS_quickstart ${TINYPBRT_EXAMPLE_SCENES}/cornell_box.pbrt)
set(TINYPBRT_EXAMPLE_ARGS_scene_info ${TINYPBRT_EXAMPLE_SCENES}/forest.pbrt)
set(TINYPBRT_EXAMPLE_ARGS_load_from_memory ${TINYPBRT_EXAMPLE_SCENES})
set(TINYPBRT_EXAMPLE_ARGS_materials ${TINYPBRT_EXAMPLE_SCENES}/cornell_box.pbrt gold)
set(TINYPBRT_EXAMPLE_ARGS_lights ${TINYPBRT_EXAMPLE_SCENES}/forest.pbrt)
set(TINYPBRT_EXAMPLE_ARGS_export_obj ${TINYPBRT_EXAMPLE_SCENES}/forest.pbrt ${CMAKE_CURRENT_BINARY_DIR}/forest.obj)

set(TINYPBRT_EXAMPLE_C_LIBRARY tinypbrt::tinypbrt)
if(TARGET tinypbrt::tinypbrt_cpp)
	set(TINYPBRT_EXAMPLE_CPP_LIBRARY tinypbrt::tinypbrt_cpp)
endif()

add_library(tinypbrt-example-utils STATIC ${CMAKE_CURRENT_SOURCE_DIR}/common/example_utils.c
	${CMAKE_CURRENT_SOURCE_DIR}/common/example_utils.h
)
target_include_directories(tinypbrt-example-utils PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common)
target_link_libraries(tinypbrt-example-utils PUBLIC ${TINYPBRT_EXAMPLE_C_LIBRARY})
set_target_properties(tinypbrt-example-utils PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
tinypbrt_configure_program(tinypbrt-example-utils)

# NAME: example, TARGET: program, SOURCE: main.c or main.cpp
function(tinypbrt_add_example NAME TARGET SOURCE LIBRARY)
	add_executable(${TARGET} ${SOURCE})
	target_link_libraries(${TARGET} PRIVATE ${LIBRARY})
	set_target_properties(${TARGET} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
	if(NOT TINYPBRT_BUILD_TESTS)
		tinypbrt_configure_program(${TARGET})
		return()
	endif()
	tinypbrt_configure_program(${TARGET} COVERAGE)

	# expected output: the comment lines after "// Output:" (every line has to be printed, in this order)
	file(STRINGS ${SOURCE} EXAMPLE_LINES)
	set(EXAMPLE_OUTPUT "")
	set(EXAMPLE_IN_OUTPUT FALSE)
	foreach(EXAMPLE_LINE IN LISTS EXAMPLE_LINES)
		if(EXAMPLE_LINE STREQUAL "// Output:")
			set(EXAMPLE_IN_OUTPUT TRUE)
		elseif(EXAMPLE_IN_OUTPUT AND EXAMPLE_LINE MATCHES "^// (.*)$")
			string(REGEX REPLACE "([][+.*()^$?|\\\\])" "\\\\\\1" EXAMPLE_ESCAPED "${CMAKE_MATCH_1}")
			string(APPEND EXAMPLE_OUTPUT "${EXAMPLE_ESCAPED}\n")
		elseif(EXAMPLE_IN_OUTPUT)
			break()
		endif()
	endforeach()
	if(EXAMPLE_OUTPUT STREQUAL "")
		message(FATAL_ERROR "${SOURCE} has no \"// Output:\" comment")
	endif()

	add_test(NAME ${TARGET} COMMAND ${TARGET} ${TINYPBRT_EXAMPLE_ARGS_${NAME}})
	set_tests_properties(${TARGET} PROPERTIES LABELS examples PASS_REGULAR_EXPRESSION "${EXAMPLE_OUTPUT}")
endfunction()

foreach(TINYPBRT_EXAMPLE ${TINYPBRT_C_EXAMPLES})
	tinypbrt_add_example(${TINYPBRT_EXAMPLE} tinypbrt-example-${TINYPBRT_EXAMPLE}
		${CMAKE_CURRENT_SOURCE_DIR}/${TINYPBRT_EXAMPLE}/main.c tinypbrt-example-utils
	)
endforeach()

if(DEFINED TINYPBRT_EXAMPLE_CPP_LIBRARY)
	foreach(TINYPBRT_EXAMPLE ${TINYPBRT_CPP_EXAMPLES})
		tinypbrt_add_example(${TINYPBRT_EXAMPLE} tinypbrt-cpp-example-${TINYPBRT_EXAMPLE}
			${CMAKE_CURRENT_SOURCE_DIR}/cpp/${TINYPBRT_EXAMPLE}/main.cpp ${TINYPBRT_EXAMPLE_CPP_LIBRARY}
		)
	endforeach()
endif()

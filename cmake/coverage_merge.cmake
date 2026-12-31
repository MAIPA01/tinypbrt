# cmake -DLLVM_PROFDATA=<llvm-profdata> -DPROFRAW_DIR=<dir> -DOUTPUT=<file> -P coverage_merge.cmake
# merges the .profraw files of every program run by ctest (their names are known only after the run)
file(GLOB PROFRAW_FILES "${PROFRAW_DIR}/*.profraw")
if(NOT PROFRAW_FILES)
	message(FATAL_ERROR "No .profraw files in ${PROFRAW_DIR}: were the tests built with TINYPBRT_BUILD_COVERAGE=ON?")
endif()
execute_process(COMMAND ${LLVM_PROFDATA} merge -sparse ${PROFRAW_FILES} -o ${OUTPUT} COMMAND_ERROR_IS_FATAL ANY)

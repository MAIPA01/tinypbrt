include_guard(GLOBAL)

# Reading of .gz scene files (the main one and the files of Include and Import), the code sees TPBRT_LOAD_GZIP. They are
# decompressed with the zlib of stb_image, without the option none of it is compiled.

# source of src/c/src/tinypbrt/detail that decompresses files, src/CMakeLists.txt leaves it out of the library
set(TINYPBRT_LOAD_GZIP_SOURCES_REGEX "/gzip\\.c$")

# Adds reading of .gz files to a tinypbrt library target. Source file properties belong to a directory, so the function has
# to run in the directory of the target.
function(tinypbrt_configure_load_gzip TARGET)
    if (NOT TINYPBRT_ENABLE_LOAD_GZIP)
        return()
    endif()
    set(TINYPBRT_LOAD_GZIP_SOURCE ${PROJECT_SOURCE_DIR}/src/c/src/tinypbrt/detail/gzip.c)
    # stb_image is compiled by this file: not our code to warn about
    set_source_files_properties(${TINYPBRT_LOAD_GZIP_SOURCE} PROPERTIES
            SKIP_PRECOMPILE_HEADERS ON
            COMPILE_OPTIONS "$<IF:$<C_COMPILER_ID:MSVC>,/w,-w>"
    )
    target_sources(${TARGET} PRIVATE ${TINYPBRT_LOAD_GZIP_SOURCE})
    target_compile_definitions(${TARGET} PRIVATE TPBRT_LOAD_GZIP)
    target_include_directories(${TARGET} SYSTEM PRIVATE ${TINYPBRT_STB_IMAGE_INCLUDE_DIR})
endfunction()

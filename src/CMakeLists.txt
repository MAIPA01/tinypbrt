set(C_TARGET_NAME ${PROJECT_NAME})
set(CPP_TARGET_NAME ${C_TARGET_NAME}_cpp)

# region HEADER_FILES
set(BUILD_PUBLIC_HEADERS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(BUILD_PRIVATE_HEADERS_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INSTALL_HEADERS_DIR include)

set(C_TARGET_HEADERS ${C_TARGET_NAME}_HEADERS)
file(GLOB_RECURSE ${C_TARGET_HEADERS} CONFIGURE_DEPENDS ${BUILD_PUBLIC_HEADERS_DIR}/*.h
                                                        ${BUILD_PRIVATE_HEADERS_DIR}/*.h)

set(CPP_TARGET_HEADERS ${CPP_TARGET_NAME}_HEADERS)
file(GLOB_RECURSE ${CPP_TARGET_HEADERS} CONFIGURE_DEPENDS   ${BUILD_PUBLIC_HEADERS_DIR}/*.hpp
                                                            ${BUILD_PRIVATE_HEADERS_DIR}/*.hpp)
# endregion

# region SOURCE_FILES
set(BUILD_SOURCES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
set(INSTALL_SOURCES_DIR src)

set(C_TARGET_SOURCES ${C_TARGET_NAME}_SOURCES)
file(GLOB_RECURSE ${C_TARGET_SOURCES} CONFIGURE_DEPENDS ${BUILD_SOURCES_DIR}/*.c)
# reading image files is added by tinypbrt_configure_load_images (cmake/load_images.cmake) when it is enabled
list(FILTER ${C_TARGET_SOURCES} EXCLUDE REGEX "${TINYPBRT_LOAD_IMAGES_SOURCES_REGEX}")

set(CPP_TARGET_SOURCES ${CPP_TARGET_NAME}_SOURCES)
file(GLOB_RECURSE ${CPP_TARGET_SOURCES} CONFIGURE_DEPENDS ${BUILD_SOURCES_DIR}/*.cpp)
# endregion

# region LIBRARY_SETUP
if (TINYPBRT_BUILD_SHARED)
    set(LIBRARY_TYPE SHARED)
else()
    set(LIBRARY_TYPE STATIC)
endif()
add_library(${C_TARGET_NAME} ${LIBRARY_TYPE} ${${C_TARGET_HEADERS}} ${${C_TARGET_SOURCES}})

# set library alias
set(NAMESPACE ${C_TARGET_NAME}::)

set(C_TARGET_ALIAS ${NAMESPACE}${C_TARGET_NAME})
add_library(${C_TARGET_ALIAS} ALIAS ${C_TARGET_NAME})

if (TINYPBRT_BUILD_CPP_WRAPPER)
    if (${CPP_TARGET_SOURCES})
        set(CPP_TARGET_HEADER_ONLY FALSE)
        add_library(${CPP_TARGET_NAME} ${LIBRARY_TYPE} ${${CPP_TARGET_HEADERS}} ${${CPP_TARGET_SOURCES}})
        set(CPP_TARGET_SCOPE PUBLIC)
    else()
        set(CPP_TARGET_HEADER_ONLY TRUE)
        add_library(${CPP_TARGET_NAME} INTERFACE ${${CPP_TARGET_HEADERS}})
        set(CPP_TARGET_SCOPE INTERFACE)
    endif()

    set(CPP_TARGET_ALIAS ${NAMESPACE}${CPP_TARGET_NAME})
    add_library(${CPP_TARGET_ALIAS} ALIAS ${CPP_TARGET_NAME})
endif()
# endregion

function(tinypbrt_configure_c_library TARGET)
    target_precompile_headers(${TARGET} PRIVATE "$<BUILD_INTERFACE:${BUILD_PRIVATE_HEADERS_DIR}/${C_TARGET_NAME}/pch.h>")

    target_compile_features(${TARGET} PRIVATE $<BUILD_INTERFACE:c_std_11>)

    # set headers folder
    target_include_directories(${TARGET}    PUBLIC $<BUILD_INTERFACE:${BUILD_PUBLIC_HEADERS_DIR}>
                                            PRIVATE $<BUILD_INTERFACE:${BUILD_PRIVATE_HEADERS_DIR}>
    )

    # region COMPILE_OPTIONS
    target_compile_options(${TARGET} PRIVATE
            # MSVC/clang with MSVC frontend
            $<$<OR:$<C_COMPILER_ID:MSVC>,$<AND:$<C_COMPILER_ID:Clang>,$<C_COMPILER_FRONTEND_VARIANT:MSVC>>>:
                $<$<CONFIG:Release>:
                    /O2
                >
                $<$<CONFIG:Debug>:
                    $<$<NOT:$<BOOL:${TINYPBRT_ENABLE_SANITIZERS}>>:/RTC1>
                    /Zi
                >
                # clang-cl always has a conforming preprocessor (the option is unused there, an error with /WX)
                $<$<C_COMPILER_ID:MSVC>:/Zc:preprocessor>
                /W4
                $<$<AND:$<C_COMPILER_ID:Clang>,$<BOOL:${TINYPBRT_ENABLE_PEDANTIC}>>:-Wpedantic>
                $<$<BOOL:${TINYPBRT_WARNINGS_AS_ERRORS}>:/WX>
            >
            # GCC/clang with GNU frontend
            $<$<OR:$<C_COMPILER_ID:GNU>,$<AND:$<C_COMPILER_ID:Clang>,$<C_COMPILER_FRONTEND_VARIANT:GNU>>>:
                $<$<CONFIG:Release>:
                    -O3
                >
                -Wall
                -Wextra
                -Wvla
                $<$<BOOL:${TINYPBRT_ENABLE_PEDANTIC}>:-Wpedantic>
                $<$<BOOL:${TINYPBRT_WARNINGS_AS_ERRORS}>:-Werror>
                -fno-strict-aliasing
            >
    )
    # endregion

    # region LINK_LIBRARIES
    if (NOT WIN32 AND NOT APPLE)
        target_link_libraries(${TARGET} PUBLIC m)
    endif()
    # endregion

    # region LOAD_IMAGES (cmake/load_images.cmake)
    tinypbrt_configure_load_images(${TARGET})
    # endregion

    # region SANITIZERS
    tinypbrt_enable_sanitizers(${TARGET})
    # endregion

    # region COVERAGE (cmake/coverage_report.cmake)
    tinypbrt_enable_coverage(${TARGET})
    # endregion
endfunction()

function(tinypbrt_configure_cpp_compile_options TARGET)
    target_compile_options(${TARGET} PRIVATE
            # MSVC/clang with MSVC frontend
            $<$<OR:$<CXX_COMPILER_ID:MSVC>,$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:MSVC>>>:
                $<$<CONFIG:Release>:
                    /O2
                >
                $<$<CONFIG:Debug>:
                    $<$<NOT:$<BOOL:${TINYPBRT_ENABLE_SANITIZERS}>>:/RTC1>
                    /Zi
                >
                # clang-cl always has a conforming preprocessor (the option is unused there, an error with /WX)
                $<$<CXX_COMPILER_ID:MSVC>:/Zc:preprocessor>
                /Zc:__cplusplus
                /permissive-
                /W4
                $<$<AND:$<CXX_COMPILER_ID:Clang>,$<BOOL:${TINYPBRT_ENABLE_PEDANTIC}>>:-Wpedantic>
                $<$<BOOL:${TINYPBRT_WARNINGS_AS_ERRORS}>:/WX>
            >
            # GCC/clang with GNU frontend
            $<$<OR:$<CXX_COMPILER_ID:GNU>,$<AND:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_FRONTEND_VARIANT:GNU>>>:
                $<$<CONFIG:Release>:
                    -O3
                >
                -Wall
                -Wextra
                -Wvla
                $<$<BOOL:${TINYPBRT_ENABLE_PEDANTIC}>:-Wpedantic>
                $<$<BOOL:${TINYPBRT_WARNINGS_AS_ERRORS}>:-Werror>
                -fno-strict-aliasing
            >
    )
endfunction()

function(tinypbrt_configure_cpp_library TARGET C_LIBRARY)
    target_link_libraries(${TARGET} ${CPP_TARGET_SCOPE} ${C_LIBRARY})

    target_compile_features(${TARGET} ${CPP_TARGET_SCOPE} cxx_std_20)

    target_include_directories(${TARGET} ${CPP_TARGET_SCOPE} $<BUILD_INTERFACE:${BUILD_PUBLIC_HEADERS_DIR}>)

    # the asserts are in the headers, so every program using the wrapper gets the same definition
    target_compile_definitions(${TARGET} ${CPP_TARGET_SCOPE}
            $<$<BOOL:${TINYPBRT_DISABLE_ASSERT_ON_RELEASE}>:TPBRT_DISABLE_ASSERT_ON_RELEASE>
    )
    # tpbrt_assert and the asserts of mstd use __VA_OPT__, MSVC has it only with its conforming preprocessor: every program
    # using the wrapper needs it (the installed mstd::mstd does not ask for it)
    target_compile_options(${TARGET} ${CPP_TARGET_SCOPE} $<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/Zc:preprocessor>)
    # the installed tinypbrt_cpp links mstd in tinypbrt_cppConfig.cmake (installed with tinypbrt or separately)
    target_link_libraries(${TARGET} ${CPP_TARGET_SCOPE} $<BUILD_INTERFACE:mstd::mstd>)

    if (CPP_TARGET_HEADER_ONLY)
        return()
    endif()

    target_precompile_headers(${TARGET} PRIVATE "$<BUILD_INTERFACE:${BUILD_PRIVATE_HEADERS_DIR}/${C_TARGET_NAME}/pch.hpp>")
    target_include_directories(${TARGET} PRIVATE $<BUILD_INTERFACE:${BUILD_PRIVATE_HEADERS_DIR}>)
    tinypbrt_configure_cpp_compile_options(${TARGET})
    tinypbrt_enable_sanitizers(${TARGET})
    tinypbrt_enable_coverage(${TARGET})
endfunction()

tinypbrt_configure_c_library(${C_TARGET_NAME})
if (TINYPBRT_BUILD_CPP_WRAPPER)
    tinypbrt_configure_cpp_library(${CPP_TARGET_NAME} ${C_TARGET_ALIAS})
endif()

# region MODULES
# import tinypbrt; - the module interface (src/modules, generated by tools/modules/generate_module.py) exports the names
# of the wrapper (namespace tpbrt), the C API and the macros come from the headers.
if (TINYPBRT_BUILD_CPP_WRAPPER AND TINYPBRT_BUILD_MODULES)
    # without optimizations {fmt} (used by mstd) uses #pragma GCC optimize, which GCC cannot write to a module (GCC bug 108080)
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND (CMAKE_BUILD_TYPE STREQUAL "" OR CMAKE_BUILD_TYPE STREQUAL "Debug"))
        message(WARNING "GCC builds modules only with optimizations (e.g. CMAKE_BUILD_TYPE=Release), see GCC bug 108080")
    endif()

    set(MODULES_TARGET_NAME ${C_TARGET_NAME}_modules)
    set(MODULES_DIR ${CMAKE_CURRENT_SOURCE_DIR}/modules)
    set_source_files_properties(${MODULES_DIR}/${C_TARGET_NAME}.mpp PROPERTIES LANGUAGE CXX)

    add_library(${MODULES_TARGET_NAME} STATIC)
    add_library(${NAMESPACE}modules ALIAS ${MODULES_TARGET_NAME})
    target_sources(${MODULES_TARGET_NAME} PUBLIC
            FILE_SET CXX_MODULES BASE_DIRS ${MODULES_DIR} FILES ${MODULES_DIR}/${C_TARGET_NAME}.mpp
    )
    target_compile_features(${MODULES_TARGET_NAME} PUBLIC cxx_std_20)
    target_link_libraries(${MODULES_TARGET_NAME} PUBLIC ${CPP_TARGET_ALIAS})
    tinypbrt_configure_cpp_compile_options(${MODULES_TARGET_NAME})
endif()
# endregion

# region SHARED_LIBRARY
if (TINYPBRT_BUILD_SHARED)
    target_compile_definitions(${C_TARGET_NAME} PUBLIC TPBRT_SHARED_LIBS)
    set_target_properties(${C_TARGET_NAME} PROPERTIES
            DEFINE_SYMBOL TPBRT_EXPORTS
            C_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON
            VERSION ${PROJECT_VERSION}
            SOVERSION ${PROJECT_VERSION_MAJOR}
    )

    if (TINYPBRT_BUILD_TESTS OR TINYPBRT_BUILD_COVERAGE)
        add_library(${C_TARGET_NAME}_static STATIC ${${C_TARGET_HEADERS}} ${${C_TARGET_SOURCES}})
        tinypbrt_configure_c_library(${C_TARGET_NAME}_static)
    endif()

    if (TINYPBRT_BUILD_CPP_WRAPPER AND NOT CPP_TARGET_HEADER_ONLY)
        set_target_properties(${CPP_TARGET_NAME} PROPERTIES
                DEFINE_SYMBOL TPBRT_CPP_EXPORTS
                CXX_VISIBILITY_PRESET hidden
                VISIBILITY_INLINES_HIDDEN ON
                VERSION ${PROJECT_VERSION}
                SOVERSION ${PROJECT_VERSION_MAJOR}
        )
        if (APPLE)
            set_target_properties(${CPP_TARGET_NAME} PROPERTIES INSTALL_RPATH "@loader_path")
        elseif (UNIX)
            set_target_properties(${CPP_TARGET_NAME} PROPERTIES INSTALL_RPATH "$ORIGIN")
        endif()
    endif()
endif()
# endregion

# region CPP_HEADER_CHECK
if (TINYPBRT_BUILD_CPP_WRAPPER AND PROJECT_IS_TOP_LEVEL)
    set(CPP_HEADER_CHECK_TARGET ${CPP_TARGET_NAME}_header_check)
    set(CPP_HEADER_CHECK_DIR ${CMAKE_CURRENT_BINARY_DIR}/${CPP_HEADER_CHECK_TARGET})

    set(CPP_HEADER_CHECK_SOURCES)
    foreach(HEADER ${${CPP_TARGET_HEADERS}})
        cmake_path(IS_PREFIX BUILD_PUBLIC_HEADERS_DIR "${HEADER}" NORMALIZE IS_PUBLIC)
        if (NOT IS_PUBLIC)
            continue()
        endif()
        file(RELATIVE_PATH HEADER_REL ${BUILD_PUBLIC_HEADERS_DIR} ${HEADER})
        string(MAKE_C_IDENTIFIER ${HEADER_REL} HEADER_ID)
        set(CHECK_SOURCE ${CPP_HEADER_CHECK_DIR}/${HEADER_ID}.cpp)
        file(CONFIGURE OUTPUT ${CHECK_SOURCE} CONTENT "#include <${HEADER_REL}>\n")
        list(APPEND CPP_HEADER_CHECK_SOURCES ${CHECK_SOURCE})
    endforeach()

    add_library(${CPP_HEADER_CHECK_TARGET} OBJECT EXCLUDE_FROM_ALL ${CPP_HEADER_CHECK_SOURCES})
    target_link_libraries(${CPP_HEADER_CHECK_TARGET} PRIVATE ${CPP_TARGET_ALIAS})
    tinypbrt_configure_cpp_compile_options(${CPP_HEADER_CHECK_TARGET})
endif()
# endregion

# region CLANG_TIDY
if (TINYPBRT_ENABLE_CLANG_TIDY)
    tinypbrt_disable_clang_tidy_for_file(${CMAKE_CURRENT_SOURCE_DIR}/src/${C_TARGET_NAME}/pch.h)
    tinypbrt_enable_clang_tidy(
            TARGET ${C_TARGET_NAME}
            CONFIG "${PROJECT_SOURCE_DIR}/.clang-tidy"
            CXX_STANDARD c11
            HEADER_FILTER "^${CMAKE_CURRENT_SOURCE_DIR}[\\\\\/\\\\].*"
            EXCLUDE_HEADER_FILTER "^${PROJECT_SOURCE_DIR}[\\\\\/\\\\]third_party[\\\\\/\\\\].*"
    )

    if (TINYPBRT_BUILD_CPP_WRAPPER)
        if (CPP_TARGET_HEADER_ONLY)
            set(CLANG_TIDY_CPP_TARGET ${CPP_HEADER_CHECK_TARGET})
        else()
            set(CLANG_TIDY_CPP_TARGET ${CPP_TARGET_NAME})
            tinypbrt_disable_clang_tidy_for_file(${CMAKE_CURRENT_SOURCE_DIR}/src/${C_TARGET_NAME}/pch.hpp)
        endif()

        if (TARGET ${CLANG_TIDY_CPP_TARGET})
            set(CLANG_TIDY_CPP_CONFIG "${BUILD_PUBLIC_HEADERS_DIR}/${C_TARGET_NAME}/detail/cpp/.clang-tidy")
            if (CPP_TARGET_HEADER_ONLY)
                # clang-tidy looks for the configurations of InheritParentConfig next to the checked source, which is
                # generated in the build directory: the merged configuration of the wrapper is written there instead
                find_program(TINYPBRT_CLANG_TIDY_EXE clang-tidy REQUIRED)
                execute_process(
                        COMMAND ${TINYPBRT_CLANG_TIDY_EXE} --config-file=${CLANG_TIDY_CPP_CONFIG} --dump-config
                                ${BUILD_PUBLIC_HEADERS_DIR}/${C_TARGET_NAME}/${C_TARGET_NAME}.hpp --
                        OUTPUT_VARIABLE CLANG_TIDY_CPP_DUMP
                        COMMAND_ERROR_IS_FATAL ANY
                )
                # the dump lists the default of every option, also HungarianPrefix of the kinds that have none (warnings)
                string(REGEX REPLACE "\n[^\n]*HungarianPrefix: Off" "" CLANG_TIDY_CPP_DUMP "${CLANG_TIDY_CPP_DUMP}")
                set(CLANG_TIDY_CPP_CONFIG "${CPP_HEADER_CHECK_DIR}/.clang-tidy")
                file(WRITE ${CLANG_TIDY_CPP_CONFIG} "${CLANG_TIDY_CPP_DUMP}")
            endif()

            # the filter does not end with "$": a Makefile reads "$" and the next character as a variable
            tinypbrt_enable_clang_tidy(
                    TARGET ${CLANG_TIDY_CPP_TARGET}
                    CONFIG "${CLANG_TIDY_CPP_CONFIG}"
                    CXX_STANDARD c++20
                    HEADER_FILTER "^${CMAKE_CURRENT_SOURCE_DIR}[\\\\\/\\\\].*\\.hpp"
                    EXCLUDE_HEADER_FILTER "^${PROJECT_SOURCE_DIR}[\\\\\/\\\\]third_party[\\\\\/\\\\].*"
            )
        endif()
    endif()
endif()
# endregion

# region INSTALL
if(TINYPBRT_INSTALL)
    include(CMakePackageConfigHelpers)

    if (TINYPBRT_ENABLE_LOAD_IMAGES AND TINYPBRT_TINYEXR_EXTERNAL AND TINYPBRT_TINYEXR_PACKAGE
            AND NOT TINYPBRT_BUILD_SHARED)
        set(TINYPBRT_CONFIG_FIND_TINYEXR TRUE)
    else()
        set(TINYPBRT_CONFIG_FIND_TINYEXR FALSE)
    endif()

    function(tinypbrt_install_package TARGET HEADER_PATTERN)
        install(DIRECTORY ${BUILD_PUBLIC_HEADERS_DIR}/${C_TARGET_NAME}/
                DESTINATION ${INSTALL_HEADERS_DIR}/${C_TARGET_NAME}
                FILES_MATCHING PATTERN "${HEADER_PATTERN}"
        )

        install(TARGETS ${TARGET} EXPORT ${TARGET}Targets
                RUNTIME DESTINATION bin     # .dll
                LIBRARY DESTINATION lib     # .so / .dylib
                ARCHIVE DESTINATION lib     # .a / .lib
                INCLUDES DESTINATION ${INSTALL_HEADERS_DIR}
        )

        install(EXPORT ${TARGET}Targets
                FILE ${TARGET}Targets.cmake
                NAMESPACE ${NAMESPACE}
                DESTINATION cmake
        )

        configure_package_config_file(
                "${PROJECT_SOURCE_DIR}/cmake/${TARGET}Config.cmake.in"
                "${CMAKE_CURRENT_BINARY_DIR}/${TARGET}Config.cmake"
                INSTALL_DESTINATION cmake
        )

        write_basic_package_version_file(
                "${CMAKE_CURRENT_BINARY_DIR}/${TARGET}ConfigVersion.cmake"
                VERSION ${PROJECT_VERSION}
                COMPATIBILITY SameMajorVersion
        )

        install(FILES
                "${CMAKE_CURRENT_BINARY_DIR}/${TARGET}Config.cmake"
                "${CMAKE_CURRENT_BINARY_DIR}/${TARGET}ConfigVersion.cmake"
                DESTINATION cmake
        )
    endfunction()

    # licenses: tinypbrt and the third party code and data compiled into the library (pbrt-v4 spectra, Apache-2.0; stb_image,
    # and tinyexr with TINYPBRT_ENABLE_LOAD_IMAGES)
    install(FILES
            "${PROJECT_SOURCE_DIR}/LICENSE"
            "${PROJECT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
            "${PROJECT_SOURCE_DIR}/licenses/pbrt-v4-LICENSE.txt"
            ${TINYPBRT_LOAD_IMAGES_LICENSES}
            DESTINATION share/doc/${PROJECT_NAME}
    )

    tinypbrt_install_package(${C_TARGET_NAME} "*.h")
    if (TINYPBRT_BUILD_CPP_WRAPPER)
        tinypbrt_install_package(${CPP_TARGET_NAME} "*.hpp")
        # the module like a header: only its interface, compiled in the project that uses it (tinypbrt_cppConfig.cmake,
        # find_package(tinypbrt_cpp COMPONENTS modules)), so also without TINYPBRT_BUILD_MODULES
        install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/modules/${C_TARGET_NAME}.mpp
                DESTINATION ${INSTALL_HEADERS_DIR}/${C_TARGET_NAME}/modules
        )
    endif()
endif()
# endregion
